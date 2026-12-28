# Changelog

[Project home](README.en.md) · [简体中文](CHANGELOG.md)

## v1.1.5-h9ii.3 · 2026-12-28

- Fixed a missed H9 II power-off request when a confirmed Windows shutdown carries `ENDSESSION_CRITICAL`. BatteryHub prepares the receiver early and checks the shutdown event and device state before sending once.
- Added a [local shutdown diagnostic](docs/H9-II.en.md#shutdown-diagnostics) and 6,144 simulated session-end cases. A separate simulated shutdown turned off a real headset while the PC stayed on.
- Existing preferences, the dual-source timer and the four manual controls are unchanged. [Download the previous release](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.2).

## v1.1.5-h9ii.2 · 2026-12-24

- Added one-click H9 II power-off to the tray submenu, Battery history, Overview card and Device Details header. A single click can interrupt Bluetooth audio.
- Show the button for one live H9 II with headset controls enabled. Recheck the PC receiver and firmware, block repeat clicks and avoid automatic retries after a missing reply. Both automatic settings keep their values.
- Added dashboard examples, instructions in English and Chinese, and 4800 offline manual power cases.

[Previous release · v1.1.5-h9ii.1](https://github.com/ttttRNA/BatteryHub-Text-Optimization-H9II-Auto-Shutdown/releases/tag/v1.1.5-h9ii.1)

## v1.1.5-h9ii.1 · 2026-12-24

Community contributors made the following changes to [BatteryHub v1.1.5](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/tree/c745b8f81357fd368a506d3080117f50b14d82f7).

- Render eligible plain text from 7 to 24 pixels using two-dimensional supersampling in `src/krispy_ui.cpp`. Keep the original text measurements and fallback path. Add offline layout and text tests.
- Add an optional INZONE H9 II idle timer with custom durations, activity resets, a final check and support for resuming a saved timer.
- Add a separate power-off option for normal Windows shutdown. Correct the disconnect timer menu and acknowledgment handling for the optional HeadsetControl helper. Both new power options start disabled.
- Add Simplified Chinese labels and offline simulations for the [headset controls](docs/H9-II.en.md).
- Add a community icon, window labels and an About dialog. Remove the seasonal photo and its popup.
- Remove the upstream updater, online feedback forms and sponsorship links. Device details can still be copied on demand. The `--dump` command omits the extra data previously collected by the reporting module.
- Look for the optional HeadsetControl executable only in the same folder as BatteryHub.
- Package the Windows x64 portable build with its corresponding source. Omit other platforms, installers, store metadata and upstream publishing workflows. See the [build guide](docs/BUILD.en.md).
- Provide Simplified Chinese and English project pages, setup instructions and comparison images.

[License](LICENSE) · [Upstream credits](docs/CREDITS.md) · [Third-party notices](THIRD_PARTY_NOTICES.txt)
