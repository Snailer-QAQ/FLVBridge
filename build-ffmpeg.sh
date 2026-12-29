#!/usr/bin/env bash
# Run from an extracted FFmpeg source tree in MSYS2 / MinGW-w64 x64.
set -eu
prefix=flv-sdk
bash ./configure \
    --prefix="$prefix" --target-os=mingw32 --arch=x86_64 \
    --disable-autodetect --disable-static --enable-shared \
    --disable-programs --disable-doc --disable-debug --disable-network \
    --disable-avdevice --disable-avfilter --disable-everything \
    --enable-demuxer=flv \
    --enable-parser=h264,hevc,aac,mpegaudio,vp8,vp9,av1 \
    --enable-decoder=h264,hevc,flv,vp6f,vp6a,vp6,vp8,vp9 \
    --enable-decoder=aac,mp3float,mp3,adpcm_swf,pcm_u8,pcm_s16le,pcm_s16be,pcm_alaw,pcm_mulaw,opus \
    --enable-swscale --enable-swresample --enable-w32threads \
    --extra-ldflags=-static-libgcc --extra-libs=-l:libwinpthread.a
make -j"${JOBS:-8}"
make install
