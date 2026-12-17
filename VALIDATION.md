# NetPulse 2.0.1 validation

- Core tests include background alpha conversion and prior layout/traffic regressions.
- Native Windows post-restart test confirmed USBPcap is running, identified the Realtek radio and paired WH-1000XM6, and measured nonzero outgoing headset traffic at 264–265 kbps with AAC and 631 kbps after changing the system headset driver to LDAC.
- The driver configuration independently reported LDAC, stereo, 96 kHz, 24 bit and adaptive bitrate 492 kbps. Codec and ACL rate are separate measurements.
- The helper was observed consuming 40% of one logical core before the stdin fix. The new helper and elevated worker remained active and nearly idle after the fix.
- The classic rectangular preset produced a 290 × 24 physical-pixel bar with Bluetooth enabled. Native settings showed background opacity at 35%.
- The capture processes stopped on app exit. Installed 2.0.1 matched the built EXE by SHA-256, and startup approval and all eight usage history rows were preserved. The 0%, 35% and 90% opacity settings were exercised in the actual layered window. Following headset reconnection, the installed bar displayed live readings, including 975 kbps. The independent driver reported LDAC with adaptive bitrate (observed at 660 kbps), stereo 96 kHz and 24 bit, and flagged radio transmission delays. A ten-second meter-only test including both capture processes measured a combined 0.47% of one logical core.
# NetPulse 2.0.0 validation

Windows x64, Zig 0.15.2, C++17; December 2026.

- Core regression tests passed for rate calculations, units, counter resets, adapter changes, calendar and CSV validation, compact and exact layout, startup decisions and synthetic USB/HCI target filtering, fragmentation and disconnection.
- Native Windows dashboard and floating meter opened and responded. Live network activity and usage rendered.
- Confirmed a 320 × 36 physical-pixel floating window with 16 px selected text at 125% Windows display scaling.
- A second manual launch reopened a hidden dashboard. Explicit quit successfully shut the process down.
- An initial ten-second meter-only run with Bluetooth off, at a one-second refresh interval, measured 0.31% of one logical CPU core and about 23 MiB of working set.
- Bluetooth displayed an unavailable reading and actionable driver/restart status when capture could not start.

USBPcap is installed on the test PC but its kernel driver is stopped pending restart. Actual live headset capture, capture permissions and overhead, repeated reconnection, mixed-DPI monitors and Windows sign-in remain to be tested. The executable and installer are unsigned. Visual Studio and MinGW build recipes were not exercised for this version.
