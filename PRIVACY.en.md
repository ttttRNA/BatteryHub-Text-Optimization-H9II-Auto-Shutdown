# Local data and feedback

[Project home](README.en.md) · [简体中文](PRIVACY.md)

BatteryHub reads device identifiers, battery levels and audio endpoint information to support device discovery, history, tray controls and shortcuts. Preferences and history can be stored in the Windows user profile, including `HKCU\Software\WirelessBattery`. Some settings are shared with other BatteryHub builds run by the same Windows user. The portable ZIP contains no personal profile.

The upstream updater and online reporting form have been removed. Choosing **Copy** for an unrecognized device puts its details on the Windows clipboard. If you have enabled Windows clipboard sync, Windows may sync that content. Diagnostic commands, saved logs and optional third-party tools can expose additional device details.

## H9 II power controls

Power buttons on the dashboard, in Battery history and in the device menu check the USB receiver, wireless link, firmware and update status locally. If those checks pass, BatteryHub sends one power-off request. The manual action does not access the Bluetooth device's media or save a history of button clicks.

The idle timer checks headphone output levels, active playback and microphone sessions, and status reports from the receiver. It does not record audio or read your phone's or tablet's playlist. To continue a timer across sleep or shutdown, the app may save a receiver container ID, a timestamp, elapsed idle time, the selected duration and a data format version.

With **Power off with Windows** enabled, BatteryHub reads the action, timestamp and record ID of the latest User32 system event 1074 to distinguish shutdown from restart. The value `Community1H9IILastShutdownCheck` under `HKCU\Software\WirelessBattery` stores only the latest diagnostic status, including time, stage, session flags, action, event record ID, error code, timing and acknowledgment status. It stays on this PC and is never uploaded automatically.

Both automatic options use community-specific settings and start disabled. Both can turn off the physical headset. See the [headset guide](docs/H9-II.en.md).

## Reporting an issue

Include your build version, the relevant settings, display scaling and steps to reproduce the issue. Remove usernames, addresses, serial numbers and application titles from screenshots. Please keep personal folders, full diagnostic logs, raw device traffic, Windows event exports and vendor software out of public issues.
