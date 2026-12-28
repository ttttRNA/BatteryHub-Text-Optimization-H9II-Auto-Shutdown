# 从源码编译 Windows x64 版本

[项目首页](../README.md) · [English](BUILD.en.md)

此快照以 [上游 v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7) 为基准，针对 Windows x64 便携版整理。仓库包含本版全部 C++ 源码、内置语言、图标源文件、编译脚本和离线测试。

## 编译

1. 安装 Visual Studio 2022 或 Build Tools，选择“使用 C++ 的桌面开发”，包括 MSVC x64、Windows 10 或 11 SDK 及 C++/WinRT 头文件。需要 Windows 自带的 Windows PowerShell。
2. 使用 **x64 Native Tools Command Prompt for VS 2022**，切换到已解压的源码根目录。建议放在简短的路径中，避免路径里出现感叹号。
3. 运行以下两条命令。编译后输出在源码根目录。`--build-info` 只打印构建信息，不访问硬件。

```bat
build-msvc.bat 1.1.5 dev
BatteryHub.exe --build-info
```

预期第二条命令包含 `BatteryHub Smooth + H9 II (Community) 1.1.5-h9ii.3`。图标已经生成，不需要 Python。要从几何定义重新生成，可在根目录用 Python 3 运行 `python scripts\make_icon.py`。工具链版本与构建参数不同可能产生不同的文件哈希。

验证用的工具链为 Visual Studio 2022、MSVC 14.44.35207（cl 19.44.35230）、Windows SDK 10.0.26100.0 和 C++17。脚本使用 `/d1trimfile` 减少编译目录对内部类型名称的影响，链接时启用 `/Brepro`。这些选项依赖 MSVC 版本，跨工具链不能保证哈希一致。本版只提供社区构建通道，未提供官方安装器、自动更新、上游发布任务或签名凭据。

## 离线测试

```bat
test-font.cmd
```

测试遍历 5 种缩放比例、两种明暗主题、4 种布局、两种尺寸和 4 个电量值，共 320 组布局。另按字号、字重和字符组合检查 594 项文字测量值。程序只在 `build\text` 中写入本地测试文件。

要比较上游版本，下载并解压 [v1.1.5 原始源码](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/archive/refs/tags/v1.1.5.zip)，将含 `src` 文件夹的上游根目录作为 `test-font.cmd` 的唯一参数。该命令会额外编译上游渲染代码，逐字节比较尺寸和测量值，并在 `build\text` 下生成 `BatteryHub-comparison.png`。建议只使用已核对的上游代码。

运行 `test-h9.cmd` 可检查计时、恢复、异常报告和 Windows 关机条件。`tests/h9_manual_test.cpp` 还会遍历 4800 组手动关机输入，检查断连、固件不符、更新、查询失败、取消和应答缺失时的行为。有效请求最多调用一次模拟发送函数。`test-h9.cmd minute` 额外执行一分钟实时时钟模拟。测试使用合成输入，不与真实设备通信，也不操作 Windows 电源。

在 Visual Studio x64 开发者命令提示符中运行以下命令，测试会话结束处理逻辑。脚本用模拟对象代替系统事件、USB 设备和注册表写入，覆盖 6,144 组通知组合以及迟到事件、取消、重启和重复请求。测试不会关闭电脑或耳机。

```cmd
powershell.exe -NoProfile -File .\test-h9-end.ps1
```

## 可选的 HeadsetControl

日常电量监测使用内置驱动。一键关机、双连计时和随电脑关机都使用内置实现。本包未附带独立程序 HeadsetControl，也不自动下载它。若要使用某些额外设备或侧音等扩展菜单，可从 [HeadsetControl 4.3.0 发布页](https://github.com/Sapd/HeadsetControl/releases/tag/4.3.0) 下载 `headsetcontrol-windows-x86_64.exe`。在 PowerShell 中核对它的 SHA-256。

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\headsetcontrol-windows-x86_64.exe
```

上游 v1.1.5 第三方声明及已核对的 4.3.0 文件对应 `e371da043710ddb8fc70af77f2ccad1cd03f8c6f49ba423e08764ad7a94a3c40`。确认来源与哈希后将文件改名为 `headsetcontrol.exe`，与 `BatteryHub.exe` 放在同一目录，重启应用。程序仅从本目录调用该组件，请不要把未知可执行文件放在该位置。其他版本的文件哈希不同。

[HeadsetControl 对应源码](https://github.com/Sapd/HeadsetControl/tree/62e361b085d7716805a3bf524bc9cca3761e0e15) 与 [许可证](https://github.com/Sapd/HeadsetControl/blob/4.3.0/license) 由其项目维护。若将该程序另行打包再分发，应单独履行所适用的许可义务。
