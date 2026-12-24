# INZONE H9 II 使用说明与技术来源

[项目首页](../README.md) · [English](H9-II.en.md)

本功能用于 PC 接收器和蓝牙设备同时连接的场景。计时由 Windows 端执行。耳机原生的[断连自动关机](https://helpguide.sony.net/mdr/2987/v1/zh-cn/contents/TP1001997552.html)按设备原有条件运行。

## 两个独立选项

| 设置 | 初始值 | 生效条件 |
| --- | --- | --- |
| 双连静音后关机 | 关闭 | 两路都连接，电脑音频和耳机上报的状态持续符合空闲条件，到期再次核对 |
| 电脑关机时立即关闭耳机 | 关闭 | 在 Windows 正常关机得到确认后尝试发送，可打断仍在播放的蓝牙声音 |

两个选项都以设置中的“耳机控制（HeadsetControl）”总开关为前提。可以不安装 HeadsetControl。两项设置和休眠续计数据使用单独的社区版配置名称。此前运行过本社区版的用户请先检查保存的选项。

如另行安装了可选的 HeadsetControl，设备菜单还可能显示“断连后自动关机”。这是写入耳机原生设置的独立功能。按索尼的出厂设置，需要两路均已断开、耳机未在蓝牙配对且未充电，才会按原生计时关机。菜单反馈反映上次操作，不能当作持续读回的当前值。

## 如何判断空闲

- 需要耳机 WH-G910N、PC 模式 USB 接收器，以及均为 `01.001.000` 的耳机和接收器固件。仅验证这一组硬件。第一代 H9、OTHER 模式、纯蓝牙及其他固件不在本版启用范围内。
- 电脑侧关注 H9 II 的 Game 和 Chat 输出峰值、活动音频会话及可用的耳机麦克风会话。只把音量调到零时，应用可能仍持有活动会话，导致计时无法开始。其他扬声器的播放不代表这副耳机有声音。
- 蓝牙侧依据耳机通过 USB 接收器返回的状态推断。手机或平板无需安装应用。新通知、查询失败或不确定状态会阻止计时或关机。无法保证识别所有短提示音、通话、浏览器或特殊播放器。
- 启用计时后，只有在目标接收器与固件通过检查、两个连接均在线、计时到期且最终状态复核通过时，才会尝试发送关机请求。重要通话或游戏期间请关闭这两个选项。
- 电脑睡眠或关机时不能执行命令。若保存了有效进度且恢复后仍符合条件，可以把离线时间算入。已经超时则再检查约一分钟。程序无法追溯这段时间内的蓝牙播放。手动退出程序不等同于正常休眠或关机。
- “电脑关机时立即关闭耳机”仅尝试处理程序能识别的正常关机。重启、注销、休眠、事件不可用或识别失败时不会触发这条规则。若 Windows 先停用 USB，操作可能无法完成。它不提供离线延迟关机。

## 建议的短时试用

选择没有重要通话的时段。关闭随电脑关机选项，把双连时长设为 1 分钟。先让任意一路正常播放，应当停止或重置计时。再暂停两端并观察设置页。达到条件时耳机会实际关机。试用后改回希望的分钟数，或将计时改为关闭。不要在固件更新期间测试。

## 证据范围

此前开发版本在同一套 WH-G910N 和 PC 接收器上做过两次直接关机操作。另一次双连测试中，开始空闲约 61.5 秒后出现关机应答，随后观察到无线连接断开。上述结果来自开发版本。本社区包已重新编译，执行了 [离线测试](BUILD.md#离线测试)，未再次向真实耳机发出关机请求。没有完成整段 30 分钟实机关机或 Windows 真实关机测试。

## 来源与边界

| 内容 | 可追溯依据 | 限制 |
| --- | --- | --- |
| INZONE 连接查询 | [BatteryHub 上游驱动](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/blob/c745b8f81357fd368a506d3080117f50b14d82f7/src/drivers/sony_inzone_protocol.h) 与 [inzone-settings 协议记录](https://github.com/slauzinho/inzone-settings/blob/3806a2a30fa3f6221e43a5978a8c1c28de7c1285/PROTOCOL.md) | 公开研究，未获得厂商接口承诺 |
| USB 报告与状态通知 | [RACE 报告布局](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/crates/akg-race/src/lib.rs#L79-L87)、[公开状态编号](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/docs/FUNCTIONS_full.md#L104)及 [INZONE 通知记录](https://github.com/slauzinho/inzone-settings/blob/3806a2a30fa3f6221e43a5978a8c1c28de7c1285/PROTOCOL.md#L181-L220) | 跨品牌资料仅供交叉核对。H9 II 的播放判定基于本型号的播放与暂停对照 |
| 关机按键事件 | [JBL 研究](https://github.com/Wayn-Git/JBL-Headphones-Linux/blob/16d7f18b57a89cfaffe4d87724d09eb0c72a5871/docs/PROTOCOL.md#L167-L170)、[AKG 参考一](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/crates/akg-race/src/lib.rs#L300-L305)、[AKG 参考二](https://github.com/SanaMinaTZT/akg-n9-hybrid-windows/blob/3af5692e21b2728a08dc5cf9edad2c575cd93b1b/src-tauri/src/protocol.rs#L944-L953) | 仅在明确的硬件及固件组合上启用，其他设备可能完全不同 |

早期互操作研究接触并调用过本机 INZONE Hub 的组件，检查过其接口信息和设备通信行为。此记录不主张完全隔离开发，也不代表索尼授权或认可。当前实现使用 C++、Windows 音频接口和 USB HID。此包不分发索尼软件、SDK、固件、原始通信日志或厂商生成的数据文件。关机功能不修改耳机固件、均衡器或驱动。参考项目的署名及许可见 [第三方声明](../THIRD_PARTY_NOTICES.txt)。
