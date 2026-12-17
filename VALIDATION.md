# NetPulse 2.0.0 validation

Windows x64, Zig 0.15.2, C++17; December 2026.

- Core regression tests passed for rate calculations, units, counter resets, adapter changes, calendar and CSV validation, compact and exact layout, startup decisions and synthetic USB/HCI target filtering, fragmentation and disconnection.
- Native Windows dashboard and floating meter opened and responded. Live network activity and usage rendered.
- Confirmed a 320 × 36 physical-pixel floating window with 16 px selected text at 125% Windows display scaling.
- A second manual launch reopened a hidden dashboard. Explicit quit successfully shut the process down.
- An initial ten-second meter-only run with Bluetooth off, at a one-second refresh interval, measured 0.31% of one logical CPU core and about 23 MiB of working set.
- Bluetooth displayed an unavailable reading and actionable driver/restart status when capture could not start.

USBPcap is installed on the test PC but its kernel driver is stopped pending restart. Actual live headset capture, capture permissions and overhead, repeated reconnection, mixed-DPI monitors and Windows sign-in remain to be tested. The executable and installer are unsigned. Visual Studio and MinGW build recipes were not exercised for this version.
