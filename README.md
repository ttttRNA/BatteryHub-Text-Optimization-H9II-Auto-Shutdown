# BatteryHub 文本优化 + H9 II自动关机

**简体中文** · [English](README.en.md)　|　[耳机使用指南](docs/H9-II.md) · [编译与测试](docs/BUILD.md)

**[下载 Windows x64 便携包](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.3/BatteryHub-Smooth-H9II-1.1.5-h9ii.3-win-x64.zip)** · [预发布版 v1.1.5-h9ii.3](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.3) · [SHA-256 校验](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.3/SHA256SUMS.txt) · [GPL-3.0-or-later](LICENSE)

这是基于 [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/releases/tag/v1.1.5) 的非官方社区版。任务栏上的设备名称和电量数字更平滑，**Sony INZONE H9 II** 现在可以从右键菜单、电量历史或仪表盘一键关机，也可以按需开启两种自动关机方式。

## 本次修复 · 耳机随 Windows 关机

如果电脑关机后 H9 II 还开着，请升级到 **v1.1.5-h9ii.3**。旧版在 Windows 通知带有“强制结束”标志时可能漏发指令。现在 BatteryHub 会提前准备接收器，等 Windows 确认关机并核对系统事件后再发送。重启、注销、休眠和取消关机均不触发。

在 **设置 → 声音与快捷键** 打开 **耳机控制（HeadsetControl）**，再在 **INZONE H9 II** 下打开 **电脑关机时立即关闭耳机**。首次使用默认关闭，升级沿用社区版原设置。**即使手机或平板正在播放，这项设置也会尝试关闭耳机。**

[查看上次关机结果](docs/H9-II.md#关机诊断) · [上一版 v1.1.5-h9ii.2](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.2)

## 一键关闭 H9 II

**最快的方式**是右键单击任务栏上的 BatteryHub 小组件或托盘图标，展开 **Sony INZONE H9 II**，点击底部的 **立即关闭耳机**。如果正在查看「电量历史」，点耳机名称旁的 **关闭耳机** 即可。

**点击一次即请求整机关机，没有二次确认。正在通过耳机播放的电脑和 iPad 声音、通话都会中断。**

![上方为电量历史里的关闭耳机按钮，下方为 H9 II 右键子菜单底部的立即关闭耳机。](docs/h9-shortcuts.png)

**仪表盘也有两个入口。** 在「概览」点 H9 II 卡片右上角的红色电源键，在「设备详情」点名称旁的 **关闭耳机**。四处作用相同，无需开启自动计时，也无需连接蓝牙。

![仪表盘中的两个入口。上方为概览卡片右上角的电源键，下方为设备详情中名称旁的关闭耳机按钮。](docs/h9-power.png)

*上图使用示例设备和电量，菜单会随已安装组件变化。* 若看不到按钮，请把接收器拨到 **PC**，连接耳机并开启 **设置 → 声音与快捷键 → 耳机控制（HeadsetControl）**。[查看适配条件和反馈提示](docs/H9-II.md#一键关机)

## H9 II 的两种自动关机方式

**玩完电脑游戏，还想用 iPad 听歌？** 电脑通过 2.4 GHz 接收器、iPad 通过蓝牙连接耳机，两边都不用断开。像下图这样只开启「双连静音后关机」，检测到任一端仍在播放时就不会倒计时。

![INZONE H9 II 设置示例。双连静音后关机设为 30 分钟，电脑关机时立即关闭耳机已关闭。](docs/h9-ii-settings.png)

| 自动关机设置 | 什么时候关机 | iPad 正在播放时 |
| --- | --- | --- |
| **双连静音后关机** | 电脑与蓝牙端连续空闲达到设定时长，复查通过后请求关机。可自定义 **1–1440 分钟** | 检测到播放就清零，下一次从头计时 |
| **电脑关机时立即关闭耳机** | 确认 Windows 关机后立即尝试关闭耳机。重启、注销和睡眠不触发 | **可能打断音乐和通话** |

**两项默认都关闭。** 图中选择了 30 分钟，第二项保持关闭。「正在等待 2.4 GHz 和蓝牙同时连接」表示还没开始计时。

假设两端已空闲 25 分钟，这时你用 iPad 放了一首歌。BatteryHub 检测到播放就会清零，等歌曲结束、两端重新空闲后，**再从头计满 30 分钟**。

> [!WARNING]
> 蓝牙活动由耳机状态推断，BatteryHub 无法直接读取 iPad 播放器。短提示音、通话和部分应用可能被误判。重要通话或录音前请关闭这两项功能。

## 安装与启用

1. 从[发行版页面](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.3)下载 `BatteryHub-Smooth-H9II-1.1.5-h9ii.3-win-x64.zip`。程序未经数字签名，请用同页的 `SHA256SUMS.txt` 校验文件。
2. 退出正在运行的 BatteryHub，将 ZIP 完整解压到独立目录，双击 `BatteryHub.exe`。可从托盘菜单的 **关于社区版** 核对版本。部分偏好与已有的 BatteryHub 共用。
3. 将 USB 接收器拨到 **PC**，连接 H9 II。进入 **设置 → 声音与快捷键**，开启 **耳机控制（HeadsetControl）**。
4. 手动关机可直接用上图中的任一入口。若要用双连计时，再连接蓝牙设备，在 **INZONE H9 II** 下找到 **双连静音后关机**。可选 5、10、15、30、60 分钟，或选择 **自定义分钟数…** 输入 1 至 1440 之间的整数。选择 **关闭** 可停用计时。需要耳机随电脑一起关机时，再单独打开下方的 **电脑关机时立即关闭耳机**。

以上手动和自动关机功能仅支持 **INZONE H9 II（WH-G910N）**。耳机和 PC 模式接收器的固件都必须是 `01.001.000`。这三项功能均已内置，电脑无需另装 HeadsetControl，手机或平板也无需安装应用。

**休眠和关机期间**，电脑无法发送关机指令。恢复后若保存的进度有效、两端仍空闲，可续算离线时间。若计时已经到期，会再检查约 1 分钟。离线期间的蓝牙播放可能被漏掉。

若设备菜单里还有 **断连后自动关机**，那是耳机自带的计时功能，需要两路连接都断开才可能触发。[查看三项设置的区别和 1 分钟试用方法](docs/H9-II.md)

## 小字号前后对比

![同一台电脑上的任务栏与设备卡片。上方为原版，下方为优化版，局部放大 5 倍。](docs/text-preview.png)

观察 `Wireless Mouse` 中的 `e`、`s` 以及电量数字的弧线。程序在水平和垂直方向各用两倍分辨率绘制符合条件的整段文字，再合并像素。原有布局仍按原字号测量。无需安装字体或修改系统设置。

## 验证与反馈

本版通过了 6,144 组 Windows 会话结束模拟测试和 4,800 组手动关机模拟测试。另一次测试用同一套关机逻辑模拟 Windows 通知，真实 H9 II 收到指令并关机，电脑一直开着。实际关机时，若 USB 提前断电，指令仍可能无法送达。

文字渲染对照覆盖 320 组布局和 594 项文字测量值。此前开发版在一次双连实测中，空闲约 61.5 秒后收到关机应答，随后无线连接断开。完整的 30 分钟实机计时和 Windows 真实关机尚未验证。

请在本社区仓库反馈问题，附版本号、缩放比例或固件版本及复现步骤。提交前请遮挡用户名和设备地址。

[编译与离线测试](docs/BUILD.md) · [隐私说明](PRIVACY.md) · [改动记录](CHANGELOG.md) · [兼容性与技术来源](docs/H9-II.md#来源与边界)

## 来源与许可

Copyright (C) 2026 BatteryHub contributors

社区维护者于 2026 年 12 月 28 日修改了 [BatteryHub 上游源码](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7)。修改后的程序整体按 [GNU GPL 第 3 版或任何后续版本](LICENSE) 发布，可依许可使用、修改及再分发。在法律允许的范围内不作担保。便携包的 `Source` 目录附有完整对应源码。

感谢 [krisgfx9 和上游贡献者](docs/CREDITS.md)。[第三方许可与署名](THIRD_PARTY_NOTICES.txt)随包提供。本项目独立维护，未获 Sony 或 BatteryHub 上游背书。产品名称仅用于说明来源或兼容性。
