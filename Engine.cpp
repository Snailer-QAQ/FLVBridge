#include "Premiere.hpp"
#include "Media.hpp"
#include <unordered_map>

namespace {
using flv::check;
using flv::i64;
struct Clip {
    const std::wstring path;
    std::mutex videoLock, audioLock;
    std::unique_ptr<flv::Input> input;
    std::unique_ptr<flv::Video> video;
    std::unique_ptr<flv::Audio> audio;
    const flv::Metadata media;
    i64 sequential = 0;
    explicit Clip(const wchar_t* name)
        : path(name), input(std::make_unique<flv::Input>(name)),
          video(std::make_unique<flv::Video>(*input)), media(video->probe()) {}
    void quiet() {
        std::scoped_lock guard(videoLock,audioLock);
        video.reset();
        audio.reset();
        input.reset();
        sequential = 0;
    }
    void reopen() {
        std::scoped_lock guard(videoLock,audioLock);
        if (!input) input = std::make_unique<flv::Input>(path.c_str());
    }
    void render(i64 index, uint8_t* dest, int stride, int width, int height) {
        std::lock_guard guard(videoLock);
        check(input != nullptr);
        if (!video) video = std::make_unique<flv::Video>(*input);
        video->render(media,index,dest,stride,width,height);
    }
    void sound(int selector, pr::Audio* req) {
        std::lock_guard guard(audioLock);
        if (selector == pr::resetAudio) {
            sequential = req ? std::max<i64>(0,req->position) : 0;
            return;
        }
        check(req && input && media.channels);
        if (!audio) audio = std::make_unique<flv::Audio>(*input);
        i64 from = selector == pr::nextAudio ? sequential : req->position;
        audio->get(media,from,req->size,req->planes);
        if (selector == pr::nextAudio) sequential += req->size;
    }
};

// FileRef and private data are opaque tokens. In-flight work keeps a shared
// reference across concurrent preview, conform and close requests.
std::mutex registryLock;
using Registry = std::unordered_map<void*,std::shared_ptr<Clip>>;
// Never join FFmpeg worker threads in DllMain during process termination.
// The host's shutdown selector owns the registry lifetime.
Registry* active = nullptr;
std::shared_ptr<Clip> findClip(void* data,void* reference = nullptr) {
    std::lock_guard guard(registryLock);
    if (!active) return nullptr;
    auto it = active->find(data);
    if (it == active->end()) it = active->find(reference);
    return it == active->end() ? nullptr : it->second;
}
std::shared_ptr<Clip> openClip(const wchar_t* name,void* data,void* reference) {
    check(name && *name);
    auto clip = findClip(data,reference);
    if (clip && clip->path == name) {
        clip->reopen();
        return clip;
    }
    clip = std::make_shared<Clip>(name);
    std::lock_guard guard(registryLock);
    if (!active) active = new Registry;
    active->emplace(clip.get(),clip);
    return clip;
}

class Suites {
    pr::Basic* basic = nullptr;
    const void* creators = nullptr;
    const void* pixels = nullptr;
    static constexpr auto creatorName = "Premiere PPix Creator Suite";
    static constexpr auto pixelsName = "Premiere PPix Suite";
public:
    explicit Suites(pr::Host* host) {
        if (!host || !host->suites) return;
        auto* util = host->suites->utilities;
        if (!util || !util->getBasic) return;
        basic = util->getBasic();
        if (!basic || !basic->acquire || !basic->release) return;
        if (basic->acquire(creatorName,1,&creators)) creators = nullptr;
        if (basic->acquire(pixelsName,1,&pixels)) pixels = nullptr;
    }
    ~Suites() {
        if (pixels) basic->release(pixelsName,1);
        if (creators) basic->release(creatorName,1);
    }
    bool ready() const { return creators && pixels; }
    void render(Clip& clip,pr::Source& request) {
        check(ready() && request.output);
        *request.output = nullptr;
        int w = clip.media.width, h = clip.media.height;
        if (request.formats && request.count > 0) {
            for (int i=0;i<request.count;i++) {
                auto fmt = request.formats[i];
                if (fmt.format && fmt.format != pr::bgra) continue;
                if (fmt.width > 0 && fmt.height > 0) {
                    w = fmt.width;
                    h = fmt.height;
                }
                break;
            }
        }
        check(w <= 10240 && h <= 8192);
        pr::Rect rect{0,0,w,h};
        void* pix = nullptr;
        auto* creator = static_cast<const pr::Creator*>(creators);
        auto* access = static_cast<const pr::Pixels*>(pixels);
        check(creator->create(&pix,1,pr::bgra,&rect) == 0 && pix);
        try {
            uint8_t* dest = nullptr;
            int stride = 0;
            check(access->address(pix,1,&dest) == 0 && access->stride(pix,&stride) == 0);
            i64 step = av_rescale(pr::ticks,clip.media.fps.den,clip.media.fps.num);
            clip.render(av_rescale(request.time,1,step),dest,stride,w,h);
            *request.output = pix;
        } catch (...) {
            access->dispose(pix);
            throw;
        }
    }
};

int describe(pr::Host* host, pr::File& file, pr::Info& info) {
    auto clip = openClip(file.path,info.data,file.reference);
    const auto& m = clip->media;
    pr::Info clean{};
    clean.importerId = info.importerId;
    clean.sessionId = info.sessionId;
    clean.preferences = info.preferences;
    clean.stream = info.stream;
    info = clean;
    info.data = clip.get();
    info.video = 1;
    info.audio = m.channels != 0;
    info.width = m.width;
    info.height = m.height;
    info.depth = 32;
    info.bitDepth = 8;
    info.subtype = pr::type;
    info.alpha = 5; // alphaNone
    info.field = 0;
    info.aspectNum = m.aspect.num;
    info.aspectDen = m.aspect.den;
    info.async = 0;
    info.sourceVideo = Suites(host).ready();
    info.frameTicks = av_rescale(pr::ticks,m.fps.den,m.fps.num);
    info.scale = m.fps.num;
    info.sampleSize = m.fps.den;
    info.frames = static_cast<int>(std::min<i64>(INT_MAX,m.frames));
    info.longFrames = m.frames;
    info.channels = m.channels;
    info.rate = static_cast<float>(m.rate);
    info.sampleType = 6; // planar float32
    info.samples = m.samples;
    info.access = m.channels ? 4 : 0;
    info.alwaysUnquiet = 1;
    info.growing = 0;
    wcsncpy_s(info.path,clip->path.c_str(),_TRUNCATE);
    return pr::ok;
}

int handle(int selector,pr::Host* host,void* a,void* b) {
    switch (selector) {
    case pr::openFile: {
        check(a && b);
        auto& r = *static_cast<pr::Open*>(b);
        auto clip = openClip(r.file.path,r.data,r.file.reference);
        r.file.type = pr::type;
        r.data = r.file.reference = clip.get();
        *static_cast<void**>(a) = clip.get();
        return pr::ok;
    }
    case pr::info8:
    case pr::info9:
        check(a && b);
        return describe(host,*static_cast<pr::File*>(a),*static_cast<pr::Info*>(b));
    case pr::frameSize: {
        if (!a) return pr::unsupported;
        auto& r = *static_cast<pr::Preferred*>(a);
        auto clip = findClip(r.data);
        if (!clip || r.index != 0) return pr::badIndex;
        r.width = clip->media.width;
        r.height = clip->media.height;
        return pr::ok;
    }
    case pr::sourceVideo: {
        check(b != nullptr);
        auto& r = *static_cast<pr::Source*>(b);
        auto clip = findClip(r.data,a);
        check(clip != nullptr);
        Suites(host).render(*clip,r);
        return pr::ok;
    }
    case pr::importImage: {
        check(b != nullptr);
        auto& r = *static_cast<pr::Image*>(b);
        auto clip = findClip(r.data,a);
        check(clip && (!r.format || r.format == pr::bgra));
        auto& m = clip->media;
        i64 index = r.position;
        if (r.scale > 0 && r.sampleSize > 0)
            index = av_rescale_q(index,{r.sampleSize,r.scale},av_inv_q(m.fps));
        int width = r.width > 0 ? r.width : m.width;
        int height = r.height > 0 ? r.height : m.height;
        check(r.size <= 0 || i64(r.size) >= std::abs(i64(r.stride))*height);
        clip->render(index,r.pixels,r.stride,width,height);
        return pr::ok;
    }
    case pr::audio:
    case pr::resetAudio:
    case pr::nextAudio: {
        auto* r = static_cast<pr::Audio*>(b);
        auto clip = findClip(r ? r->data : nullptr,a);
        check(clip != nullptr);
        clip->sound(selector,r);
        return pr::ok;
    }
    case pr::quiet:
    case pr::closeFile: {
        auto** ref = static_cast<void**>(a);
        auto clip = findClip(b,ref ? *ref : nullptr);
        if (clip && selector == pr::quiet) clip->quiet();
        if (clip && selector == pr::closeFile) {
            std::lock_guard guard(registryLock);
            if (active) active->erase(clip.get());
        }
        if (ref) *ref = reinterpret_cast<void*>(intptr_t(-1));
        return pr::ok;
    }
    case pr::shutdown: {
        std::lock_guard guard(registryLock);
        delete active;
        active = nullptr;
        return pr::ok;
    }
    default: return pr::unsupported;
    }
}
}

extern "C" __declspec(dllexport)
int ImportFLV(int selector,pr::Host* host,void* a,void* b) noexcept {
    try { return handle(selector,host,a,b); }
    catch (...) { return pr::badFile; }
}
