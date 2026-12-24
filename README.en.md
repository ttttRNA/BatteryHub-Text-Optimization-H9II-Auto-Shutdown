# BatteryHub Text Optimization + H9 II Auto Shutdown

[简体中文](README.md) · **English**　|　[Headset guide](docs/H9-II.en.md) · [Build and test](docs/BUILD.en.md)

**[Download for Windows x64](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.1/BatteryHub-Smooth-H9II-1.1.5-h9ii.1-win-x64.zip)** · [Pre-release v1.1.5-h9ii.1](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.1) · [SHA-256 checksums](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.1/SHA256SUMS.txt) · [GPL-3.0-or-later](LICENSE)

Check wireless device batteries on the Windows taskbar with smoother text for names and percentages. If you use an INZONE H9 II, you can also **turn the headset off after both your PC and tablet have been idle for a set time**. Both devices can stay connected until the headset powers off.

This is an unofficial community build of [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/releases/tag/v1.1.5). For smoother text, just extract and run the app. Both headset power options are off by default.

## Will the headset turn off while my iPad is playing?

Suppose your PC uses the 2.4 GHz USB receiver, your iPad uses Bluetooth, and you set the idle timer to **30 minutes**.

| What happens | What the idle timer does |
| --- | --- |
| The PC is quiet and the headset reports iPad playback | Stays stopped |
| Both devices pause and stay connected | Starts once the app confirms both sources are idle |
| The app detects playback on either device after 25 minutes | Resets. The next quiet period must last the full 30 minutes |
| Both sources stay idle for 30 minutes | Checks both connections and audio activity again, then requests power-off if the checks pass |

BatteryHub infers Bluetooth activity from headset status reports. It cannot see the iPad's media player. Short alerts, calls and some apps may be misclassified. On the PC, an active audio session can keep the timer stopped even at zero volume. **Turn both power options off before important calls or recordings.**

## Install and set up

1. Download `BatteryHub-Smooth-H9II-1.1.5-h9ii.1-win-x64.zip` from the [release page](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.1). This portable build is unsigned. Compare its hash with `SHA256SUMS.txt` on the same page.
2. Quit any running copy of BatteryHub. Extract the entire ZIP into its own folder and run `BatteryHub.exe`. Choose **About this edition** in the tray menu to check the version. Some preferences are shared with other BatteryHub installations.
3. Set the USB receiver to **PC** and connect both devices to the headset. Open **Settings → Sound and shortcuts** and enable **Headset controls (HeadsetControl)**.
4. Under **INZONE H9 II**, choose **Power off when both sources are idle**. Pick 5, 10, 15, 30 or 60 minutes, or choose **Custom minutes...** and enter a whole number from 1 to 1440. Choose **Off** to disable the timer.

The timer supports the **INZONE H9 II (WH-G910N)** with the USB receiver in PC mode. Both the headset and receiver must run firmware `01.001.000`. The timer is built in. You can use it without installing HeadsetControl or a companion app on your phone or tablet.

> [!WARNING]
> **Power off with Windows** is a separate option, off by default. When enabled, it attempts to turn off the headset as Windows shuts down, even during iPad playback. Leave it off to keep listening on your tablet.

**During sleep or shutdown**, the PC cannot send a power-off command. When BatteryHub resumes with a valid saved timer and both sources still appear idle, it can count the time offline. If the timer has expired, it checks for another minute. It can miss Bluetooth playback that occurred while the PC was offline.

If you see **Power off after disconnect** in the device menu, that setting controls the headset's own timer. It requires both links to disconnect. [Compare the three settings and try a one-minute test](docs/H9-II.en.md).

## Small text before and after

![The original BatteryHub above the community build, with a 5× detail of the same device name and examples at normal size.](docs/text-preview.en.png)

Look at the curves of the `e` and `s` in `Wireless Mouse` and the battery percentages. BatteryHub draws eligible text at twice the resolution in each direction and averages the samples. Layout measurements still use the original font size. No new fonts or system settings are required.

## Testing and feedback

The original and updated renderers matched across 320 layouts and 594 text measurements. In one hardware test, an earlier development build received a power-off acknowledgment after about 61.5 seconds of idle time. The wireless link then dropped. This community build passed offline timer tests. It has not been used to repeat the hardware shutdown test. A full 30-minute hardware run and an actual Windows shutdown remain untested.

Please report issues in this community repository. Include the build version, display scaling or firmware versions, and steps to reproduce the issue. Remove usernames and device addresses before posting.

[Build and offline tests](docs/BUILD.en.md) · [Privacy](PRIVACY.en.md) · [Changelog](CHANGELOG.en.md) · [Compatibility research](docs/H9-II.en.md#sources-and-scope)

## Credits and license

Copyright (C) 2026 BatteryHub contributors

Community contributors modified the [upstream BatteryHub source](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7) on December 24, 2026. You may use, modify and redistribute the entire modified application under [GNU GPL version 3 or any later version](LICENSE). It comes without warranty to the extent permitted by law. The portable ZIP includes the complete corresponding source in `Source`.

Thanks to [krisgfx9 and the upstream contributors](docs/CREDITS.md). See the [third-party notices](THIRD_PARTY_NOTICES.txt) for additional credits and licenses. This project is independently maintained. Neither Sony nor the upstream BatteryHub project endorses it. Product names identify the original project and compatible hardware.
