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
