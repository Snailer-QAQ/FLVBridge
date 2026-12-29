#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdlib>
#include <cstring>
#include "Premiere.hpp"

using Entry = int (*)(int, pr::Host*, void*, void*);
static HMODULE module;
static HMODULE engine;
static INIT_ONCE once = INIT_ONCE_STATIC_INIT;
static Entry dispatch;

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) module = self;
    return TRUE;
}

// Delay FFmpeg loading until a file needs decoding. Restrict DLL search to
// the installed engine directory and System32, even if the media folder is CWD.
static BOOL CALLBACK loadEngine(PINIT_ONCE, void*, void**) {
    wchar_t path[32768];
    DWORD length = GetModuleFileNameW(module, path, _countof(path));
    if (!length || length >= _countof(path)) return FALSE;
    wchar_t* base = wcsrchr(path, L'\\');
    if (!base) return FALSE;
    base[1] = 0;
    if (wcscat_s(path, L"(Runtime)\\FLVBridgeEngine.dll")) return FALSE;
    engine = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!engine) return FALSE;
    dispatch = reinterpret_cast<Entry>(GetProcAddress(engine, "ImportFLV"));
    if (dispatch) return TRUE;
    FreeLibrary(engine);
    engine = nullptr;
    return FALSE;
}

extern "C" __declspec(dllexport)
int xImportEntry(int selector, pr::Host* host, void* a, void* b) {
    switch (selector) {
    case pr::init: {
        if (!a) return pr::badFile;
        auto& flags = *static_cast<pr::Capabilities*>(a);
        flags.canOpen = 1;
        flags.menu = 1;
        flags.keepLoaded = 1;
        flags.priority = 10000;
        flags.avoidConform = 1;
        return pr::cacheable;
    }
    case pr::supports7: return pr::version7;
    case pr::supports8: return pr::version8;
    case pr::format: {
        if (a || !b) return pr::badIndex;
        auto& f = *static_cast<pr::Format*>(b);
        f = {};
        f.type = pr::type;
        f.flags = 0xe008; // open, import, replace, movie
        strcpy_s(f.name,"FLV Bridge - Flash Video");
        strcpy_s(f.shortName,"FLV Bridge");
        strcpy_s(f.extensions,"flv");
        return pr::ok;
    }
    case pr::pixelFormat:
        if (a || !b) return pr::badIndex;
        static_cast<pr::PixelFormat*>(b)->format = pr::bgra;
        return pr::ok;
    case pr::prefs:
        if (!b) return pr::badFile;
        static_cast<pr::Prefs*>(b)->size = 0;
        return pr::ok;
    case pr::shutdown:
        if (engine) {
            dispatch(selector, host, a, b);
            FreeLibrary(engine);
            engine = nullptr;
            dispatch = nullptr;
            InitOnceInitialize(&once);
        }
        return pr::ok;
    case pr::openFile:
    case pr::info8:
    case pr::info9:
    case pr::sourceVideo:
    case pr::importImage:
    case pr::audio:
    case pr::nextAudio:
    case pr::resetAudio:
    case pr::frameSize:
    case pr::quiet:
    case pr::closeFile:
        if (!InitOnceExecuteOnce(&once, loadEngine, nullptr, nullptr)) return pr::badFile;
        return dispatch(selector, host, a, b);
    default: return pr::unsupported;
    }
}
