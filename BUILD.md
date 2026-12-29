# Building FLV Bridge · 构建与验证

## Windows x64

- Visual Studio 2022 Build Tools with Desktop development with C++, Windows SDK and `vswhere.exe`.
- Python 3.13 x64 for the build and smoke test. No Python packages required.
- A MinGW-w64 x64 toolchain with Bash, MSYS Make, GCC, NASM, windres and dlltool. Release toolchain versions were GCC 16.2.0, NASM 3.01, GNU Make 4.4.1 and MSVC 14.44.
- [FFmpeg source for this release](https://github.com/Snailer-QAQ/FLVBridge/releases/download/v1.0.0/FFmpeg-c9f829d653.tar.gz) at commit `c9f829d6537c35a5754b54464cc884e3ad4b69ac`.

从仓库根目录开始，在 MSYS2 的 MinGW x64 环境执行下列命令。将下载的 `FFmpeg-c9f829d653.tar.gz` 放到仓库根目录旁的 `deps` 目录。请使用空的构建目录，避免旧 DLL 混入。构建工具链使用 MSYS 的 GNU Make。

In a MinGW x64 Bash shell, start at the repository root with the FFmpeg archive in a sibling `deps` folder. Use a clean build directory and the MSYS build of GNU Make.

```bash
set -eu
archive=../deps/FFmpeg-c9f829d653.tar.gz
echo "2e476b1b2322c98f0aed6b3115c57812e776719c53d2f8b590bb461a0f0747de  $archive" | sha256sum -c -
mkdir ../deps/ffmpeg-src
tar -xzf "$archive" --strip-components=1 -C ../deps/ffmpeg-src
script="$PWD/build-ffmpeg.sh"
(cd ../deps/ffmpeg-src && bash "$script")
```

在仓库根目录用 PowerShell 编译插件。构建脚本自动定位 Visual Studio，生成 `FLVBridge` 目录。该目录可按 [安装说明](README.md) 复制到 Premiere。

From PowerShell at the repository root, compile the plugin. The script locates Visual Studio and stages the plugin, shared libraries and license notices under `..\build\FLVBridge`.

```powershell
py -3.13 -X utf8 build.py ..\deps\ffmpeg-src\flv-sdk ..\build
```

`Importer.cpp` provides the host entry point. `Premiere.hpp` declares the Windows x64 interface subset and checks field offsets at compile time. `Engine.cpp` manages clip lifetime, host pixel buffers and audio callbacks. `Media.hpp` reads FLV tags, decodes and seeks through separate video and audio contexts, and converts output. The FFmpeg libraries are loaded dynamically. See [dependencies and licensing](THIRD_PARTY.md).

## Verification

测试另需在 PATH 中提供带 libx264、libx265、libmp3lame 及增强型 FLV 封装支持的 `ffmpeg.exe`。它只为测试生成合成素材。安装和使用发布版时，解码由包内的 DLL 完成。

The test fixture generator needs a full `ffmpeg.exe` on PATH with libx264, libx265, libmp3lame and Enhanced FLV support. The installed importer uses the packaged libraries directly.

```powershell
py -3.13 -X utf8 smoke_test.py ..\build\FLVBridge\ImporterFLVBridge.prm
```

| Synthetic case | Video | Audio | Coverage |
| --- | --- | --- | --- |
| 中文 录制.FLV | H.264 | AAC stereo | Unicode path, uppercase extension, 30000/1001 fps |
| hd.flv | H.264 | AAC stereo | 1920 × 1080, 30 fps |
| hevc.flv | HEVC | AAC mono | Enhanced FLV, 24 fps |
| legacy.flv | FLV1 | MP3 stereo | Legacy codec pair |
| silent.flv | H.264 | None | Missing duration field |
| long.flv | H.264 | AAC stereo | 196 seconds, keyframe index |
| live.flv | H.264 | AAC stereo | Completed recording, no metadata, 60 fps |
| invalid.flv | Invalid header | — | Rejection |

The script invokes the PRM entry point outside Premiere. It checks registration, stream information, consecutive reads, random and cold seeks, concurrent audio and video, reopening and source SHA-256. Comparisons use sequential decode as a reference for seeking. They measure consistency, not visual fidelity. The test uses the legacy BGRA callback. Premiere's PPix allocation, real-time playback, color management, relinking and final export require a separate host test.

此脚本独立调用插件入口，以顺序解码结果核对跳转，并检查输入文件哈希。测试数据在临时目录中自动生成和清理。真实宿主验收时，需在 Premiere 中核对拖入、序列设置、随机跳转、音画同步、颜色、工程重开和短片导出。
