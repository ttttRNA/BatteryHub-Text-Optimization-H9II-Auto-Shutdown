# Build BatteryHub for Windows x64

[Project home](../README.en.md) · [简体中文](BUILD.md)

This portable edition is based on [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7). The source archive includes the C++ code, translations, icon generator, build scripts and offline tests.

## Build

1. Install Visual Studio 2022 or its Build Tools with **Desktop development with C++**, the x64 MSVC toolchain, a Windows 10 or 11 SDK, and the C++/WinRT headers. The build also uses Windows PowerShell.
2. Open **x64 Native Tools Command Prompt for VS 2022** in the source directory. Use a short path without exclamation marks.
3. Run the following commands. The first builds `BatteryHub.exe` in the source root. The second prints its edition and license without opening any devices.

```bat
build-msvc.bat 1.1.5 dev
BatteryHub.exe --build-info
```

The output should include `BatteryHub Smooth + H9 II (Community) 1.1.5-h9ii.3`. The icons are ready to use. To regenerate them from their geometric definitions, run `python scripts\make_icon.py` with Python 3.

The release was built with MSVC 14.44.35207 (cl 19.44.35230), Windows SDK 10.0.26100.0 and C++17. The script uses `/d1trimfile` and `/Brepro` to reduce differences between build directories. Different toolchains or flags may still produce different hashes. The community build does not use upstream installers, signing credentials or update services.

## Offline tests

```bat
test-font.cmd
test-h9.cmd
test-h9.cmd minute
```

- **Text and layout.** The font test checks 320 combinations of display scaling, theme, layout, widget size and battery level. It also checks 594 text measurements across font sizes, weights and character sets. Output goes to `build\text`.
- **Compare with upstream.** Extract the [original v1.1.5 source](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/archive/refs/tags/v1.1.5.zip). Pass the upstream folder containing `src` as the only argument to `test-font.cmd`. This compiles both renderers, compares the measurements byte for byte and creates `build\text\BatteryHub-comparison.png`. Use a trusted copy of the upstream source.
- **Manual power-off.** `test-h9.cmd` runs `tests/h9_manual_test.cpp` across 4800 combinations of link, firmware, update state, query failures, cancellation and missing replies. Each valid request calls a simulated sender at most once.
- **Headset timer.** The standard test checks settings, timer resets, resume behavior, invalid reports and shutdown conditions. The `minute` option repeats those checks and adds a one-minute simulation using a real clock. Both use synthetic events and send no commands to Windows power management or your headset.

From a Visual Studio x64 developer prompt, run the session handler tests with simulated system events, USB devices and registry writes. They cover 6,144 notification combinations plus late events, cancellations, restarts and duplicate requests. The test leaves the PC and headset powered on.

```cmd
powershell.exe -NoProfile -File .\test-h9-end.ps1
```

## Optional HeadsetControl

One-click power-off, the H9 II idle timer and the Windows shutdown option are built in. Other features, such as sidetone controls, may use HeadsetControl. It is a separate application. BatteryHub does not bundle or download it.

If you need these features, download `headsetcontrol-windows-x86_64.exe` from [HeadsetControl 4.3.0](https://github.com/Sapd/HeadsetControl/releases/tag/4.3.0) and check it in PowerShell.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\headsetcontrol-windows-x86_64.exe
```

The SHA-256 for the checked 4.3.0 file is `e371da043710ddb8fc70af77f2ccad1cd03f8c6f49ba423e08764ad7a94a3c40`. Verify the source and hash, rename the file to `headsetcontrol.exe`, put it next to `BatteryHub.exe` and restart BatteryHub. This edition looks for the helper only in that folder. Only place trusted executables there. Other versions have different checksums.

See the [HeadsetControl source](https://github.com/Sapd/HeadsetControl/tree/62e361b085d7716805a3bf524bc9cca3761e0e15) and [license](https://github.com/Sapd/HeadsetControl/blob/4.3.0/license) if you plan to redistribute the helper.
