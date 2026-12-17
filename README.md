# NetPulse 2.0.1

A lightweight native Windows 10/11 x64 monitor for live download and upload, optional Bluetooth traffic, and local data history.

## Floating meter

- Open Customize > Meter & units to change the font, text size (8–56 physical pixels), units, layout or preset. Click Apply text size after entering a value.
- Open Customize > Size & colors for opacity, padding, borders and custom dimensions. Enable Exact dimensions to use the specified physical width and height. Zero fits the content automatically. Small exact sizes can clip text.
- Choose the classic rectangular bar with 35% background opacity or the compact transparent preset. Background opacity is adjustable from 0–100% independently of the text. Drag to move; double-click to open the dashboard.
- Always-on-top, click-through, position lock and recovery are available in settings and the tray.

## Bluetooth traffic

Enable Show Bluetooth rate in Customize > Bluetooth. The optional, separately installed USBPcap utility and driver are needed for a compatible USB Bluetooth radio. Restart after installing the driver if necessary. Start capture, approve the Windows prompt if requested, reconnect the Sony WH-1000XM6, then play audio.

The reading measures outgoing HCI ACL payload in kbps for the identified headset. It includes protocol overhead and other ACL traffic to that device. A dash means a reading is unavailable. Codec selection and encoded bitrate are separate from actual transfer rate.

Capture is opt-in, starts on manual launch if enabled, and stops when disabled or when NetPulse exits. A sign-in launch starts the network meter quietly; start Bluetooth capture when desired. Packet files are never written by NetPulse.

## Dashboard and usage

Live network rates and activity graph, peak/session statistics, adapter selection, history, CSV export, budget alerts, adjustable 250–3000 ms refresh, and light/dark themes. The network monitor uses local Windows counters with no ads, account, telemetry or network probes.

Settings and daily usage are stored in the current user's local application data. Closing the dashboard hides it to the tray. A second launch brings it back, and Quit NetPulse exits.

## Installation

Run the 2.0.1 installer after quitting NetPulse. Existing usage data is preserved. Settings from 1.1 are backed up; the bar is restored and ordinary manual launch opens the dashboard. Startup is optional and off for fresh installations. Upgrades preserve existing Windows startup approval unless the user explicitly selects startup in setup. The executable and installer are unsigned.

[Download the latest Windows installer](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/latest/download/NetPulse-Setup.exe) · [Release notes and SHA-256](https://github.com/EhosanurRahmanRomi/internet-speed-meter-pro/releases/tag/v2.0.1).

## Source and build

On Windows install Visual Studio with Desktop development with C++, CMake 3.20+ and optionally NSIS 3. Run **build-windows.cmd**. For Linux cross-compilation install MinGW-w64 and optionally NSIS, then run **build-mingw.sh**.

The current binary was built with Zig 0.15.2, C++17 and NSIS 3.13. Core tests are in tests/core_tests.cpp. See [Validation](VALIDATION.md) for actual verification and remaining checks.

- src/main.cpp - Windows dashboard, meter, networking and settings
- src/core.h - rate calculation and usage history
- src/widget_model.h - physical pixel sizing and launch decisions
- src/bluetooth_core.h - USB/HCI parsing and headset filtering
- src/bluetooth_win.cpp - optional capture worker
- installer.nsi - Windows installer

References: [Windows counters](https://learn.microsoft.com/en-us/windows/win32/api/netioapi/nf-netioapi-getiftable2), [layered window API](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-updatelayeredwindow), [USBPcap source](https://github.com/desowin/usbpcap/tree/8dac53227813839841cdd21d0247f6d2fd9e1380).

[MIT License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.txt)
