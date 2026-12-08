# Grok 22: replicants from apps (lane REPL)

Lane: `REPL`. Directories: `cmake/RenkuApps.cmake` (and `cmake/RenkuShared.cmake`
where apps are linked), `src/renku/libs/librenku/image/`,
`src/renku/kits/support/Archivable.cpp`, `src/renku/kits/interface/Shelf.cpp`,
Deskbar's tray (`src/renku/apps/Deskbar/StatusView*.cpp` only), Tracker's desktop
shelf (`src/renku/kits/tracker/DeskWindow.cpp`, shelf code only), the applets'
Deskbar-install code (ProcessController, NetworkStatus, PowerStatus, Workspaces,
Pulse, AutoRaise), `scripts/renku-stage.sh` (the app layout only), their tests, and
`docs/plan/API_DIFFERENCES.md`. Task ID: APP-033.
Work in `~/renku-wt/REPL` on branch `lane/REPL`, from current main (`d95eaba` or later).
Read `COMMON.md` and CLAUDE.md ("No shoehorning", dev loop).
G23 (Deskbar, `~/renku-wt/DESK`), G24 (apps, `~/renku-wt/APPS2`) and G25 (command-line
tools, `~/renku-wt/BIN`) are running. **Don't touch** Deskbar files other than
`StatusView*` (G23 owns them), or any app's code other than its Deskbar install path.
G24 adds apps with `renku_port_program`. Your build change must cover them without
edits on their side.

## The problem

No replicant from an app loads anywhere. The Deskbar tray shows only the clock.
`PowerStatus --deskbar`, ProcessController's "Show in Deskbar", Pulse's mini mode,
Workspaces, NetworkStatus and AutoRaise all fail silently. So does dropping a
Clock or ActivityMonitor replicant on the desktop.

How it works on Haiku (check each step in the source):
- The applet archives a view (`BView::Archive`) whose `"add_on"` field is the
  app signature, then calls `BDeskbar::AddItem(BView*)` or `AddItem(entry_ref*)`.
- Deskbar's `TReplicantTray` (`StatusView.cpp`, `LoadAddOn` about line 638 and the
  archive path about line 945) and `BShelf` call `instantiate_object`
  (`Archivable.cpp`, about line 660). That finds the app with
  `BRoster::FindApp(signature)` and calls `load_add_on(<app path>)`, then looks up
  `instantiate_<Class>` in that image.
- On Haiku an app is a shared object, so loading it as an add-on works.

On Renku every app is a PIE executable (`ET_DYN`, `DF_1_PIE`). glibc refuses to
`dlopen` it: `cannot dynamically load position-independent executable` (checked
on `/usr/bin/PowerStatus`). `load_add_on` returns an error, and nobody reports it.
`librenku/image/images.cpp` has a static add-on registry
(`renku_register_static_add_on`) that nothing uses.

## What to build

1. **Every ported app gets a loadable image.** `renku_port_program` builds the
   app's code as a shared module plus a small executable that calls its `main`.
   Install the module at `/usr/lib/renku/apps/<Name>.so` and the executable at
   `/usr/bin/<Name>`, with a RUNPATH that finds the module. Resources (the
   `.haiku.rsrc` section: signature, icons, app flags) must stay where
   `BAppFileInfo`, Tracker, Deskbar and `renku-deskbar-links.sh` read them: the
   file at `/usr/bin/<Name>`. The static archive for the link probe stays.
   Every app built with `renku_port_program` gets this, including G24's new ones.
2. **Loading an app as an add-on loads its module.** Implement this in one place
   in `librenku/image`. Don't add per-caller code in Deskbar, BShelf and
   `instantiate_object`. A good shape: when `load_add_on` gets a PIE executable,
   it reads the executable's `DT_NEEDED` and `RUNPATH` (images.cpp already parses
   ELF) and loads the entry that lives in `/usr/lib/renku/apps/`. No naming guesses.
   A PIE without such a module returns a real error (`B_NOT_AN_EXECUTABLE` or
   `B_BAD_IMAGE_ID`; pick one, explain it), and that error is reported, not
   swallowed. The image's `name` should be the path the caller passed, so
   `get_image_info` matches what the app sees. Write the rule in
   `API_DIFFERENCES.md`.
3. **Symbol binding.** Deskbar and Tracker define classes with the same names as
   some apps (Deskbar has `Switcher.cpp`, and Switcher is an app). A module
   loaded into Deskbar must bind its own symbols to itself, not to Deskbar's.
   Link the module with `-Bsymbolic` (or `-Bsymbolic-functions`) and add a test
   that would catch the clash. Check that `instantiate_*` and
   `<Class>::Instantiate` are exported (visibility).
4. **The applets install.** For each of ProcessController, NetworkStatus,
   PowerStatus, Workspaces, Pulse (mini) and AutoRaise, its install path puts a
   working replicant in the tray. Its menu (right click) works, and removing it
   ("Remove replicant" / quit) takes it out. PowerStatus on a machine with no
   battery shows what upstream shows on such a machine; QEMU has none. NetworkStatus
   shows the guest's interface state.
5. **Persistence.** Tray items survive a Deskbar restart (`kill` it; renku-svc
   restarts it) and a reboot. Check where Deskbar saves them (`StatusView.cpp`,
   settings and the `be:deskbar_item_status` attribute) and that the saved file is
   reloaded.
6. **Desktop replicants.** Tracker's desktop shelf (`DeskWindow.cpp`, `tracker_shelf`):
   with "Show replicants" on, a Clock, Workspaces and ActivityMonitor replicant
   dragged onto the desktop by its handle stays, works, and comes back after a
   Tracker restart.
7. **Add-on directory items.** `AddItem(entry_ref*)` loads a real shared add-on that
   exports `instantiate_deskbar_item`. Write a tiny test add-on to show the path
   works; ship nothing new.

## Tests

- GTest (host):
  - `load_add_on` on a built app executable returns an image, and
    `instantiate_object` on an archive with that app's signature returns a view.
    Use a small test app built with `renku_port_program`, not a real applet.
  - A PIE without a module returns the error from step 2.
  - The symbol-clash test from step 3.
  - `BShelf` save, then load in a fresh shelf, keeps the replicant.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). Show each with a screendump:
  1. the tray with ProcessController, NetworkStatus, PowerStatus, Workspaces, Pulse
     and AutoRaise installed;
  2. ProcessController's menu open from the tray;
  3. the same tray after a Deskbar restart, and again after a guest reboot;
  4. Clock, Workspaces and ActivityMonitor replicants on the desktop, before and after
     a Tracker restart.

## Done when
- The six applets live in the tray, survive restart and reboot; desktop replicants
  work; `load_add_on` on an app loads its module through one documented rule.
- Every app still runs from `/usr/bin` (`scripts/renku-app-smoke.sh`, all apps: same
  or better than the current 45 OK of 49).
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the screendumps, the smoke table, the image
  size change (`du` of `/usr/bin` + `/usr/lib/renku/apps` before and after), and any
  applet that still doesn't work with its reason.
