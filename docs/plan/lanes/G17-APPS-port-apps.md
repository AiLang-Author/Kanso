# Grok 17: port Haiku's apps and preferences (lane APPS)

Lane: `APPS`. Directories: new `src/renku/apps/<App>/` and
`src/renku/preferences/<Pref>/`, their `CMakeLists.txt`, the top-level
`add_subdirectory` list. Task IDs: APP-001 and up, one per app.
Read `COMMON.md`, CLAUDE.md (no shoehorning, dev loop), and look at how
`src/renku/apps/Terminal/` was ported. Coordinate with G16 (resources): once
`renku_add_resources` exists, every app uses it for its upstream `.rdef`.

The desktop works in QEMU: app_server, registrar, input_server, Deskbar,
Tracker and Terminal all run and draw. Three of Haiku's 61 apps and none of
its 24 preference panels are ported. This lane ports the rest that make sense
on Linux.

## The loop (per app)

1. Copy the upstream sources from `src/haiku-upstream/src/apps/<app>` (or
   `preferences/<pref>`) into `src/renku/...`, add a CMakeLists with
   `renku_program(<Name>)` so the binary lands in `renku-bin/` (and is installed to
   `/usr/bin/<Name>` by `scripts/renku-stage.sh`), and link the shared kits.
   Use the upstream program name (`StyledEdit`, `ShowImage`, ...).
2. Port compile errors the CLAUDE.md way: Linux APIs, no `__HAIKU__`, no fake
   success. Anything only Haiku's kernel can answer goes in the report, not a stub.
3. Push to a guest and smoke-test it. Use your own guest so you don't fight over
   port 2223 (copy `~/renku-br/images/rootfs.ext2` and boot it like
   `run-qemu.sh --headless`, with your own SSH port and monitor socket):
   ```sh
   scripts/renku-dev.sh --port <P> --no-tests
   scripts/renku-app-smoke.sh --port <P> --monitor <sock> <Name>
   ```
   **OK** (running, has a window) is the bar. For CRASH, get a backtrace (gdbserver
   is in the guest; `--attach` plus host gdb with `set sysroot build-guest/stage`)
   and fix it, or report it with the owning lane if the bug is in a kit or server.
4. Look at the screenshot `scripts/renku-app-smoke.sh` saved. Blank icons are
   expected until G16 lands; a blank or garbled window is a bug.
5. One commit per app (or per small group), with `link_probe.sh` at 0 and
   `shim_audit.sh` at 0 unregistered.

## Order

**Tier 1: plain Interface Kit apps, do these first:**
StyledEdit, DeskCalc, CharacterMap, Clock, Pulse, ProcessController,
ActivityMonitor, AboutSystem, ShowImage, Magnify, Screenshot, DiskUsage,
DiskProbe, Expander, People, TextSearch, Workspaces, LaunchBox, Sudoku, Pairs,
Mandelbrot, Gradients, FontDemo, Icon-O-Matic, ResEdit, SerialConnect,
PowerStatus, NetworkStatus, Switcher, AutoRaise, OverlayImage.

**Preferences:**
Appearance, Backgrounds, Deskbar, FileTypes, Input, Keymap, Locale, Screen,
Shortcuts, Time, Tracker, DataTranslations, Notifications, Network.
- Time: CLAUDE.md says timezone/RTC changes go through a privileged helper, not
  librenku. If the helper doesn't exist, the panel shows the settings read-only
  and you list the gap.
- Screen: fbdev can't change modes (GFX-012 is KMS). The panel shows the current
  mode; changing it returns an error to the user, never fake success.

**Later, report but don't port:** apps that need the media kit (MediaPlayer,
SoundRecorder, Cortex, CodyCam, TV, MidiPlayer, PatchBay, MediaConverter, Media
pref), OpenGL (GLTeapot, Haiku3D), WebKit (WebPositive), printing (Printers),
Bluetooth, Mail (needs mail_daemon), Debugger/DebugAnalyzer (Haiku kernel
debug API).

**Not applicable on Renku, don't port:** BootManager, DriveSetup, Installer,
HaikuDepot, PackageInstaller, SoftwareUpdater, Repositories, Login,
FirstBootPrompt, VirtualMemory, Joysticks, ScreenSaver (until app_server has a
blanking hook). Say so in the report.

## Done when
- Every Tier 1 app and every listed preference is either OK in
  `renku-app-smoke.sh` or listed with its blocker and owning lane.
- The smoke run's full output (the table) and a contact sheet of screenshots
  (or the list of PNGs) are in the report.
- ctest passes, probe 0, shim audit 0 unregistered.
- The 7-item report from COMMON.md, plus a table: app, status, lines changed,
  blocker.
