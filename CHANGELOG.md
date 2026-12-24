# 修改记录

[项目首页](README.md) · [English](CHANGELOG.en.md)

## v1.1.5-h9ii.1 · 2026-12-24

社区维护者基于 [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7) 作出以下改动。

- 在 `src/krispy_ui.cpp` 中对符合条件的 7 至 24 像素普通文字使用二维超采样。保留原始文字测量和异常回退，增加离线布局与文字测试。
- 新增适配 INZONE H9 II 的可选双连空闲关机，支持自定义分钟数、活动重置、到期复核和跨休眠续计。
- 新增独立的随 Windows 正常关机选项，修正可选 HeadsetControl 的原生断连计时菜单和确认处理。两项新增关机选项首次使用时均关闭。
- 为上述改动补充简体中文翻译及离线模拟测试。详见 [H9 II 说明](docs/H9-II.md)。
- 更换社区版程序图标、窗口版本标识和关于对话框。移除节日照片与相应弹窗，保留其余外观设置。
- 移除上游更新器、在线问题提交与赞助入口。未识别设备条目只保留按需复制。`--dump` 不再附加报告模块收集的扩展数据。
- 配套的 HeadsetControl 改为用户可自行安装的独立程序，仅在同目录查找。
- 发布源码按 Windows x64 便携构建范围整理，省略其他平台、安装包、商店元数据和上游自动发布流程。编译和测试见 [BUILD](docs/BUILD.md)。
- 提供简体中文和英文版项目首页、使用指南及字体对比图。

[许可证](LICENSE) · [上游署名](docs/CREDITS.md) · [第三方声明](THIRD_PARTY_NOTICES.txt)
