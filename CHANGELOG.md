# NetPulse 2.1.1

- Read BlueCaster traffic directly, compare throughput and LDAC bitrate, and clear stale readings on disconnect.
- Reconnect in the background while keeping the USBPcap option for Windows Bluetooth.

# NetPulse 2.1.0

- The Text tab applies valid pixel sizes immediately and keeps the editor active while you type. Use 8–72 px, six quick sizes, a slider, plus and minus buttons, or the up and down arrow keys.
- Right-click the floating meter or tray icon to resize the text or open the editor.
- Choose an installed font, custom color, text opacity, bold, italic, underline, shadow and spacing. Horizontal and stacked layouts remember separate gaps.
- Preview the current readings and recover from a clipped frame with **Fit bar to text**. Presets retain font preferences. A temporary size increase near the screen edge no longer displaces the bar when you shrink it again.
- Back up version 4 settings locally before upgrading. Existing background opacity and the startup preference are preserved.

# NetPulse 2.0.1

- Restored the compact classic rectangular preset with Segoe UI, regular weight, no border and 35% background opacity.
- Background opacity can vary from zero to 100 percent while text stays legible.
- Fixed unnecessary CPU usage by the USBPcap helper and restricted radio discovery to enabled physical devices.
- Validated live Bluetooth transfer measurements on a Windows PC after reboot.

# NetPulse 2.0.0

* Redesigned dashboard with digital floating-bar and compact transparent presets.
* Added exact physical dimensions, numeric text sizing, and current size display.
* Fixed hidden-dashboard activation on repeat manual launch.
* Added optional outgoing Bluetooth traffic measurement for Sony WH-1000XM6.
* Added settings backup, regression tests and native Windows checks.
* Reduced unnecessary meter repaint and hidden adapter-detail polling.
* Preserved startup approval on upgrades and made startup opt-in on fresh installations.

# NetPulse 1.1.0

* Replaced color-key transparency with a premultiplied-alpha layered window.
* Removed the fixed minimum meter width and unused graph space. Dimensions now derive from font measurements, layout, padding, and optional graph.
* Added independent border thickness (0–8), border color, padding (0–24), and requested width/height controls. Zero dimensions fit content.
* Added automatic byte-rate units and fixed B/s, KB/s, MB/s, and GB/s. Legacy bit-rate and IEC choices remain available.
* Added a compact text-only preset, used for new installations and one-time migration from 1.0.
* Added an explicit startup component to the installer, selected by default.
* Added quiet sign-in startup, delayed tray registration recovery, and duplicate-background-launch handling. Desktop and Start menu shortcuts explicitly open the dashboard.
* Preserved usage history and backed up old settings during migration.
* Added regression checks for unit transitions, frame dimensions, border/padding, and startup decisions.
