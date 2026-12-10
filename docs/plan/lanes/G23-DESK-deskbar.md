# Grok 23: the whole Deskbar (lane DESK)

Lane: `DESK`. Directories: `src/kanso/apps/Deskbar/` except `StatusView*`
(G22 owns the tray), the app_server window-list and window-action handlers
(`ServerApp.cpp`/`Desktop.cpp`, those cases only), the interface kit's
`InterfaceDefs.cpp` window-list calls, the registrar's recent lists
(`servers/registrar/Recent*`), `src/kanso/preferences/tracker/` and Tracker's
settings window in `kits/tracker` (`TrackerSettingsWindow*` only), the session
start in `src/kanso/init/` (Tracker only), their tests and
`docs/plan/API_DIFFERENCES.md`. Task ID: APP-034.
Work in `~/kanso-wt/DESK` on branch `lane/DESK`, from current main (`d95eaba` or later).
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop), and `G19-MENU-deskbar-menu.md`
and `G20-ROSTER-launch.md` (what already works).
G22 (replicants, `~/kanso-wt/REPL`), G24 and G25 are running. **Don't touch**
`StatusView*`, `Archivable.cpp`, `libkanso/image`, `cmake/KansoApps.cmake`, or app code.

## The problem

Deskbar draws, its leaf menu launches apps, and the team list shows running apps.
Much of the rest hasn't been checked, and some of it is known broken:
- Tracker isn't started with the desktop. Someone has to run it by hand.
- `TrackerPreferences` exits without showing Tracker's settings window
  (`preferences/tracker`: it launches Tracker and sends it a message).
  `DeskbarPreferences` works.

## What to do

Go through each item on the guest. Fix what fails, or report it with file, line
and owning lane. Show each one with a screendump.

1. **Session.** Tracker starts with the desktop, like Deskbar (`3f059bd`), and is
   restarted if it dies. Find where Deskbar is started in `src/kanso/init/` and do
   the same. While you're there, find the source of the boot warning
   `[INIT] WARNING: mount failed for /dev`: fix it if it is init's, or report it.
2. **Team list.** Each app appears once with its icon and name, and goes away when
   it quits. Clicking a team opens its window menu. With "Show application expander"
   on, expanding a team lists its windows. Hide, show, minimize, restore, close and
   "Quit application" work from the team menu. These use `get_window_list`,
   `get_window_info` and `do_window_action` (`InterfaceDefs.cpp`, about line 1786,
   app_server `AS_GET_WINDOW_LIST` in `ServerApp.cpp`). Check each one against
   upstream app_server.
3. **Window menu and workspaces.** The window menu lists all windows. Switching
   workspaces (Workspaces app and Ctrl+Alt+F1..) moves the team list with it.
4. **Switcher.** Ctrl+Tab (Deskbar's `Switcher.cpp`) cycles apps and windows. Find
   how the key reaches Deskbar on Kanso (input_server or app_server) and make it
   work the same way.
5. **Layout.** Every position from the preferences' corner selector: horizontal
   top and bottom, vertical left and right, mini mode, and the expanded and
   collapsed tray. Also Always on top, Auto-raise, Auto-hide, icon size, Sort by
   name, Tracker always first, and Hide application names. Settings persist across
   a Deskbar restart and a reboot.
6. **Deskbar menu.** Recent documents, folders and applications fill in as you use
   apps (registrar recent lists, kept across a reboot). Find... opens Tracker's find
   window and a query by name returns results. Shutdown, Restart and log out work
   through the registrar and AOS Init (CLAUDE.md: the registrar quits apps, AOS Init
   powers off). Show replicants toggles. "About this system" opens AboutSystem.
7. **Clock.** Clicking it opens the calendar. The 12/24 hour, seconds and day-of-week
   settings work. The time zone comes from the system (`/etc/localtime` or `TZ`), and
   the Time panel's read-only display agrees with it.
8. **TrackerPreferences.** It opens Tracker's settings window, starting Tracker if
   needed, and the settings take effect.
9. **BDeskbar API across processes.** `Frame`, `Location`, `SetLocation`,
   `IsExpanded`, `Expand`, `CountItems`, `HasItem` and `RemoveItem` from another
   process. G22 owns `AddItem` and the tray. Test the rest.

## Tests

- GTest (host) for the app_server window-list calls and `do_window_action`, the
  registrar recent lists (add, order, limit, persist), and the BDeskbar calls from
  step 9 against a running Deskbar if the existing harness can start one.
  Otherwise test the message protocol.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). A screendump for each numbered item above, and the shutdown
  and restart serial log.

## Done when
- Tracker comes up with the desktop; every item above works or is reported with its
  blocker and owner.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus a checklist table (item, status, fix commit
  or blocker), the screendumps, and the `/dev` warning's cause.
