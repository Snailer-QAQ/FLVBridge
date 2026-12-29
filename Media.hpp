#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>
#include <share.h>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/intreadwrite.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace flv {
using i64 = int64_t;
inline void check(bool success) {
    if (!success) throw std::runtime_error("Invalid or unsupported FLV");
}
constexpr AVRational microseconds{1,1000000};

// One read-only file for both demuxers. AVIO gives each its own logical cursor.
class Input {
    std::unique_ptr<FILE, decltype(&fclose)> file{nullptr, fclose};
    std::mutex lock;
public:
    i64 length;
    explicit Input(const wchar_t* name) {
        const wchar_t* ext = wcsrchr(name,L'.');
        check(ext && _wcsicmp(ext,L".flv") == 0);
        file.reset(_wfsopen(name,L"rb",_SH_DENYNO));
        check(file != nullptr);
        uint8_t magic[4]{};
        check(fread(magic,1,4,file.get()) == 4 && memcmp(magic,"FLV\1",4) == 0);
        check(_fseeki64(file.get(),0,SEEK_END) == 0);
        length = _ftelli64(file.get());
        check(length > 13);
    }
    int read(i64 pos,uint8_t* dst,int count) {
        std::lock_guard guard(lock);
        if (_fseeki64(file.get(), pos, SEEK_SET) != 0) return AVERROR(EIO);
        int n = static_cast<int>(fread(dst,1,count,file.get()));
        if (n) return n;
        return ferror(file.get()) ? AVERROR(EIO) : AVERROR_EOF;
    }
    // FLV duration metadata may include encoder delay or be missing. Walk
    // the previous-tag lengths, accounting for reordered AVC pictures.
    i64 lastVideoUs() {
        i64 end = length, latest = -1;
        int pictures = 0;
        for (int i=0;i<128 && pictures<16 && end>=28;i++) {
            uint8_t tag[16];
            if (read(end-4,tag,4)!=4) break;
            unsigned size = AV_RB32(tag);
            if (size<11 || size>0x100000a || end<13LL+size+4) break;
            end -= size+4;
            if (read(end,tag,16)!=16 || unsigned(AV_RB24(tag+1))+11!=size) break;
            if (tag[0]!=9 || size<12 || (tag[11]>>4)==5) continue;
            i64 ms = AV_RB24(tag+4) + (i64(tag[7])<<24);
            int offset = 0;
            if (tag[11]&0x80) {
                // Enhanced FLV: CodedFramesX carries DTS=PTS. HEVC and AVC
                // CodedFrames carry a signed composition offset after the FourCC.
                int type = tag[11]&15;
                if (type!=1 && type!=3) continue;
                if (type==1 && (!memcmp(tag+12,"hvc1",4) || !memcmp(tag+12,"avc1",4))) {
                    uint8_t delta[3];
                    if (size<19 || read(end+16,delta,3)!=3) break;
                    offset = AV_RB24(delta);
                }
            } else if ((tag[11]&15)==7 || (tag[11]&15)==12) {
                if (size<16 || tag[12]!=1) continue;
                offset = AV_RB24(tag+13);
            }
            ms += (offset&0x800000) ? offset-0x1000000 : offset;
            latest = std::max(latest,ms*1000);
            pictures++;
        }
        return latest;
    }
};

class Decoder {
    Input& input;
    i64 cursor = 0;
    AVIOContext* io = nullptr;
    AVPacket* packet = nullptr;
    bool draining = false;

    static int read(void* ptr,uint8_t* buf,int size) {
        auto& self = *static_cast<Decoder*>(ptr);
        int n = self.input.read(self.cursor,buf,size);
        if (n > 0) self.cursor += n;
        return n;
    }
    static i64 seek(void* ptr,i64 delta,int mode) {
        auto& self = *static_cast<Decoder*>(ptr);
        mode &= ~AVSEEK_FORCE;
        if (mode == AVSEEK_SIZE) return self.input.length;
        i64 base;
        switch (mode) {
        case SEEK_SET: base = 0; break;
        case SEEK_CUR: base = self.cursor; break;
        case SEEK_END: base = self.input.length; break;
        default: return AVERROR(EINVAL);
        }
        if (delta < -base || delta > self.input.length-base) return AVERROR(EINVAL);
        return self.cursor = base+delta;
    }
public:
    AVFormatContext* demux = nullptr;
    AVCodecContext* codec = nullptr;
    AVFrame* frame = nullptr;
    AVStream* stream = nullptr;
    int index = -1;
    explicit Decoder(Input& src) : input(src) {}
    Decoder(const Decoder&) = delete;
    ~Decoder() {
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&codec);
        avformat_close_input(&demux);
        if (io) av_freep(&io->buffer);
        avio_context_free(&io);
    }
    void open(AVMediaType kind) {
        constexpr int size = 65536;
        auto* buf = static_cast<uint8_t*>(av_malloc(size));
        check(buf != nullptr);
        io = avio_alloc_context(buf,size,0,this,read,nullptr,seek);
        if (!io) av_free(buf);
        check(io != nullptr);
        demux = avformat_alloc_context();
        check(demux != nullptr);
        demux->pb = io;
        demux->flags |= AVFMT_FLAG_CUSTOM_IO;
        const auto* flv = av_find_input_format("flv");
        check(flv && avformat_open_input(&demux,nullptr,flv,nullptr) >= 0);
        check(avformat_find_stream_info(demux,nullptr) >= 0);
        const AVCodec* decoder = nullptr;
        index = av_find_best_stream(demux,kind,-1,-1,&decoder,0);
        check(index >= 0 && decoder);
        stream = demux->streams[index];
        codec = avcodec_alloc_context3(decoder);
        check(codec && avcodec_parameters_to_context(codec,stream->codecpar) >= 0);
        codec->pkt_timebase = stream->time_base;
        codec->thread_count = kind == AVMEDIA_TYPE_VIDEO ? 4 : 1;
        codec->max_pixels = 10240LL*8192;
        check(avcodec_open2(codec,decoder,nullptr) >= 0);
        frame = av_frame_alloc();
        packet = av_packet_alloc();
        check(frame && packet);
    }
    i64 startUs() const {
        return stream->start_time == AV_NOPTS_VALUE ? 0 :
            av_rescale_q(stream->start_time,stream->time_base,microseconds);
    }
    i64 durationUs(AVRational fps) {
        i64 tail = input.lastVideoUs();
        if (tail >= startUs()) return tail-startUs()+av_rescale(1000000,fps.den,fps.num);
        if (demux->duration > 0) return demux->duration;
        // Unfinalized recordings often lack the duration field.
        i64 end = 0;
        while (av_read_frame(demux,packet) >= 0) {
            if (packet->stream_index == index && packet->pts != AV_NOPTS_VALUE)
                end = std::max(end,packet->pts+std::max<i64>(packet->duration,1));
            av_packet_unref(packet);
        }
        jump(startUs());
        return av_rescale_q(end,stream->time_base,microseconds)-startUs();
    }
    void jump(i64 us) {
        auto ts = av_rescale_q(std::max(startUs(),us),microseconds,stream->time_base);
        check(av_seek_frame(demux,index,ts,AVSEEK_FLAG_BACKWARD) >= 0);
        avcodec_flush_buffers(codec);
        av_packet_unref(packet);
        av_frame_unref(frame);
        draining = false;
    }
    bool next() {
        for (;;) {
            int rc = avcodec_receive_frame(codec,frame);
            if (rc == 0) return true;
            if (rc == AVERROR_EOF || draining) return false;
            check(rc == AVERROR(EAGAIN) || rc == AVERROR_INVALIDDATA);
            for (;;) {
                rc = av_read_frame(demux,packet);
                if (rc < 0) {
                    draining = true;
                    avcodec_send_packet(codec,nullptr);
                    break;
                }
                bool use = packet->stream_index == index;
                if (use) rc = avcodec_send_packet(codec,packet);
                av_packet_unref(packet);
                if (use && rc == 0) break;
                check(rc >= 0 || rc == AVERROR_INVALIDDATA);
            }
        }
    }
    i64 ptsUs(i64 fallback) const {
        return frame->best_effort_timestamp == AV_NOPTS_VALUE ? fallback :
            av_rescale_q(frame->best_effort_timestamp,stream->time_base,microseconds);
    }
};

struct Metadata {
    int width, height, channels = 0, rate = 0;
    AVRational fps, aspect;
    i64 frames, samples = 0, origin;
    explicit Metadata(Decoder& video) {
        auto* s = video.stream;
        width = video.codec->width;
        height = video.codec->height;
        check(width > 0 && height > 0 && width <= 10240 && height <= 8192);
        aspect = av_guess_sample_aspect_ratio(video.demux,s,nullptr);
        if (aspect.num <= 0 || aspect.den <= 0) aspect = {1,1};
        fps = s->avg_frame_rate;
        if (s->r_frame_rate.den > 0 && s->r_frame_rate.num > 0 &&
            std::abs(av_q2d(s->r_frame_rate)-av_q2d(fps)) < 0.08*av_q2d(fps))
            fps = s->r_frame_rate;
        if (fps.den <= 0 || av_q2d(fps) < 1 || av_q2d(fps) > 240)
            fps = av_guess_frame_rate(video.demux,s,nullptr);
        if (fps.den <= 0 || av_q2d(fps) < 1 || av_q2d(fps) > 240) fps = {30,1};
        for (int n : {24000,30000,60000,120000}) {
            if (std::abs(av_q2d(fps)-n/1001.0) < 0.002) fps = {n,1001};
        }
        origin = video.startUs();
        i64 duration = video.durationUs(fps);
        check(duration > 0 && duration < 30000000000000LL);
        frames = std::max<i64>(1, av_rescale_q(duration,microseconds,av_inv_q(fps)));
        int idx = av_find_best_stream(video.demux,AVMEDIA_TYPE_AUDIO,-1,-1,nullptr,0);
        if (idx >= 0) {
            auto* audio = video.demux->streams[idx]->codecpar;
            if (avcodec_find_decoder(audio->codec_id) && audio->sample_rate > 0 &&
                audio->sample_rate <= 384000 && audio->ch_layout.nb_channels > 0) {
                channels = std::min(2,audio->ch_layout.nb_channels);
                rate = audio->sample_rate;
                samples = av_rescale_q(frames,av_inv_q(fps),{1,rate});
            }
        }
    }
};

class Video {
    Decoder reader;
    AVFrame* current = nullptr;
    SwsContext* scaler = nullptr;
    i64 number = -1;
    i64 pending = -1;
    bool exhausted = false;
public:
    explicit Video(Input& input) : reader(input) {
        reader.open(AVMEDIA_TYPE_VIDEO);
        current = av_frame_alloc();
        check(current != nullptr);
    }
    ~Video() {
        sws_freeContext(scaler);
        av_frame_free(&current);
    }
    Metadata probe() { return Metadata(reader); }
    void render(const Metadata& m,i64 requested,uint8_t* dest,int stride,int width,int height) {
        check(dest && width > 0 && height > 0 && width <= 10240 && height <= 8192 &&
              std::abs(i64(stride)) >= width*4 && stride != INT_MIN);
        const i64 target = std::clamp<i64>(requested,0,m.frames-1);
        const AVRational step = av_inv_q(m.fps);
        if (target < number || target-number > std::max(16,int(av_q2d(m.fps)*2))) {
            i64 us = m.origin+av_rescale_q(target,step,microseconds);
            reader.jump(std::max<i64>(0,us-150000));
            number = -1;
            pending = -1;
            exhausted = false;
            av_frame_unref(current);
        }
        while (number < target && !exhausted) {
            if (pending < 0) {
                if (!reader.next()) {
                    exhausted = true;
                    break;
                }
                i64 fallback = m.origin+av_rescale_q(number+1,step,microseconds);
                i64 pts = reader.ptsUs(fallback)-m.origin;
                pending = std::max<i64>(0,av_rescale_q(pts,microseconds,step));
            }
            // Repeat the last frame across time gaps in variable-rate recordings.
            if (pending > target && current->data[0]) break;
            number = pending;
            pending = -1;
            av_frame_unref(current);
            av_frame_move_ref(current,reader.frame);
        }
        check(current->data[0] != nullptr);
        scaler = sws_getCachedContext(scaler,current->width,current->height,
            AVPixelFormat(current->format),width,height,AV_PIX_FMT_BGRA,
            SWS_BILINEAR,nullptr,nullptr,nullptr);
        check(scaler != nullptr);
        int matrix = current->colorspace == AVCOL_SPC_BT709 ||
            (current->colorspace == AVCOL_SPC_UNSPECIFIED && current->height >= 720)
            ? SWS_CS_ITU709 : SWS_CS_ITU601;
        const int* table = sws_getCoefficients(matrix);
        sws_setColorspaceDetails(scaler,table,current->color_range == AVCOL_RANGE_JPEG,
                                 table,1,0,1<<16,1<<16);
        // Premiere BGRA rows run from the bottom of the frame to the top.
        uint8_t* dst[4] = {dest + i64(height-1)*std::max(0,stride)};
        int pitch[4] = {-stride};
        check(sws_scale(scaler,current->data,current->linesize,0,current->height,dst,pitch) == height);
    }
};

class Audio {
    Decoder reader;
    SwrContext* resampler = nullptr;
    std::array<std::vector<float>,2> block;
    i64 start = 0;
    int length = 0;
    bool ended = false;
    bool decode(const Metadata& m) {
        if (!reader.next()) return false;
        AVFrame* frame = reader.frame;
        if (!resampler) {
            AVChannelLayout out{};
            av_channel_layout_default(&out,m.channels);
            int rc = swr_alloc_set_opts2(&resampler,&out,AV_SAMPLE_FMT_FLTP,m.rate,
                &frame->ch_layout,AVSampleFormat(frame->format),frame->sample_rate,0,nullptr);
            av_channel_layout_uninit(&out);
            check(rc >= 0 && swr_init(resampler) >= 0);
        }
        const int space = swr_get_out_samples(resampler,frame->nb_samples);
        check(space > 0 && space <= 4*m.rate);
        uint8_t* dst[2]{};
        for (int c=0;c<m.channels;c++) {
            block[c].resize(space);
            dst[c] = reinterpret_cast<uint8_t*>(block[c].data());
        }
        const i64 expected = start+length;
        i64 fallback = m.origin+av_rescale(expected,1000000,m.rate);
        i64 pos = av_rescale(reader.ptsUs(fallback)-m.origin,m.rate,1000000);
        // Millisecond FLV timestamps round adjacent blocks differently.
        if (!length && frame->nb_samples > 0) {
            const i64 first = av_rescale(reader.startUs()-m.origin,m.rate,1000000);
            const i64 nearest = first + av_rescale(pos-first,1,frame->nb_samples)*frame->nb_samples;
            if (std::abs(nearest-pos) <= m.rate/500) pos = nearest;
        }
        start = length && std::abs(pos-expected) <= m.rate/500 ? expected : pos;
        length = swr_convert(resampler,dst,space,frame->extended_data,frame->nb_samples);
        check(length >= 0);
        return true;
    }
public:
    explicit Audio(Input& input) : reader(input) { reader.open(AVMEDIA_TYPE_AUDIO); }
    ~Audio() { swr_free(&resampler); }
    void get(const Metadata& m,i64 from,uint32_t count,float** out) {
        check(out && m.channels && from >= -m.rate && from <= m.samples+m.rate);
        for (int c=0;c<m.channels;c++) {
            check(out[c] != nullptr);
            std::fill_n(out[c],count,0.0f);
        }
        if (from < start || from > start+length+2*m.rate) {
            reader.jump(std::max<i64>(0,m.origin+av_rescale(from,1000000,m.rate)-500000));
            swr_free(&resampler);
            length = 0;
            start = 0;
            ended = false;
        }
        const i64 stop = std::min<i64>(from+count,m.samples);
        i64 pos = from;
        while (pos < stop) {
            if (!length || pos >= start+length) {
                if (ended) break;
                ended = !decode(m);
                continue;
            }
            pos = std::max(pos,start);
            if (pos >= stop) break;
            i64 n = std::min(stop,start+length)-pos;
            for (int c=0;c<m.channels;c++)
                std::copy_n(block[c].data()+(pos-start),n,out[c]+(pos-from));
            pos += n;
        }
    }
};
}
