# INZONE H9 II headset guide

[Project home](../README.en.md) · [简体中文](H9-II.md)

BatteryHub can request power-off while the PC and a Bluetooth device are still connected to the same headset. The timer runs on Windows. The tablet or phone needs no app.

## One-click power-off

1. Switch the INZONE H9 II (WH-G910N) USB receiver to **PC**, plug it in and connect the headset. Both devices must run firmware `01.001.000`.
2. Enable **Settings → Sound and shortcuts → Headset controls (HeadsetControl)**. The separate HeadsetControl executable is optional. Both automatic options can stay off.
3. Use any control below. All four share the same command and repeat-click protection.

| Where | What to click |
| --- | --- |
| Taskbar widget or tray icon | Right-click, open **Sony INZONE H9 II** and choose **Power off now** at the bottom. |
| Battery history | Click **Power off headset** next to the headset name. A saved reading alone never enables the button. |
| Dashboard → Overview | Click the red power icon at the top right of the H9 II card. |
| Dashboard → Device Details | Click **Power off headset** next to the headset name. |

**One click requests power-off without a confirmation dialog.** A manual request can interrupt PC and Bluetooth audio, including calls. It needs neither Bluetooth nor an idle period. The menu shows a Bluetooth warning. On the dashboard and in history, hover over the button or focus it with the keyboard to see the warning.

| What you see | What to do |
| --- | --- |
| No button | Check Headset controls and PC mode. Wait for a connected headset with a current battery reading. The button stays hidden for Bluetooth alone, old readings or ambiguous targets. |
| Checking the receiver | Wait while BatteryHub checks the receiver, wireless link, update state and firmware. Failed checks block the request. |
| Power-off request acknowledged | The request received a reply. Check the headset or link to confirm that power actually went off. |
| No reply or failed check | Check whether the headset has disconnected, then check the receiver and firmware. BatteryHub does not retry automatically. Avoid retrying during firmware updates. |

A single action issues at most one request. The button ignores repeat clicks for about six seconds after the result and disappears once the headset disconnects. Manual use leaves both automatic settings unchanged. Disable Headset controls to hide the button and suspend both automatic options.

## Choose an automatic power option

| Setting | When it acts | Initial state |
| --- | --- | --- |
| **Power off when both sources are idle** | Both links stay connected and the PC and headset report no activity for the selected time. BatteryHub checks again before sending a request. | Off |
| **Power off with Windows** | BatteryHub attempts to turn off the headset immediately on a confirmed shutdown, even during Bluetooth playback or calls. | Off |

Both options require **Settings → Sound and shortcuts → Headset controls (HeadsetControl)**. The timer, shutdown preference and saved progress have their own settings in this edition. Check them if you have run this community build before. The separate HeadsetControl program is optional.

If you install [HeadsetControl](BUILD.en.md#optional-headsetcontrol), you may also see **Power off after disconnect** in the device menu. This changes the headset's own setting. Under Sony's factory behavior, both links must be disconnected, Bluetooth pairing must be inactive and the headset must be off charge. See [Sony's help guide, page 30](https://helpguide.sony.net/mdr/2987/v1/en/print.pdf#page=30). The menu shows your last selection and may differ from the current device setting.

## How BatteryHub detects idle time

- **Hardware.** The controls require the INZONE H9 II (WH-G910N), its USB receiver in PC mode and firmware `01.001.000` on both. The first-generation H9, OTHER mode, Bluetooth alone and other firmware versions are outside this build's supported configuration.
- **PC.** BatteryHub checks the headset's Game and Chat output peaks, active playback sessions and available headset microphone sessions. An app can keep a playback session active at zero volume. Audio sent to another speaker may have no effect on the headset timer.
- **Bluetooth.** BatteryHub infers activity from status reports received through the USB receiver. It cannot see the remote device's media player. New activity, failed queries and ambiguous status can prevent or reset the countdown. Some alerts, calls and apps may be misclassified.
- **At expiry.** The idle timer checks the receiver, firmware, both links and audio activity again. Disable both options before important calls, games or recordings.
- **After sleep or shutdown.** The PC cannot send a command while offline. If BatteryHub saved a valid timer and finds both sources idle again, the offline interval can count. An overdue timer gets another minute of observation. The app cannot detect Bluetooth playback that started and ended while the PC was offline. Quitting the app manually does not save progress for this purpose.
- **Windows shutdown.** BatteryHub prepares the receiver when Windows asks applications to exit. It makes a single attempt after Windows confirms shutdown, a recent system event 1074 indicates power-off and the device checks pass. The notifications may carry `ENDSESSION_CRITICAL`. Restart, sign-out, sleep, cancellation and ambiguous actions do not trigger this rule. The PC cannot send a delayed command after it turns off.

## Shutdown diagnostics

If the headset stays on, check that the option was enabled, BatteryHub was running and the receiver was in PC mode. After signing in again, run this PowerShell command. Check the timestamp in case the result is from a previous session.

```powershell
Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\WirelessBattery' -Name Community1H9IILastShutdownCheck -ErrorAction SilentlyContinue
```

- `acknowledged` means the headset acknowledged the request. Check the power light to confirm it turned off.
- `sent-no-reply` means the command was sent without a valid reply. BatteryHub does not send it again.
- `cancelled`, `restart` and `action-unverified` indicate cancellation, restart or insufficient evidence for shutdown.
- `receiver-unavailable` and `headset-offline` indicate that the app could not open the receiver or the headset was offline.

If Windows ends the app or disables USB early, or if the PC loses power, the operation may fail without leaving a new entry. Include the build version and `stage` value when reporting issues.

## Try a one-minute test

Choose a time when an unexpected power-off is safe. Avoid testing during calls or firmware updates.

1. Keep **Power off with Windows** off. Connect both devices and set **Power off when both sources are idle** to one minute.
2. Play audio on either device and watch the status under **INZONE H9 II**. Detected playback should stop or reset the countdown.
3. Pause playback on both devices. Keep both connected. If the checks pass after a minute of confirmed idle time, the headset will actually power off.
4. Restore your preferred duration or select **Off**. Your choice persists after the app exits.

For a simulation without sending device commands, use [the offline tests](BUILD.en.md#offline-tests).

## What has been tested

An earlier development build powered off a WH-G910N twice in direct hardware tests. In a separate dual-connection test it received a power-off acknowledgment about 61.5 seconds after idle detection began. The wireless link then dropped.

This release passed 6,144 simulated end-session cases plus tests for cancellation, late events, a change to restart, device failures and duplicate requests. The four manual controls were tested with simulated devices.

A separate development test used the same shutdown decision and transmission code with simulated Windows notifications carrying `ENDSESSION_CRITICAL`. A physical H9 II acknowledged the request and disconnected. The user confirmed that it powered off. The PC stayed on. Message timing and USB availability during an actual Windows shutdown remain unverified, as does a full 30-minute hardware timer run.

## Sources and scope

| Topic | Public references | Scope |
| --- | --- | --- |
| INZONE connections | [Upstream BatteryHub driver](https://github.com/krisgfx9/Wireless-Device-Battery-Monitor/blob/c745b8f81357fd368a506d3080117f50b14d82f7/src/drivers/sony_inzone_protocol.h) and [inzone-settings notes](https://github.com/slauzinho/inzone-settings/blob/3806a2a30fa3f6221e43a5978a8c1c28de7c1285/PROTOCOL.md) | Community observations. The manufacturer has made no compatibility commitment to this project. |
| USB reports and status | [Report layout](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/crates/akg-race/src/lib.rs#L79-L87), [status identifier](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/docs/FUNCTIONS_full.md#L104) and [INZONE notifications](https://github.com/slauzinho/inzone-settings/blob/3806a2a30fa3f6221e43a5978a8c1c28de7c1285/PROTOCOL.md#L181-L220) | References from other models were used for cross-checks. The H9 II activity rule relies on playback and pause observations on this model. |
| Power-off event | [JBL research](https://github.com/Wayn-Git/JBL-Headphones-Linux/blob/16d7f18b57a89cfaffe4d87724d09eb0c72a5871/docs/PROTOCOL.md#L167-L170) and two AKG implementations from [Yared98](https://github.com/Yared98/akg-n9-control/blob/ed48c0569e48003bbc212ef82c3b86d08793d6f0/crates/akg-race/src/lib.rs#L300-L305) and [SanaMinaTZT](https://github.com/SanaMinaTZT/akg-n9-hybrid-windows/blob/3af5692e21b2728a08dc5cf9edad2c575cd93b1b/src-tauri/src/protocol.rs#L944-L953) | Other hardware or firmware may respond differently. |

Early interoperability research examined and called locally installed INZONE Hub components and observed their interfaces and device communications. No clean-room development or Sony authorization is claimed. The current C++ implementation uses Windows audio interfaces and USB HID. The distribution contains no Sony software, SDK, firmware, raw traffic logs or vendor-generated data files. The power controls do not modify firmware, EQ or drivers. See [third-party notices](../THIRD_PARTY_NOTICES.txt) for credits and licenses.
