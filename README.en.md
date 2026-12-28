# BatteryHub Text Optimization + H9 II Auto Shutdown

[简体中文](README.md) · **English**　|　[Headset guide](docs/H9-II.en.md) · [Build and test](docs/BUILD.en.md)

**[Download for Windows x64](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.3/BatteryHub-Smooth-H9II-1.1.5-h9ii.3-win-x64.zip)** · [Pre-release v1.1.5-h9ii.3](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.3) · [SHA-256 checksums](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/download/v1.1.5-h9ii.3/SHA256SUMS.txt) · [GPL-3.0-or-later](LICENSE)

This unofficial build of [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/releases/tag/v1.1.5) smooths device names and battery percentages on the Windows taskbar. For the **Sony INZONE H9 II**, it adds one-click power-off and two optional automatic shutdown rules.

## Fix for headsets that stay on after Windows shuts down

**v1.1.5-h9ii.3** fixes a missed power-off request when Windows marks the session end as critical. BatteryHub prepares the receiver early and waits for a confirmed shutdown and a matching Windows event before it sends the command. Restarts, sign-outs, sleep and cancelled shutdowns do not trigger this rule.

Enable **Settings → Sound and shortcuts → Headset controls (HeadsetControl)**, then turn on **Power off with Windows** under **INZONE H9 II**. The option starts off and keeps your previous community setting on upgrade. **It can interrupt playback and calls on a connected phone or tablet.**

[Check the last shutdown attempt](docs/H9-II.en.md#shutdown-diagnostics) · [Previous release v1.1.5-h9ii.2](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.2)

## Turn off the H9 II with one click

**From the taskbar**, right-click the BatteryHub widget or tray icon, open the **Sony INZONE H9 II** submenu and select **Power off now** at the bottom. In **Battery history**, click **Power off headset** next to the headset name.

**One click requests power-off without a confirmation dialog. Turning off the headset interrupts PC and Bluetooth audio, including calls.**

![The Power off headset button in Battery history and the Power off now action at the bottom of the H9 II tray submenu.](docs/h9-shortcuts.en.png)

**On the dashboard**, click the red power icon at the top right of the H9 II card in **Overview**, or **Power off headset** beside its name in **Device Details**. All four controls work with the idle timer off and without a Bluetooth connection.

![The red power icon on the H9 II card in Overview, above the Power off headset button beside its name in Device Details.](docs/h9-power.en.png)

*Device names and battery levels are examples. Menu entries depend on installed components.* If the button is missing, switch the receiver to **PC**, connect the headset and enable **Settings → Sound and shortcuts → Headset controls (HeadsetControl)**. [Check compatibility and status messages](docs/H9-II.en.md#one-click-power-off)

## Two ways to turn off the H9 II automatically

**Finished gaming on your PC but still listening on your iPad?** Leave the PC connected through the 2.4 GHz receiver and the iPad connected over Bluetooth. Enable only **Power off when both sources are idle**, as shown below. The timer will not count down while BatteryHub detects playback on either device.

![INZONE H9 II settings in Chinese. The idle timer is set to 30 minutes and Power off with Windows is off.](docs/h9-ii-settings.png)

| Automatic setting | When it requests power-off | While the iPad is playing |
| --- | --- | --- |
| **Power off when both sources are idle** | Both sources stay idle for **1–1440 minutes**, then the app checks them again | Detected playback resets the timer |
| **Power off with Windows** | Immediately on a confirmed Windows shutdown. Restart, sign-out and sleep do not trigger it | **Can interrupt Bluetooth playback** |

**Both options are off by default.** The screenshot shows a 30-minute timer with the second option off. The status message says the app is waiting for both the 2.4 GHz and Bluetooth links to connect. The timer has not started yet.

**Example with a 30-minute timer.** After 25 quiet minutes, you play a song on the iPad. When BatteryHub detects playback, it discards those 25 minutes. Once both sources are idle again, the full 30 minutes must pass.

> [!WARNING]
> BatteryHub infers Bluetooth activity from headset reports. It cannot read the iPad's player directly. Short alerts, calls and some apps may be misclassified. Turn off both options before important calls or recordings.

## Install and set up

1. Download `BatteryHub-Smooth-H9II-1.1.5-h9ii.3-win-x64.zip` from the [release page](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.3). This portable build is unsigned. Compare its hash with `SHA256SUMS.txt` on the same page.
2. Quit any running copy of BatteryHub. Extract the entire ZIP into its own folder and run `BatteryHub.exe`. Choose **About this edition** in the tray menu to check the version. Some preferences are shared with other BatteryHub installations.
3. Set the USB receiver to **PC** and connect the H9 II. Open **Settings → Sound and shortcuts** and enable **Headset controls (HeadsetControl)**.
4. For manual power-off, use any of the four controls above. To use the timer, also connect a Bluetooth device. Under **INZONE H9 II**, choose **Power off when both sources are idle**. Pick 5, 10, 15, 30 or 60 minutes, or choose **Custom minutes...** and enter a whole number from 1 to 1440. Choose **Off** to disable the timer. Enable **Power off with Windows** separately if you want the headset to turn off with your PC.

All three controls support the **INZONE H9 II (WH-G910N)** with the USB receiver in PC mode. Both the headset and receiver must run firmware `01.001.000`. All three are built in. You can use them without installing HeadsetControl or a companion app on your phone or tablet.

**During sleep or shutdown**, the PC cannot send a power-off command. When BatteryHub resumes with a valid saved timer and both sources still appear idle, it can count the time offline. If the timer has expired, it checks for another minute. It can miss Bluetooth playback that occurred while the PC was offline.

If you see **Power off after disconnect** in the device menu, that setting controls the headset's own timer. It requires both links to disconnect. [Compare the three settings and try a one-minute test](docs/H9-II.en.md).

## Small text before and after

![The original BatteryHub above the community build, with a 5× detail of the same device name and examples at normal size.](docs/text-preview.en.png)

Look at the curves of the `e` and `s` in `Wireless Mouse` and the battery percentages. BatteryHub draws eligible text at twice the resolution in each direction and averages the samples. Layout measurements still use the original font size. No new fonts or system settings are required.

## Testing and feedback

This release passed 6,144 simulated Windows end-session cases and 4,800 manual power-off cases. In a separate test, a simulated Windows shutdown using the same logic turned off a physical H9 II while the PC stayed on. During an actual shutdown the USB receiver could lose power before the command arrives.

Text rendering comparisons covered 320 layouts and 594 measurements. An earlier development build received an acknowledgment about 61.5 seconds after both sources went idle. The wireless link then dropped. A full 30-minute hardware run and an actual Windows shutdown remain untested.

Please report issues in this community repository. Include the build version, display scaling or firmware versions, and steps to reproduce the issue. Remove usernames and device addresses before posting.

[Build and offline tests](docs/BUILD.en.md) · [Privacy](PRIVACY.en.md) · [Changelog](CHANGELOG.en.md) · [Compatibility research](docs/H9-II.en.md#sources-and-scope)

## Credits and license

Copyright (C) 2026 BatteryHub contributors

Community contributors modified the [upstream BatteryHub source](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7) on December 28, 2026. You may use, modify and redistribute the entire modified application under [GNU GPL version 3 or any later version](LICENSE). It comes without warranty to the extent permitted by law. The portable ZIP includes the complete corresponding source in `Source`.

Thanks to [krisgfx9 and the upstream contributors](docs/CREDITS.md). See the [third-party notices](THIRD_PARTY_NOTICES.txt) for additional credits and licenses. This project is independently maintained. Neither Sony nor the upstream BatteryHub project endorses it. Product names identify the original project and compatible hardware.
