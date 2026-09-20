# Validation for NetPulse 1.1.0

Build date: 2026-09-20. Target: Windows 10/11, x64.

## Completed

* Reviewed the user's screenshot and sampled frames across the supplied 145-second recording of version 1.0. The oversized box, graph area, and missing automatic byte-unit option informed this update.
* Native Windows application cross-compiled successfully with MinGW-w64 GCC 13, C++17, optimization, static runtime linking, and `-Wall -Wextra -Werror`. The final compiler log contains no warnings or errors.
* NSIS 3.09 successfully builds the installer, including the selectable startup component, shortcuts, installed-app registration, and uninstaller.
* Core tests execute successfully on Linux. Existing counter, reconnection, CSV, and billing tests pass. New regression checks pass for B/s → KB/s → MB/s → GB/s transitions, fixed byte units, bit/byte conversion, compact stacked and horizontal layouts, graph removal, border/padding sizing, custom dimensions without text clipping, and startup visibility decisions.
* PE metadata, architecture, system-DLL dependencies, archive integrity, source inclusion, and binary hashes are checked during packaging.

## Limits

Version 1.1 has not been run on a real Windows PC. This environment continues to block the local sockets needed by Wine, so a GUI smoke test cannot run here. The user's recording demonstrates version 1.0 only. Compilation and model tests do not verify the new GDI+ rendering, installation, registry startup, tray, monitor scaling, or live Windows counter behavior at runtime. The Visual Studio build recipe is provided but was not executed here. Executables are unsigned.

## Focused Windows acceptance checks

1. Quit version 1.0, install 1.1, and confirm the default meter shows only two byte-rate readings with no rectangle or graph. Confirm usage history remains.
2. Test the text-only meter over white, dark, and moving backgrounds. Confirm no rectangular ghost border. Drag the visible text or arrow to reposition it.
3. Enable a background and each border thickness. Set the border back to zero. Confirm the settings are independent and persist after restart.
4. Adjust font, layout, padding, width, and height. Use zero dimensions to fit content. Turn the graph on/off and confirm height changes.
5. Generate traffic and confirm switching between B/s, KB/s, and MB/s. Remember that 30 Mbps equals 3.75 MB/s before overhead.
6. Enable startup, sign out/in, and confirm the meter opens without the dashboard. Verify Desktop/Start menu shortcuts open the dashboard and duplicate background launches do not.
7. Test tray recovery, pause/resume, adapter reconnects, and 100%, 125%, and 150% scaling.
