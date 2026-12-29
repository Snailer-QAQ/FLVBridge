# FLV Bridge

[English](README.en.md) · [下载 Windows x64 插件](https://github.com/Snailer-QAQ/FLVBridge/releases/download/v1.0.0/FLVBridge-1.0.0-Windows-x64.zip) · [版本记录](CHANGELOG.md) · [构建与测试](BUILD.md)

FLV Bridge 让你把本地 `.flv` 录像直接拖进 Premiere Pro 的项目面板或已有序列。剪辑时它按需解码原文件，可以跳转、回放和读取音频。你可以省掉转封装、生成中间视频和等待整段转码的步骤。插件免费，无时长限制。

**适用范围**　Windows x64，在 Premiere Pro 2027（27.0.1）上验证过基本拖入和剪辑。其他版本、macOS、Windows ARM64 以及独立的 Media Encoder 和 After Effects 尚未验证。插件只注册 `.flv` 导入。

## 安装与第一次使用

1. 保存工程，完全退出 Premiere Pro。下载上方的 `FLVBridge-1.0.0-Windows-x64.zip` 并解压。GitHub 自动生成的 `Source code` 压缩包供开发者编译。
2. 将解压得到的整个 `FLVBridge` 文件夹复制到 Premiere 安装目录下的 `PlugIns\Common`。Windows 提示时允许写入。保留 `(Runtime)` 的括号、文件名和目录层级。发行包已带解码库。
3. 重新启动 Premiere。新建或打开一个工程，把已经录制完成的 `.flv` 从资源管理器拖入项目面板，或直接拖到已打开的序列。没有序列时，在项目面板右键素材，选择“从剪辑新建序列”。
4. 首次使用长录像时，先检查开场、中间和结尾的画面、声音同步及颜色，再试导出一个短片段。

默认安装路径示例

```text
C:\Program Files\Adobe\Adobe Premiere Pro 2027\PlugIns\Common\
└── FLVBridge\
    ├── ImporterFLVBridge.prm
    ├── (Runtime)\
    │   ├── FLVBridgeEngine.dll
    │   ├── avcodec-62.dll
    │   ├── avformat-62.dll
    │   ├── avutil-60.dll
    │   ├── swresample-6.dll
    │   ├── swscale-9.dll
    │   └── FFmpeg-LICENSE.txt
    ├── LICENSE
    └── THIRD_PARTY.md
```

**卸载或迁移**　退出 Premiere 后移除上述 `FLVBridge` 文件夹。工程仍引用原始 FLV，换机器或升级 Premiere 后请在对应版本重新安装插件，并保留原始素材。工程需要在没有插件的机器上打开时，可先将兼容素材转封装为 MP4 并重新链接。

## 画质与剪辑限制

插件以只读方式打开原片，解码过程中没有额外的视频有损编码。**原文件保持原样，传给 Premiere 的像素仍会经过转换。** 导出质量取决于序列、效果和导出编码设置。

| 项目 | v1.0.0 的处理方式及影响 |
| --- | --- |
| 位深与颜色 | 输出 8 位 BGRA。YUV 转 RGB、色度重采样和舍入可能改变像素值。10/12 位精度、HDR、广色域及其元数据无法完整保留。需要 HDR 交付或高精度调色时请采用支持原位深的工作流。 |
| 色彩矩阵 | 标记为 BT.709 时使用 709。缺少标记时，画面高度至少 720 行使用 709，其余使用 601。其他矩阵按 601 处理。错误标记可能造成亮度或色彩偏差。 |
| 时间与定位 | 用标称帧率映射时间戳，无法推断时回退到 30 fps。变帧率、时间戳跳变、损坏的索引或中断的录制可能造成重复帧、跳帧、时长偏差或音画不同步。 |
| 音轨 | 选择一个视频流和至多一个音频流。音频输出为单声道或立体声 32 位浮点，多声道会混合。额外音轨、字幕、章节和纯音频 FLV 不在支持范围内。音频长度按视频时长对齐，尾部可能补静音或截短。 |
| 性能 | CPU 软件解码，未启用 GPU 硬解。高分辨率、长 GOP、频繁倒拖或多机位可能卡顿。代码接受的画面尺寸上限为 10240 × 8192，实际性能取决于素材和硬件。 |
| 文件与宿主 | 适用于已录制完成的本地 FLV。插件不跟踪仍在写入的文件，也不打开直播地址。宿主接口按 Windows x64 布局实现，跨版本兼容性需要逐版验证。 |

## 测试范围与排查

在 Windows x64 上使用合成素材检查了 H.264 + AAC、增强型 FLV 中的 HEVC + AAC、FLV1 + MP3、无音轨视频、中文路径、缺少时长或元数据的文件、1080p、60 fps 和 196 秒录像。测试包括顺序解码、跳转、音频读取、重新打开、源文件哈希及无效文件拒绝。覆盖范围详见 [测试说明](BUILD.md#verification)。不同录制软件生成的 FLV 仍可能有差异。

- **看不到插件**　检查目录中是否多套了一层 `FLVBridge`，再检查 `%APPDATA%\Adobe\Premiere Pro\27.0\Plugin Loading.log` 中的 `ImporterFLVBridge.prm`。其他版本请替换目录中的 `27.0`。
- **能加载，导入失败**　检查 `(Runtime)` 是否完整、素材是否已录制完成。仅改扩展名无法改变实际容器。其他 FLV 导入插件也可能参与识别。
- **画面卡顿或不同步**　先比较原片的播放时间和帧率。长 GOP 素材可使用代理，异常时间戳或变帧率素材可先转为恒定帧率。
- **报告问题**　在 [Issues](https://github.com/Snailer-QAQ/FLVBridge/issues) 提供系统、Premiere 和插件版本，录制软件、视频和音频编码、分辨率、帧率、出错时间点及复现步骤。请删去路径中的隐私信息。

## 许可

[MIT](LICENSE) 允许使用、修改、商用和闭源分发原创插件代码，需保留版权和许可声明。发行包动态链接的 FFmpeg 共享库另按 LGPL-2.1-or-later 发布，详见 [第三方声明与对应源码](THIRD_PARTY.md)。FLV Bridge 是独立项目，与 Adobe 无隶属关系。
