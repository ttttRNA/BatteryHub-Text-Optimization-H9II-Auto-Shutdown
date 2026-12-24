# BatteryHub Smooth + H9 II

**Windows x64 · 非官方社区版 · `v1.1.5-h9ii.1` · GPL-3.0-or-later**

改善任务栏小字的锯齿，并为 INZONE H9 II 增加可调的双设备空闲关机计时。

Smoother taskbar text and an opt-in dual-device idle timer for INZONE H9 II. Independent community build based on [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/releases/tag/v1.1.5).

> [!WARNING]
> **实验性耳机控制，默认关闭。** 启用后会实际关闭耳机。重要通话或录音期间请关闭两项关机选项。未经 Sony 或 BatteryHub 上游认证。请先阅读 [兼容范围和测试记录](docs/H9-II.md)。

## 快速开始

在本仓库的 **Releases** 页面下载 `BatteryHub-Smooth-H9II-1.1.5-h9ii.1-win-x64.zip`。完整解压到独立目录，退出已运行的 BatteryHub，然后双击 `BatteryHub.exe`。无需安装字体、替换驱动或修改系统字体平滑设置。

这个便携版未经数字签名。请从可信渠道下载，并比对同一发布页的 `SHA256SUMS.txt`。启动后可在托盘菜单的 **关于社区版** 中核对版本。程序沿用上游的部分 Windows 用户设置，解压到新目录不会清空已有偏好。

## 小字号效果

![同一台电脑上的两种小字号渲染效果，上方为 1.1.5 原版，下方为优化版](docs/text-preview.png)

注意 `Wireless Mouse` 中的 `e`、`s` 和数字边缘。上图是程序绘制的示例数据，放大区为 5 倍，实际观感随字体、缩放比例和屏幕变化。

普通小字号文字在水平和垂直两个方向以两倍分辨率绘制，再合并像素。原有布局仍用原字号测量。这个改动覆盖符合条件的整段文字。程序使用 Windows 已安装的字体，包内不附字体文件。

## H9 II 双连空闲关机

1. 将 USB 接收器拨到 **PC**，让电脑经 2.4 GHz、手机或平板经蓝牙连接同一副耳机。
2. 打开 **设置 → 声音与快捷键 → 耳机控制（HeadsetControl）**，再找到 **INZONE H9 II**。双连计时本身无需额外软件。
3. 将 **双连静音后关机** 设为 30 分钟，或输入 1 至 1440 之间的整数。电脑端音频会话、耳机麦克风活动、蓝牙端忙碌或状态不明都可能使计时停止或重置。
4. 保持 **电脑关机时立即关闭耳机** 关闭，除非你愿意在 Windows 正常关机时中断平板上的声音。此开关独立于双连倒计时。

支持范围限定为 WH-G910N、PC 模式接收器，且耳机和接收器均为 `01.001.000`。蓝牙活动由耳机上报的状态推断。程序无法读取平板的播放器。电脑睡眠或关机期间无法发出指令，前后空闲时可续算，恢复时已超时会再检查一分钟。中途播放可能被漏掉。[工作原理、限制与来源](docs/H9-II.md)

## 构建与反馈

在 Visual Studio 2022 的 x64 Native Tools 命令提示符中运行 `build-msvc.bat 1.1.5 dev`。见 [编译、离线测试和可选组件](docs/BUILD.md)、[隐私说明](PRIVACY.md) 和 [改动记录](CHANGELOG.md)。

遇到问题请在**当前社区仓库**反馈，说明版本号、Windows 缩放比例和重现步骤。提交前请遮挡用户名、设备地址和应用标题。此分支不使用上游的更新或问题提交服务。

## 来源与许可

Copyright (C) 2026 BatteryHub contributors

社区维护者于 **2026 年 12 月 24 日**修改了 [上游源码 c745b8f81357](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7)。修改后的 BatteryHub 整体遵循 [GNU GPL 第 3 版或任何后续版本](LICENSE)。可依据该许可使用、修改及再分发。在法律允许的范围内不作担保。便携包内的 `Source` 目录含构建此版本所用的完整源码。

感谢 [krisgfx9 和上游贡献者](docs/CREDITS.md)。第三方许可及署名见 [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt)。本项目独立维护，涉及的品牌和型号仅用于标明项目来源或说明兼容性，未获上游或设备厂商的官方背书。
