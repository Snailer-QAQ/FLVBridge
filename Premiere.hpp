#pragma once
// Premiere x64 importer ABI. Only the prefixes and selectors used by FLV Bridge.
// https://ppro-plugins.docsforadobe.dev/importers/structure-descriptions/
#include <cstddef>
#include <cstdint>

namespace pr {
using i64 = int64_t;
constexpr i64 ticks = 254016000000LL;
constexpr int bgra = 0x61726762;
constexpr int type = 0x53464c56; // SFLV
enum Selector {
    init = 0, shutdown = 1, importImage = 5, quiet = 8, closeFile = 9,
    format = 14, audio = 25, pixelFormat = 27, supports7 = 28,
    resetAudio = 29, nextAudio = 30, supports8 = 36, info8 = 37, prefs = 38,
    openFile = 39, frameSize = 45, sourceVideo = 47, info9 = 81
};
enum Result { ok = 0, badFile = 2, unsupported = 3, version7 = 100,
              version8 = 101, badIndex = 301, cacheable = 400 };

#pragma pack(push,1)
struct Basic {
    int (*acquire)(const char*, int, const void**);
    int (*release)(const char*, int);
};
struct Utilities { void* other[7]; Basic* (*getBasic)(); };
struct Suites { int version; void* other[3]; Utilities* utilities; };
struct Host { int version; void* callbacks; Suites* suites; };
struct Rect { int left, top, right, bottom; };
struct Creator { int (*create)(void**,int,int,const Rect*); };
struct Pixels {
    int (*dispose)(void*);
    int (*address)(void*,int,uint8_t**);
    void* getBounds;
    int (*stride)(void*,int*);
};
struct Capabilities {
    int importerType, canOpen, canSave, canDelete, resize, subsize, continuous;
    int noFile, menu, setup, dontCache, setupOnDoubleClick, keepLoaded, priority;
    int async, canCreate, canCalcSizes, canTrim, avoidConform;
};
struct Format {
    int type, flags, writeTime;
    char name[256], shortName[32], extensions[256];
};
struct File {
    void* id;
    int type;
    const wchar_t* path;
    void* reference;
    void* newName;
};
struct Open { File file; void* data; };
struct Info {
    uint8_t video, audio;
    int width, height;
    uint16_t legacyAspect, depth;
    int subtype;
    uint8_t field, fieldOptions[3], alpha, imageOptions[11];
    int aspectNum, aspectDen, roll, importerId, async, sourceVideo;
    uint8_t properties[44];
    i64 frameTicks;
    int embeddedLut, bitDepth;
    uint8_t reserved[44];
    int scale, sampleSize, frames, channels;
    float rate;
    int sampleType;
    i64 samples;
    int access;
    void* data;
    void* preferences;
    uint8_t dataRate;
    int stream;
    uint8_t composition;
    wchar_t name[256];
    int sessionId;
    uint8_t alwaysUnquiet, unused;
    wchar_t path[2048];
    uint8_t peak, growing, extension[513];
    i64 longFrames;
};
struct FrameFormat { int width,height,format; };
struct Source {
    void* data;
    int stream;
    i64 time;
    FrameFormat* formats;
    int count, flags;
    void** output;
};
struct Image {
    int screen, width, height, region[8], stride;
    uint8_t* pixels;
    int size, format, flags, field, scale, sampleSize, in, out, position;
    void* data;
};
struct Audio { i64 position; uint32_t size; float** planes; void* data; };
struct Preferred { void* data; void* prefs; int format, index, width, height; };
struct PixelFormat { void* data; int format; };
struct Prefs { void* prefs; int size; };
#pragma pack(pop)

static_assert(sizeof(void*) == 8 && sizeof(wchar_t) == 2);
static_assert(offsetof(Host,suites) == 12 && offsetof(Suites,utilities) == 28);
static_assert(offsetof(Open,data) == 36 && offsetof(File,path) == 12);
static_assert(offsetof(Info,importerId) == 0x2e && offsetof(Info,frameTicks) == 0x66);
static_assert(offsetof(Info,scale) == 0xa2 && offsetof(Info,data) == 0xc6);
static_assert(offsetof(Info,path) == 0x2e2 && offsetof(Info,longFrames) == 0x14e5);
static_assert(offsetof(Source,output) == 36 && offsetof(Image,data) == 92);
static_assert(offsetof(Audio,data) == 20 && offsetof(Format,extensions) == 300);
}
