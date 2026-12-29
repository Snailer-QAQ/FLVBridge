# 更新日志 · Changelog

## [1.0.0](https://github.com/Snailer-QAQ/FLVBridge/releases/tag/v1.0.0) · 2026-12-30

### 首次发布

- 在 Windows x64 版 Premiere Pro 中直接导入本地 FLV，按需解码、播放、跳转和读取音频。
- 支持中文路径和无音轨录像。测试包含 H.264/AAC、增强型 FLV 的 HEVC/AAC 以及 FLV1/MP3。
- 发布包提供插件、独立编译的 FFmpeg 共享库、许可声明和安装说明。同版 FFmpeg 源码及 SHA-256 校验清单见发行页。
- 画面交给 Premiere 时为 8 位 BGRA。音频最多一路、双声道。使用 CPU 解码。详见 [限制和排查](README.md#画质与剪辑限制)。

### Initial release

- Import finished local FLV files directly in Premiere Pro on Windows x64 with on-demand decoding, seeking and audio reads.
- Handle Unicode paths and silent recordings. Tested combinations include H.264/AAC, Enhanced FLV HEVC/AAC and FLV1/MP3.
- Ship a self-contained plugin folder, custom-built FFmpeg shared libraries, license notices and installation instructions. The release includes corresponding FFmpeg source and SHA-256 checksums.
- Output is 8-bit BGRA with one mono or stereo audio stream. Decoding uses the CPU. See [limitations](README.en.md#quality-and-limitations).
