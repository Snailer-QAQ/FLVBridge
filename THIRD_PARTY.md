# Third-party notices · 第三方声明

## FFmpeg

FLV Bridge uses libraries from the [FFmpeg project](https://ffmpeg.org/), copyright the FFmpeg developers and contributors. The Windows v1.0.0 package dynamically links five shared libraries under the **GNU Lesser General Public License, version 2.1 or later**.

| DLL | Role |
| --- | --- |
| avformat-62.dll | FLV demuxing |
| avcodec-62.dll | Video and audio decoding |
| avutil-60.dll | Media types, memory and time conversion |
| swscale-9.dll | Scaling and conversion to BGRA |
| swresample-6.dll | Audio sample format and channel conversion |

- [Corresponding source archive for v1.0.0](https://github.com/Snailer-QAQ/FLVBridge/releases/download/v1.0.0/FFmpeg-c9f829d653.tar.gz) · [upstream revision](https://github.com/FFmpeg/FFmpeg/tree/c9f829d6537c35a5754b54464cc884e3ad4b69ac)
- SHA-256 of the source archive `2e476b1b2322c98f0aed6b3115c57812e776719c53d2f8b590bb461a0f0747de`
- [Build options and commands](https://github.com/Snailer-QAQ/FLVBridge/blob/v1.0.0/build-ffmpeg.sh) · [FFmpeg licensing details](https://github.com/FFmpeg/FFmpeg/blob/c9f829d6537c35a5754b54464cc884e3ad4b69ac/LICENSE.md)

The libraries are built from unmodified source with a limited decoder selection. Their license is included in `FLVBridge/(Runtime)/FFmpeg-LICENSE.txt`. You may replace these DLLs with compatible modified builds and reverse engineer the plugin for debugging such modifications. Keep the corresponding notices and licenses when redistributing. The MIT license in the repository covers the original FLV Bridge code.

发行包使用动态链接的 FFmpeg 共享库，采用 LGPL-2.1-or-later。上方提供了同版源码、构建参数和许可证说明。可以替换成 ABI 兼容的修改版，并为调试这些修改对插件进行逆向工程。再分发时请保留对应声明和许可证。仓库的 MIT 许可适用于 FLV Bridge 原创代码。

## Premiere Pro

Adobe and Premiere Pro are trademarks of Adobe. FLV Bridge is an independent project. Adobe software and SDK files are distributed separately by Adobe. The plugin uses a small Windows x64 interface declaration in `Premiere.hpp`.

Interface references used to check the importer layout and selector values include the [Premiere C++ plugin guide](https://ppro-plugins.docsforadobe.dev/importers/importers/), [premiere-sys](https://crates.io/crates/premiere-sys/0.4.0) and [FFmpegImport](https://github.com/Mejiro-Mc-Queen/FFmpegImport/tree/v0.1.0). These projects retain their own licenses.

## MinGW-w64 winpthreads

[Runtime support code and license](https://github.com/mingw-w64/mingw-w64/blob/master/mingw-w64-libraries/winpthreads/COPYING) used by the Windows build.

```text
Copyright (c) 2011 mingw-w64 project

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.


/*
 * Parts of this library are derived by:
 *
 * Posix Threads library for Microsoft Windows
 *
 * Use at own risk, there is no implied warranty to this code.
 * It uses undocumented features of Microsoft Windows that can change
 * at any time in the future.
 *
 * (C) 2010 Lockless Inc.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 *
 *  * Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *  * Neither the name of Lockless Inc. nor the names of its contributors may be
 *    used to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AN
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */
```
