# NetPulse Windows validation

## 2.1.1

The Windows x64 executable was built with Zig 0.15.2. Core and BlueCaster tests passed with assertions enabled, including idle and stale readings, codec changes and moving averages.

The reader attached twice to BlueCaster 3.1.9 with a WH-1000XM6. The installed widget reported successful updates at 242 × 14 pixels. Over 21 seconds, 85 observations of its displayed value averaged 1,009.3 kbps. A separate subscription to the same source averaged 1,009.5 kbps. LDAC ran at 990 kbps with no new reported drops in that interval. This checks display accuracy against sender telemetry. The headphones' received data was not measured.

The release installer uses NSIS 3.13. Its extracted executable matched the live-tested binary byte for byte. A silent in-place upgrade completed successfully and preserved settings, usage history and the startup preference. After background launch, the meter showed 1,004 kbps of outgoing media traffic and a 990 kbps LDAC encoder bitrate. Reboot and physical headset reconnection were outside the test.

## 2.1.0

The release build used Zig 0.15.2 for Windows x64. The C++ tests passed with assertions enabled, including opacity conversion, automatic sizing, row and column gaps, graph placement and clipping.

For the interactive regression checks, an isolated Windows build used a separate settings directory and window names with the capture worker disabled. The existing meter stayed running during testing. The app and preview used the same renderer.

- At 125% display scaling, changing Segoe UI from 12 to 19 px resized the three-field bar from 284 × 18 to 419 × 28 physical pixels. Entering a partial first digit left the existing size intact.
- Tested the size buttons, quick sizes, keyboard, slider drags, color swatches, opacity, font changes, all four style toggles, both layouts and both meter presets. The saved size, style, color, opacity and spacing survived an app restart.
- Expanding to 72 px near the right edge and shrinking back to 12 px restored the previous position. **Fit bar to text** recovered a clipped 5 × 5 exact frame.
- The text and background opacity settings changed independently. The new controls were inspected in both light and dark themes.

The native checks covered one Windows system. Other DPI combinations, third-party fonts, a full Windows reboot and new Bluetooth playback were outside these checks. The binaries are unsigned.

## 2.0.1

The x64 Windows build used Zig 0.15.2 and NSIS 3.13. The installed executable matched the release binary by SHA-256. The upgrade preserved the Windows startup preference and existing usage history.

### Floating meter

- The classic preset produced a 290 × 24 pixel rectangle with three readings enabled. The default background opacity was 35%.
- The Windows test exercised 0%, 35% and 90% background opacity. The text retained its own opacity.
- Core tests covered alpha conversion, layout, startup behavior, network sampling and Bluetooth packet filtering.

### Bluetooth playback

After the USBPcap driver loaded on restart, NetPulse identified a Realtek USB Bluetooth radio and a Sony WH-1000XM6. Reconnecting the headset established the capture. The meter showed 264–265 kbps during AAC playback. After switching the headset driver to LDAC and reconnecting, NetPulse displayed readings including 631 and 975 kbps.

The audio driver independently reported LDAC stereo at 96 kHz and 24 bits, with adaptive bitrate readings of 492 and 660 kbps. It also flagged radio transmission delays. These samples were taken at different times. The meter includes protocol overhead and other outbound traffic to the headset. Its reading alone cannot identify the codec.

### CPU use

A five-second sample before the fix showed one USBPcap helper using 40% of one logical core. In a ten-second sample after the fix with the dashboard hidden and capture active, NetPulse used 0.16% and its two helpers together used 0.31% of one logical core. The combined reading was 0.47%. These short observations used different sampling windows and workloads.

The capture helpers exited when NetPulse closed.

### Coverage limits

Long playback sessions, mixed-DPI displays, sign-in launch and codec persistence across a subsequent reboot still need testing. The published binaries are unsigned. The Visual Studio and MinGW build recipes were not exercised for this release.

## 2.0.0

- Core regression tests passed for rate calculations, units, counter resets, adapter changes, calendar and CSV validation, compact and exact layout, startup decisions and synthetic USB/HCI target filtering, fragmentation and disconnection.
- Native Windows dashboard and floating meter opened and responded. Live network activity and usage rendered.
- Confirmed a 320 × 36 physical-pixel floating window with 16 px selected text at 125% Windows display scaling.
- A second manual launch reopened a hidden dashboard. Explicit quit successfully shut the process down.
- An initial ten-second meter-only run with Bluetooth off, at a one-second refresh interval, measured 0.31% of one logical CPU core and about 23 MiB of working set.
- Bluetooth displayed an unavailable reading and actionable driver/restart status when capture could not start.
