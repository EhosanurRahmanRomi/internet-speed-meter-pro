# NetPulse 2.1.1

NetPulse shows live download and upload speeds in a small, always-on-top meter for Windows 10 and 11 (x64). Add measured Bluetooth audio traffic or the current LDAC encoder bitrate through BlueCaster.

[**Download the Windows installer**](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/latest/download/NetPulse-Setup.exe) · [Release notes and checksums](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/tag/v2.1.1) · [Build from source](#source-and-build)

![NetPulse floating meter showing download, upload and Bluetooth traffic](docs/images/floating-meter.png)

## Install or upgrade

1. If NetPulse is running, right-click its tray icon and choose **Quit NetPulse**.
2. Run `NetPulse-Setup.exe`. Select **Start with Windows** if you want the meter and tray icon at sign-in.
3. Open NetPulse from the Start menu. Double-click the meter or tray icon to return to the dashboard.

The Windows installer and executable are unsigned. Compare a download with the SHA-256 checksums published with its release. The two ZIP files in the repository root contain the older 1.1 release.

## Customize the meter

Right-click the meter or tray icon and choose **Customize text**. Drag the size slider, enter **8–72 px**, or use the **−** and **+** buttons. Every valid change updates the bar and saves automatically. The right-click menu also has **Larger text** and **Smaller text**.

![The Text panel with live preview, font family, size and opacity sliders, color swatches and style controls](docs/images/text-settings.png)

The preview shows the current readings and the bar's physical dimensions. Large previews scale down to fit the panel. If the frame cuts off a reading, choose **Fit bar to text**. Both **Classic rectangular bar** and **Compact text-only** preserve your text choices.

| To change | Where to go |
| --- | --- |
| Font and style | **Customize → Text**. Choose an installed font, then toggle bold, italic, underline or shadow. Some fonts have limited styles. |
| Text color | **Text**. Pick a swatch or click the hex color button for the Windows color picker. |
| Text opacity | **Text**. Adjust the readings and arrows together from 10% to 100%. |
| Layout and spacing | **Meter & units** switches between horizontal and stacked. **Text** remembers separate 0–32 px gaps for each layout. |
| Background opacity | **Customize → Frame & colors**. Turn on **Show background** and select 0–100%. Text retains its own opacity. |
| Width and height | **Customize → Frame & colors**. Enter pixel dimensions, enable **Exact dimensions** and select **Apply size**. Set either value to 0 to fit the content. Very small frames can clip text. |
| Position | Drag the meter, then use **Lock meter position** in the tray menu. Choose **Restore meter to screen** to recover a hidden or offscreen bar. |
| Refresh rate | **Customize → Startup & app**. Choose an interval from 250 to 3,000 ms. |

<details>
<summary>View the size and opacity controls</summary>

![Frame and colors panel with 35 percent background opacity, three pixels of padding and automatic sizing](docs/images/size-and-colors.png)

</details>

## Bluetooth traffic

### BlueCaster

Install BlueCaster separately and connect your headphones in BlueCaster. Under **Customize → Bluetooth** in NetPulse, enable **Show Bluetooth rate** and **Use BlueCaster**. NetPulse reads BlueCaster's live stream statistics locally and reconnects automatically. This mode needs no USB capture. [Get BlueCaster](https://github.com/SeiyaFunaokaJP/BlueCaster/releases)

- **BT** shows the outgoing media rate in kbps, including media headers. It can briefly read above the encoder bitrate. The averaging window follows the selected refresh interval.
- Enable **Show LDAC bitrate on meter** to display the current encoder bitrate, including changes made by adaptive bitrate. Hover over the NetPulse tray icon to compare both values.
- A dash indicates missing or stale measurements, a paused meter, or another codec while LDAC mode is selected. Silence can still generate traffic.

### Windows Bluetooth with USBPcap

Turn **Use BlueCaster** off for this method.

1. Pair the WH-1000XM6 in Windows. Bluetooth monitoring requires a compatible USB Bluetooth radio and a separate [USBPcap installation](https://desowin.org/usbpcap/). Restart Windows if the driver installer requests it.
2. In **Customize → Bluetooth**, turn on **Show Bluetooth rate**. Approve the capture prompt if Windows displays one.
3. Reconnect the headset once capture starts, then play audio. NetPulse uses the connection event to identify the headset. A dash means a live measurement is unavailable.

**BT** shows the outgoing Bluetooth ACL payload in kilobits per second, including protocol overhead and other traffic on the headset connection. Use the audio driver's status panel to check the active codec and its encoding bitrate. NetPulse measures traffic and leaves codec selection to the driver.

With the option enabled, opening NetPulse manually starts capture. After automatic sign-in launch, use **Start Bluetooth capture**. Turning the option off or quitting the app stops capture. NetPulse processes packets in memory and saves no packet files.

<details>
<summary>View a live WH-1000XM6 reading</summary>

![NetPulse showing 975 kbps of outgoing traffic to a WH-1000XM6 during playback](docs/images/bluetooth-rate.png)

</details>

## Dashboard and usage

The dashboard plots activity, reports peak and session totals, and lets you choose an adapter. **Data usage** shows daily history, a monthly budget and CSV export. The network meter reads Windows adapter counters, including local transfers, while monitoring is active.

Settings and daily totals live in `%LOCALAPPDATA%\NetPulse`. Upgrades preserve usage history. By default, closing the dashboard hides it to the tray.

## Source and build

- **Windows** — Install Visual Studio with the **Desktop development with C++** workload and CMake 3.20 or newer. Run [build-windows.cmd](build-windows.cmd) to build the app and run the core tests.
- **Linux** — Install MinGW-w64 and run `bash build-mingw.sh` to cross-compile the Windows executable.
- **Installer** — With NSIS 3 on your PATH, the build scripts also produce `build/NetPulse-Setup.exe`.

The current binary was built with Zig 0.15.2, C++17 and NSIS 3.13. See the [core tests](tests/core_tests.cpp), [Windows validation results](VALIDATION.md) and [changelog](CHANGELOG.md).

- src/main.cpp - Windows dashboard, meter, networking and settings
- src/core.h - rate calculation and usage history
- src/widget_model.h - physical pixel sizing and launch decisions
- src/bluetooth_core.h - USB/HCI parsing and headset filtering
- src/bluetooth_win.cpp - BlueCaster subscription and optional USBPcap capture
- src/bluecaster.h - stream state, sample averaging and stale data handling
- installer.nsi - Windows installer

API references include [Windows counters](https://learn.microsoft.com/en-us/windows/win32/api/netioapi/nf-netioapi-getiftable2), [layered window API](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-updatelayeredwindow), [USBPcap source](https://github.com/desowin/usbpcap/tree/8dac53227813839841cdd21d0247f6d2fd9e1380).

[MIT License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.txt)
