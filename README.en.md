# FLV Bridge

[简体中文](README.md) · [Download for Windows x64](https://github.com/Snailer-QAQ/FLVBridge/releases/download/v1.0.0/FLVBridge-1.0.0-Windows-x64.zip) · [Changelog](CHANGELOG.md) · [Build and test](BUILD.md)

Drag a finished local `.flv` recording into Premiere Pro's Project panel or an open sequence. FLV Bridge decodes on demand, so you can start editing without remuxing or transcoding the entire recording. The plugin is free and has no time limit.

Basic drag-and-drop editing was confirmed on **Premiere Pro 2027 (27.0.1), Windows x64**. Other host versions, Windows ARM64, macOS, standalone Media Encoder and After Effects are unverified. This importer registers only the `.flv` extension.

## Installation

1. Save your project and quit Premiere Pro. Extract `FLVBridge-1.0.0-Windows-x64.zip` from [Releases](https://github.com/Snailer-QAQ/FLVBridge/releases/tag/v1.0.0). The automatic source archives are for developers.
2. Copy the entire `FLVBridge` folder to `PlugIns\Common` under the Premiere installation. Keep the `(Runtime)` subfolder and parentheses. Windows may require administrator access. The ZIP includes all five FFmpeg DLLs.
3. Verify the following layout and restart Premiere. Drag a completed FLV into the Project panel or an existing sequence. To create a matching sequence, right-click the imported clip and choose **New Sequence From Clip**.

```text
C:\Program Files\Adobe\Adobe Premiere Pro 2027\PlugIns\Common\FLVBridge\
    ImporterFLVBridge.prm
    (Runtime)\
        FLVBridgeEngine.dll
        avcodec-62.dll
        avformat-62.dll
        avutil-60.dll
        swresample-6.dll
        swscale-9.dll
        FFmpeg-LICENSE.txt
    LICENSE
    THIRD_PARTY.md
```

To uninstall, close Premiere and remove the installed `FLVBridge` folder. Projects reference the original recordings. Keep those files and install the plugin on each editing machine and Premiere version, or relink the media to compatible files before migrating.

## Quality and limitations

The importer opens the source read-only. There is no intermediate lossy encode. **Decoded pixels undergo conversion.** Sequence settings, effects and the export encoder also affect the final image.

| Area | Behavior in v1.0.0 |
| --- | --- |
| Color | 8-bit BGRA output. YUV conversion, chroma resampling and rounding may alter pixel values. Higher bit depth, wide gamut, HDR range and metadata are not preserved end to end. Use a high-bit-depth workflow for HDR mastering. |
| Matrix | Explicit BT.709 uses 709. Untagged frames at least 720 lines high default to 709. Other cases use 601. Incorrect tags can affect color and levels. |
| Timing | Timestamps map to a nominal frame rate, with a 30 fps fallback. Variable frame rates, broken indexes, timestamp gaps and incomplete files can cause repeated or skipped frames, duration errors or sync drift. |
| Streams | One video stream and up to one audio stream. Audio is mono or stereo float32. Extra channels are downmixed. Audio follows the video duration and may be padded or trimmed. Additional tracks, chapters, subtitles and audio-only FLV are outside scope. |
| Performance | Software decoding on the CPU. High resolutions, long GOPs, rapid reverse seeks and multicam may be slow. The input dimension guard is 10240 × 8192. Playback speed depends on hardware and footage. |
| Compatibility | Designed for finished local FLV files. Live URLs, growing recordings and FLV export are outside scope. The importer interface targets the Windows x64 host layout. Test each new Premiere version before relying on it. |

## Verification and troubleshooting

The [synthetic test suite](BUILD.md#verification) covers H.264/AAC, HEVC/AAC in Enhanced FLV, FLV1/MP3, silent video, Unicode paths, missing metadata, 1080p, 60 fps, a 196-second clip, seeking, audio reads, reopening and input integrity. Check sync and color near the start, middle and end of long recordings and export a short section before starting a large edit.

- **Plugin missing** — Check for an extra nested folder. Search `%APPDATA%\Adobe\Premiere Pro\27.0\Plugin Loading.log` for `ImporterFLVBridge.prm`. Adjust the version folder for your installation.
- **Import fails** — Check the runtime files and confirm the recording is complete. Renaming a different container to FLV will fail. Another importer may claim the same extension.
- **Stuttering or drift** — Try proxies for long-GOP media or a constant-frame-rate transcode for broken timestamps.
- **Report an issue** — Include your OS, Premiere and plugin versions, recorder, codec details, resolution, frame rate, timestamps and reproduction steps. Remove private paths. [Issue tracker](https://github.com/Snailer-QAQ/FLVBridge/issues)

## Licensing

Original code is available under the [MIT license](LICENSE). Commercial use and closed-source modifications are permitted with the required notices. The release dynamically links FFmpeg under LGPL-2.1-or-later. [Third-party notices and corresponding source](THIRD_PARTY.md). FLV Bridge is independent of Adobe.
