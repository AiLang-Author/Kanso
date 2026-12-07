# Grok 19: Deskbar's leaf menu (lane MENU)

Lane: `MENU`. Directories: new `src/renku/data/deskbar/` and
`src/renku/data/directory_attrs/`, `scripts/renku-stage.sh`,
`scripts/renku-mimedb.sh`, `src/renku/apps/Deskbar/`, the tracker kit's
`VirtualDirectory*` files, their tests, and `docs/plan/API_DIFFERENCES.md`. Task ID:
APP-030.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop, the `renku-mimedb` entry),
and commit `1bca61d` (how the MIME database is built at boot).
Runs in parallel with G18 (desktop disks). **Don't touch** `VolumeRoster.cpp`,
`librenku/fs/volume.cpp`, `PoseView.cpp`, `RenkuVolumes.cpp`. G18 owns them.
G17 (apps) is still landing apps. Build the menu from what is installed, not from a
fixed list of what exists today.

## The problem

Clicking Deskbar's leaf opens a menu with no Applications, Preferences or
Desktop applets submenus. About 50 apps and preference panels are in
`/usr/bin`, and none of them can be reached from the menu.

How Haiku builds the menu (check each point in the source):
- `TBarWindow::MenusBeginning()` (`src/renku/apps/Deskbar/BarWindow.cpp`) points
  the leaf menu at a **virtual directory** file named `menu_entries`: first
  `~/<settings>/deskbar/menu_entries`, else `<B_SYSTEM_DATA_DIRECTORY>/deskbar/menu_entries`.
  Neither exists on Renku, so it reaches the `TRESPASS()` branch.
- Upstream `src/haiku-upstream/src/data/deskbar/menu_entries` is a text file
  listing five directories (user settings, user non-packaged, user data, system
  non-packaged, system data `.../deskbar/menu`), all as `/boot/...` paths. Its
  file type `application/x-vnd.haiku-virtual-directory` is set by `SetType` in
  `src/data/deskbar/Jamfile`. The tracker kit's `VirtualDirectoryManager` merges
  the listed directories into one menu.
- `build/jam/packages/Haiku` (search "Deskbar menu symlinks") creates
  `data/deskbar/menu/{Applications,Desktop applets,Preferences,Demos}`, each with
  directory attributes from `src/data/directory_attrs/deskbar-*.rdef` (icon and
  sort order), and fills them with symlinks to `apps/<App>`, `preferences/<Pref>`
  and `demos/<Demo>`. The lists are `DESKBAR_APPLICATIONS`,
  `DESKBAR_DESKTOP_APPLETS`, `SYSTEM_PREFERENCES` and `SYSTEM_DEMOS` in
  `build/jam/images/definitions/{minimum,regular}`.
- `apps/` and `preferences/` are `B_SYSTEM_APPS_DIRECTORY` and
  `B_SYSTEM_PREFERENCES_DIRECTORY`. On Renku these are `/usr/share/renku/apps`
  and `/usr/share/renku/preferences`. Both exist in the image and are **empty**.
  The binaries live in `/usr/bin`.

## What to build

1. **System app directories.** Fill `/usr/share/renku/apps` and
   `/usr/share/renku/preferences` with symlinks to the binaries in `/usr/bin`,
   named the way upstream names them. Two binaries have different names:
   `/usr/bin/DeskbarPreferences` → `preferences/Deskbar`, and
   `TrackerPreferences` → `preferences/Tracker`. Check G17's names for others.
   Tracker's Applications and Preferences folders and LaunchBox read these
   directories too. Generate the links at stage time from the binaries actually
   staged, so an app G17 adds shows up without editing a list. Keep one
   data file in `src/renku/data/deskbar/` that sorts apps into Applications,
   Desktop applets, Preferences and Demos (upstream's lists, plus the Renku apps
   upstream puts elsewhere in its regular image). An installed app not in that
   file goes under Applications, and the stage step prints a note for it.
2. **The menu tree.** Create `/usr/share/renku/deskbar/menu/` with the four
   subdirectories and their symlinks (relative links, like upstream, into
   `../../../apps` etc. Check that the depth is right for Renku's paths).
   Import `src/data/directory_attrs/*.rdef` and compile them with renku-rc like
   `src/renku/data/mime_db`.
3. **`menu_entries`.** Ship a Renku `menu_entries` in
   `/usr/share/renku/deskbar/`. The paths must be Renku's real directories,
   from `find_directory` for each constant upstream's file stands for. The user
   entries can't be a literal `/root/...`: Renku is multi-user. Read how
   `VirtualDirectoryManager` parses the file. If it only takes absolute paths,
   either give it a defined way to say "this user's settings directory" (for
   example a `find_directory` constant name), or generate the per-user file at
   login. Pick one, explain it in `API_DIFFERENCES.md`, and keep one code path.
4. **Attributes at boot.** `menu_entries` needs its `BEOS:TYPE`, and the menu
   directories need their attributes. xattrs don't survive the image build or the
   dev-loop push (see `scripts/renku-mimedb.sh`'s header). Extend the boot step
   that already exists, so Init runs one script rather than two: apply the
   directory-attrs rsrc files with `resattr` and set the type on `menu_entries`.
   If you need `settype` or `addattr`, port the upstream tool to `src/renku/bin/`
   the way `resattr` and `mimeset` were. Keep the stamp check, so an unchanged
   boot costs nothing. If the script now does more than MIME, rename it and
   update Init, renku-stage.sh, renku-dev.sh and CLAUDE.md together.
5. **Launching from the menu.** Clicking an entry must start the app:
   `BRoster::Launch` on an `entry_ref` to a symlink resolves to `/usr/bin/<App>`.
   The other leaf items (About this system, Find, Show replicants, Recent
   documents, folders and applications, Restart and Power off) must not crash.
   CLAUDE.md fixes shutdown: the registrar quits apps, then AOS Init powers off.
   If Restart and Power off aren't wired to that yet, make them do it or list
   the gap with its owner. Don't fake it.

## Tests

- GTest (host): `VirtualDirectoryManager` merges two directories with an
  overlapping name the way upstream does. The `menu_entries` paths resolve for a
  test user.
- The staged tree: links point at existing binaries, and an unknown app lands
  in Applications.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). Show each step with a screendump:
  1. the leaf menu is open, showing Applications, Desktop applets and
     Preferences with icons;
  2. the Applications submenu is open;
  3. DeskCalc started from the menu is running (drive the mouse with the monitor's
     `mouse_move`/`mouse_button`, or send the click through input_server).
- Boot twice: the second boot skips the attribute step (stamp). `renku-dev.sh`
  push of a new app adds it to the menu.

## Done when
- The leaf menu lists the installed apps and preferences in the right submenus
  with icons, and launching from it works.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the screendumps, the final
  category file, and the leaf menu items that are not wired yet, with their
  owners.
