# NetPulse

![NetPulse — Network activity, at a glance](docs/images/showcase-banner.svg)

A native Windows desktop app that keeps live download and upload readings close by, with a customizable floating meter and local data usage history.

**Source version 1.1.0 · Windows 10/11 x64 · C++17 / Win32 · MIT**

[Download installer](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/download/network-monitor/NetPulse-Setup.1.exe) · [Release](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/tag/network-monitor) · [Build from source](#build-from-source) · [Validation](VALIDATION.md) · [Changelog](CHANGELOG.md)

*The banner is original illustrative artwork, not an application screenshot or runtime measurement.*

## A small meter with a complete workspace

| At a glance | When you need more |
|---|---|
| Compact download and upload readings | A dashboard with session totals, peak rates and a scrolling graph |
| Text-only transparency or a custom frame | Font, color, padding, opacity, size and layout controls |
| Automatic byte-rate units | Fixed byte units, optional bit rates and binary byte units |
| A meter and tray at sign-in | Daily history, exact-byte CSV export and a monthly usage budget |
| Default-route adapter selection | Specific-adapter or all-physical-adapter monitoring |

Monitoring uses local Windows network counters. No account, ads, telemetry, external assets or background network probes are required.


## Get started

Requires **64-bit Windows 10 or Windows 11**. No Python, Java, .NET runtime, browser, or administrator account is required.

* **Install:** open the downloaded `NetPulse-Setup.1.exe` (or a locally built `NetPulse-Setup.exe`), choose your folder, and complete the setup wizard. Desktop and Start menu shortcuts are created. Uninstall through Windows Settings or the Start menu shortcut.
* **Portable:** put `NetPulse.exe` in a permanent folder and double-click it. “Portable” means no installer is required; settings and history are kept in your Windows account's local app data folder.
* Closing the dashboard hides it to the system tray by default. To fully exit, right-click its tray icon and choose **Quit NetPulse**.

This custom build is **not digitally signed**. Windows may display an unknown-publisher or SmartScreen warning. The source and build instructions are included for inspection and rebuilding. Do not disable Windows security protections.

The [published Windows installer](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/download/network-monitor/NetPulse-Setup.1.exe) is available on [GitHub Releases](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/tag/network-monitor). The repository also retains a [Windows bundle](NetPulse-Windows-x64%20%281%29.zip) and [source archive](NetPulse-Source%20%281%29.zip). The current release lists the installer only.

**Version note:** the existing release is titled **1.0** and tagged **network-monitor**, while the checked-in source identifies **1.1.0**. Its **NetPulse-Setup.1.exe** asset has the same server-reported SHA-256 as **NetPulse-Setup.exe** in [SHA256SUMS.txt](SHA256SUMS.txt). Download links use the actual published asset name.


## Upgrade from 1.0

Quit the old app from its tray menu before running the new installer or replacing the portable executable. Your usage history is retained. On the first 1.1 launch, the old settings are backed up as `settings.ini.v1-backup` and the meter switches to compact defaults: automatic byte units, no background, no border, no graph, three pixels of padding, and dimensions that fit the text. Font, colors, adapter selection, and usage history are preserved. Later launches retain your new customizations.

<details>
<summary><strong>All capabilities</strong></summary>


* Live download/upload speed cards, peak speed, session totals, and a scrolling graph.
* Daily history saved locally; CSV export with exact byte totals.
* Automatic default-route adapter selection, a specific adapter, or all physical adapters.
* Adapter names, descriptions, local IP addresses, connection status, and negotiated link speed.
* Floating desktop meter with stacked or horizontal layout, font picker, size, bold, custom colors, true per-pixel transparency, opacity, an optional graph, and adjustable borders and frame dimensions.
* Automatic B/s, KB/s, MB/s, and GB/s; fixed byte units; optional legacy bit and binary byte units.
* Always on top, click through, position lock, screen recovery, and position persistence.
* Dark and light dashboard themes; refresh intervals from 250 to 3000 ms; graph windows from 30 to 300 seconds.
* Windows startup, optional tray launch, pause/resume, and close-to-tray controls.
* Configurable monthly data allowance and billing reset day; local notification at 80% usage once per billing cycle per app session.
* Settings import/export, session reset, and appearance reset.
* No account, ads, telemetry, external assets, or background network probes.

</details>

## Compact meter settings

The default displays only the download and upload readings. There is no large background panel or graph area.

* **Customize > Meter & units:** select **Auto bytes: B/s → KB/s → MB/s → GB/s**. This is the default. For example, 500 bytes/s displays `500 B/s`, 25,000 displays `25.00 KB/s`, and 3,750,000 displays `3.75 MB/s`.
* **Customize > Frame & colors:** turn **Show background** off and set **Border thickness** to **None (0 px)** for text only. Background visibility and the border are independent.
* Border thickness is adjustable from 0 to 8 pixels, with a separate border color. Padding is adjustable from 0 to 24 pixels.
* Width and height accept a custom value. Use **0** to fit content, then click **Apply frame size**. The frame always stays large enough for the text. Dimensions are logical pixels and scale with Windows display scaling.
* The mini graph is optional and off by default. Turning it off removes its reserved height.
* The **Use compact, text-only meter** button or tray preset restores compact settings immediately.
* Drag a visible number or arrow to move a transparent meter. Empty transparent areas pass mouse input to the window underneath. The tray menu can disable click through, unlock, or restore the meter.

## Quick controls

| Task | Action |
| --- | --- |
| Move the desktop meter | Drag it with the left mouse button |
| Open the dashboard | Double-click the meter or tray icon |
| Show quick controls | Right-click the meter or tray icon |
| Restore a hidden or off-screen meter | Tray menu > Restore meter to screen |
| Disable click through | Tray menu > Click through meter |
| Customize the meter | Customize > Meter & units |
| Change refresh interval or budget | Customize > Startup & app |
| Export history | Data usage > Export CSV |
| Browse older history/adapters | Older/Newer or Previous/Next; mouse wheel also works |
| Quit completely | Tray menu > Quit NetPulse |

Buttons and selectors support keyboard navigation with Tab, Shift+Tab, Space/Enter, and arrow keys.

## Startup behavior

The installer offers **Start with Windows (meter and tray only)**, selected by default. Clear this component if you do not want automatic startup. The same setting is available inside the app and tray menu.

At sign-in, only the saved meter and tray icon open. The dashboard stays hidden. NetPulse retries tray registration while Explorer is starting, and a duplicate background launch does not bring the dashboard to the foreground. If the tray remains unavailable after approximately 30 seconds, the dashboard opens so you can still control the app.

Desktop and Start menu shortcuts open the dashboard explicitly. The first manual launch after installation or a 1.0 upgrade also opens the dashboard. Subsequent direct launches of the portable executable show only the meter by default; change **Manual launch: meter only** under **Startup & app** if desired. Double-click the tray icon to open the dashboard at any time.

## What the numbers mean

NetPulse measures traffic passing through the selected Windows network adapter. This includes internet and local network traffic. It is **a live traffic meter, not an active ISP speed-test service**. A quiet connection correctly displays little or no traffic.

Windows adapter link speed is the negotiated network link rate, not a measured internet download speed. A 1 Gbps Ethernet link does not prove a 1 Gbps internet connection.

Automatic byte speed uses decimal units: 1 KB/s = 1,000 bytes/s and 1 MB/s = 1,000,000 bytes/s. Uppercase B means bytes; lowercase b means bits. A 30 Mbps connection corresponds to 3.75 MB/s before overhead. Optional bit-rate units remain available. Usage uses binary units: 1 GiB = 1,073,741,824 bytes. The CSV stores whole bytes. The data budget is specified in GiB.

History is recorded only while this app is running and not paused. Transfers while closed, during sleep, during counter failures, or across gaps longer than 10 seconds are not reconstructed. A reconnect or counter reset establishes a new baseline instead of recording old adapter lifetime totals. The first poll intentionally reports zero.

Automatic mode follows Windows route lookup. VPNs may change which adapter is selected. All-physical mode sums physical adapters, so bridged/shared connections can count the same traffic more than once. A specific adapter is usually best when precise accounting is important. Usage is an estimate, not an ISP billing record.

Local midnight assigns the latest sampling interval to the new day. The billing reset day is limited to 1–28 so every month has that day. Budget alerts do not block or throttle traffic. Windows notification settings may suppress an alert.

## Data and privacy

Stored in `%LOCALAPPDATA%\NetPulse\`:

* `settings.ini`: UTF-16 settings, colors, and meter position.
* `usage.csv`: daily download and upload bytes.

Writes use a temporary file and atomic replacement. History is flushed approximately every 15 seconds, on normal exit, and on suspend/logoff notifications. A sudden power loss may lose the most recent unflushed interval. Storage failures appear in the dashboard footer.

Monitoring calls local Windows network APIs. Route lookup uses destination addresses only to consult the local routing table; the app does not send traffic to them. No browsing history, packet content, passwords, or per-process traffic is collected.

The installer offers startup as a selected component; portable mode enables it only when you choose the setting. When enabled it creates only a current-user `Run` registry entry pointing to the executable with `--background`. Keep the executable in a permanent location. Only one instance runs per Windows session. Uninstall removes the installed files, shortcuts, and startup entry; it preserves your settings/history. Delete `%LOCALAPPDATA%\NetPulse` yourself if you want to remove that data.

## Build from source

### Windows with Visual Studio

Install Visual Studio's **Desktop development with C++** workload, a Windows SDK, and CMake 3.20+. Run `build-windows.cmd`. The application appears at `build\NetPulse.exe`.

For an installer, install NSIS 3, add `makensis` to PATH, and run `makensis installer.nsi` after building. Output: `build\NetPulse-Setup.exe`.

### Linux cross compilation

Install MinGW-w64 and optionally NSIS, then run:

```sh
./build-mingw.sh
```

The release uses a statically linked C++ runtime and only Windows system DLLs.

### Core tests

```sh
g++ -std=c++17 -O2 -Wall -Wextra tests/core_tests.cpp -o core_tests
./core_tests
```

Alternatively, configure CMake and run CTest. Tests cover sampled byte deltas, elapsed time, counter resets, reconnects, missing/new adapters, pause-style baselines, long sampling gaps, units, billing dates, malformed CSV, round trips, byte-unit transitions, compact frame dimensions, border/padding geometry, and startup display decisions.

## Verification and scope

The repository's [validation record](VALIDATION.md), dated **2026-09-20**, records successful MinGW-w64 compilation, NSIS packaging, Linux core tests and packaging checks. It also explicitly states that **version 1.1 had not been exercised on a real Windows PC in that validation environment**. The Visual Studio recipe was provided but not executed there.

This showcase refresh reviews the source, existing records and published release metadata. It adds no new app runtime, installation, tray, display-scaling or performance test claims. The Windows acceptance checklist remains in [VALIDATION.md](VALIDATION.md).


## Source map

| File | Purpose |
| --- | --- |
| [src/main.cpp](src/main.cpp) | Windows UI, meter, adapters, persistence, tray, and settings |
| [src/core.h](src/core.h) | Platform-independent sampling, formatting, and usage parsing |
| [src/widget_model.h](src/widget_model.h) | Compact layout calculations and startup display decisions |
| [tests/core_tests.cpp](tests/core_tests.cpp) | Core behavior tests |
| [assets/app.rc](assets/app.rc) | Icon, version information, and manifest resources |
| [assets/app.manifest](assets/app.manifest) | Standard user execution, DPI awareness, Windows compatibility |
| [assets/netpulse.ico](assets/netpulse.ico) | Original application icon |
| [installer.nsi](installer.nsi) | Per-user install and uninstall wizard |
| [CMakeLists.txt](CMakeLists.txt) | Visual Studio and portable core-test build |
| [build-windows.cmd](build-windows.cmd) | Windows build and tests |
| [build-mingw.sh](build-mingw.sh) | Linux-to-Windows build |
| [VALIDATION.md](VALIDATION.md) | Actual verification results and limits |

The build is system-DPI aware. Windows may scale the window when moving between monitors with different scaling factors. The floating meter is a desktop overlay, not a Windows taskbar extension. This version does not include active speed tests, process bandwidth attribution, bandwidth limiting, or a background Windows service.

## API references

* [GetIfTable2](https://learn.microsoft.com/en-us/windows/win32/api/netioapi/nf-netioapi-getiftable2)
* [UpdateLayeredWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-updatelayeredwindow)
* [MIB_IF_ROW2](https://learn.microsoft.com/en-us/windows/win32/api/netioapi/ns-netioapi-mib_if_row2)

## License

Application source: MIT, see [LICENSE](LICENSE). You can edit, rebuild, and redistribute it. MinGW-w64 runtime notices are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt); the source is not dependent on a proprietary UI library.
