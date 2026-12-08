# Grok 24: the remaining apps without a new subsystem (lane APPS2)

Lane: `APPS2`. Directories: new `src/renku/apps/<app>/` and
`src/renku/preferences/<pref>/`, the `screenshot` program in
`src/renku/apps/screenshot/`, their `CMakeLists.txt`, the top-level
`add_subdirectory` list, `src/renku/data/deskbar/categories`, their tests and
`docs/plan/API_DIFFERENCES.md`. Task IDs: APP-035 and up, one per app.
Work in `~/renku-wt/APPS2` on branch `lane/APPS2`, from current main (`d95eaba` or later).
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop) and `G17-APPS-port-apps.md`
(same loop, same bar). G22 changes how `renku_port_program` links apps. Use it and
don't edit `cmake/RenkuApps.cmake`. G23 and G25 are running.

## Status today

`scripts/renku-app-smoke.sh` on the current image: 45 of 49 apps OK. The four that
exit:
- **Screenshot**: by design, because it is only half of the app. Haiku's
  `/bin/screenshot` (`src/apps/screenshot/Screenshot.cpp`, excluded in our
  CMakeLists) captures the screen and sends `SS_UTILITY_DATA` to the GUI. Without it
  the GUI quits.
- **DeskbarPreferences**: by design; it asks Deskbar to show its window, which works.
- **TrackerPreferences**: G23 owns it.
- **AutoRaise**: G22 owns it (Deskbar replicant).

## What to port

1. **`screenshot`**: build `Screenshot.cpp` as `/usr/bin/screenshot`. The GUI
   `Screenshot` works when started from Deskbar (check how Haiku's Deskbar entry
   starts it), and the PrintScreen key takes a screenshot the way Haiku does. Find
   where Haiku handles that key (input_server add-on, app_server or Shortcuts) and
   say which. Saved PNGs open in ShowImage.
2. **PoorMan** (web server): serves a directory. Check it with `wget` from the guest
   and from the host through a QEMU port forward on your own guest.
3. **Devices**: Haiku reads its device tree from the device manager. Port the data
   source to Linux sysfs (`/sys/bus/pci/devices`, `/sys/bus/usb/devices`, ACPI and
   platform devices) with names from `pci.ids`/`usb.ids` if buildroot ships them
   (`BR2_PACKAGE_HWDATA`; if you add it, list it, since the image must be rebuilt).
   No fake device manager.
4. **MusicCollection**: it uses BQuery and node monitoring over audio files.
   Queries are implemented (`librenku/fs/index_query.cpp`). It must list files with
   audio MIME types; there are no audio codecs yet.
5. **VirtualMemory** (preference): on Linux this is swap. Show the swap devices and
   files from `/proc/swaps`. Changing them needs root and `swapon`/`mkswap`. Do it
   through the same kind of privileged helper CLAUDE.md names for Time, or keep the
   panel read-only and list the gap. Never fake success.
6. **ScreenSaver** (preference) and **screen_blanker**: only if app_server has an idle
   or blanking hook. Check: if it doesn't, list what's missing (idle time from
   input_server, blank via `FBIOBLANK`) with owner GFX and don't port.

For each app: copy from `src/haiku-upstream/src/apps/<app>` (or `preferences/`),
`renku_port_program(<Name>)` with its `.rdef`, port the compile errors the CLAUDE.md
way, add it to `src/renku/data/deskbar/categories` (Haiku's lists decide the
category), smoke-test it.

**Not in this lane:** media apps (MediaPlayer, SoundRecorder, CodyCam, TV, Cortex,
MidiPlayer, PatchBay, MediaConverter, Media and Sounds prefs), OpenGL (GLTeapot,
Haiku3D), Mail and its preference, WebPositive, Debugger/DebugAnalyzer, Printers,
Bluetooth, RemoteDesktop. Those get their own lanes. Already decided not to port:
BootManager, DriveSetup, Installer, HaikuDepot, PackageInstaller, SoftwareUpdater,
Repositories, Login, FirstBootPrompt, Joysticks.

## Tests

- GTest (host) for each new Linux data source: Devices' sysfs parser on a fixture
  tree (commit a tiny fake `/sys` under `tests/`), VirtualMemory's `/proc/swaps`
  parser, PoorMan's request handling if it has a testable core.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop): `scripts/renku-app-smoke.sh` for every new app, a screendump
  of each, `screenshot` from the PrintScreen key, and PoorMan answering `wget`.

## Done when
- Every app above is OK in the smoke test or listed with its blocker and owner.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus a table (app, status, lines changed,
  blocker), the full smoke table for all apps, any buildroot package added, and
  where Haiku handles PrintScreen.
