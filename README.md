# BatteryHub 文本优化 + H9 II自动关机

**简体中文** · [English](README.en.md)　|　[耳机使用指南](docs/H9-II.md) · [编译与测试](docs/BUILD.md)

**[下载 Windows x64 便携包](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.1/BatteryHub-Smooth-H9II-1.1.5-h9ii.1-win-x64.zip)** · [预发布版 v1.1.5-h9ii.1](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.1) · [SHA-256 校验](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.1/SHA256SUMS.txt) · [GPL-3.0-or-later](LICENSE)

在 Windows 任务栏查看无线设备电量，让设备名称和百分比的小字更平滑。使用 INZONE H9 II 时，还可以让耳机在**电脑和平板都停止播放一段时间后自动关机**，无需先断开任一连接。

这是基于 [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/releases/tag/v1.1.5) 的非官方社区版。只想改善文字显示，解压运行即可，耳机关机功能默认关闭。

## 电脑暂停了，iPad 还在播放，耳机会关机吗？

假设电脑通过 2.4 GHz 接收器连接耳机，iPad 通过蓝牙连接，双连计时设为 **30 分钟**。

| 使用场景 | 双连计时器的行为 |
| --- | --- |
| 电脑已暂停，仍能检测到 iPad 在播放 | 不计时 |
| 两端都已暂停，耳机仍保持双连 | 确认空闲后开始计时 |
| 计时到第 25 分钟，检测到任一端恢复播放 | 清零。下次两端都空闲时重新计满 30 分钟 |
| 两端连续空闲 30 分钟 | 再次核对连接和音频状态，通过后请求耳机关机 |

电脑根据耳机上报的状态推断蓝牙活动，无法直接读取 iPad 的播放器。短提示音、通话和某些应用的播放状态可能被误判。电脑音量调到零后，应用也可能仍占用音频通道，导致计时无法开始。**重要通话或录音前，建议关闭两项关机功能。**

## 安装与启用

1. 从[发行版页面](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.1)下载 `BatteryHub-Smooth-H9II-1.1.5-h9ii.1-win-x64.zip`。程序未经数字签名，请用同页的 `SHA256SUMS.txt` 校验文件。
2. 退出正在运行的 BatteryHub，将 ZIP 完整解压到独立目录，双击 `BatteryHub.exe`。可从托盘菜单的 **关于社区版** 核对版本。部分偏好与已有的 BatteryHub 共用。
3. 将 USB 接收器拨到 **PC**，让电脑和蓝牙设备同时连上耳机。进入 **设置 → 声音与快捷键**，开启 **耳机控制（HeadsetControl）**。
4. 在 **INZONE H9 II** 下找到 **双连静音后关机**。可选 5、10、15、30、60 分钟，或选择 **自定义分钟数…** 输入 1 至 1440 之间的整数。选择 **关闭** 可停用计时。

双连关机仅支持 **INZONE H9 II（WH-G910N）**。耳机和 PC 模式接收器的固件都必须是 `01.001.000`。计时功能已内置，电脑无需另装 HeadsetControl，手机或平板也无需安装应用。

> [!WARNING]
> **电脑关机时立即关闭耳机** 是另一个独立开关，默认关闭。开启后，即使 iPad 正在播放，Windows 正常关机时也会尝试立即关闭耳机。希望继续用平板听歌时，请保持此项关闭。

**休眠和关机期间**，电脑无法发送关机指令。恢复后若保存的进度有效、两端仍空闲，可续算离线时间。若计时已经到期，会再检查约 1 分钟。离线期间的蓝牙播放可能被漏掉。

若设备菜单里还有 **断连后自动关机**，那是耳机自带的计时功能，需要两路连接都断开才可能触发。[查看三项设置的区别和 1 分钟试用方法](docs/H9-II.md)

## 小字号前后对比

![同一台电脑上的任务栏与设备卡片。上方为原版，下方为优化版，局部放大 5 倍。](docs/text-preview.png)

观察 `Wireless Mouse` 中的 `e`、`s` 以及电量数字的弧线。程序在水平和垂直方向各用两倍分辨率绘制符合条件的整段文字，再合并像素。原有布局仍按原字号测量。无需安装字体或修改系统设置。

## 验证与反馈

两版渲染代码对照了 320 组布局和 594 项文字测量值，结果一致。此前开发版在一次双连实测中，空闲约 61.5 秒后收到关机应答，随后无线连接断开。本社区包通过了离线计时测试，未再发送实机关机请求。完整的 30 分钟实机关机和 Windows 真实关机尚未验证。

请在本社区仓库反馈问题，附版本号、缩放比例或固件版本及复现步骤。提交前请遮挡用户名和设备地址。

[编译与离线测试](docs/BUILD.md) · [隐私说明](PRIVACY.md) · [改动记录](CHANGELOG.md) · [兼容性与技术来源](docs/H9-II.md#来源与边界)

## 来源与许可

Copyright (C) 2026 BatteryHub contributors

社区维护者于 2026 年 12 月 24 日修改了 [BatteryHub 上游源码](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7)。修改后的程序整体按 [GNU GPL 第 3 版或任何后续版本](LICENSE) 发布，可依许可使用、修改及再分发。在法律允许的范围内不作担保。便携包的 `Source` 目录附有完整对应源码。

感谢 [krisgfx9 和上游贡献者](docs/CREDITS.md)。[第三方许可与署名](THIRD_PARTY_NOTICES.txt)随包提供。本项目独立维护，未获 Sony 或 BatteryHub 上游背书。产品名称仅用于说明来源或兼容性。
