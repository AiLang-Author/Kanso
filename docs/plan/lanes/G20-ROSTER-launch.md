# Grok 20: BRoster::Launch starts apps (lane ROSTER)

Lane: `ROSTER`. Directories: `src/kanso/kits/app/Roster.cpp`,
`src/kanso/kits/app/Application.cpp` (registration only),
`src/kanso/servers/registrar/TRoster.*` and `TeamWatch.*`, the Deskbar launch path in
`src/kanso/apps/Deskbar/BarApp.cpp`, their tests, `docs/plan/IPC_TRANSPORT.md` and
`docs/plan/API_DIFFERENCES.md`. Task ID: APP-031.
Work in `~/kanso-wt/ROSTER` on branch `lane/ROSTER`, from current main.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop), `docs/plan/IPC_TRANSPORT.md`
(the port table: "no cross-team transfer"), and commit `a7b4c79` (APP-030, which
went around this bug in Deskbar).
G18 (desktop disks, `~/kanso-wt/VOL`) and G17 (apps, `~/kanso-wt/APPS`) are running.
**Don't touch** `VolumeRoster.cpp`, `libkanso/fs/volume.cpp`, `PoseView.cpp`,
`KansoVolumes.cpp`, NodeMonitor/node-monitor delivery (G18), or any app other than
Deskbar's launch code (G17). If the tracker kit needs a change, keep it to
`FSUtils.cpp`'s launch call and say so in the report.

## The problem

`BRoster::Launch` never starts the app. Tracker's double-click on an app, LaunchBox,
Terminal's "new window" path, Deskbar's TeamMenuItem/TimeView launches, and
everything else that goes through the roster stops before the new process runs.
The error is `B_NOT_SUPPORTED`.

Check each step in the source:
- `BRoster::_LaunchApp` (`Roster.cpp`, about line 1937) pre-registers the app
  (`_AddApplication`, no team yet), calls `load_image`, then `_SetThreadAndTeam`, and
  only then calls `resume_thread`. If any step fails it calls `kill_thread` and
  `_RemovePreRegApp`.
- `TRoster::HandleSetThreadAndTeam` (`TRoster.cpp`, about line 556) creates a port
  `rAppLooperPort` **in the registrar** and calls `set_port_owner(port, team)` to
  give it to the new team.
- `set_port_owner` (`libkanso/port/port.cpp`, about line 1499) returns
  `B_NOT_SUPPORTED` for any other team. That is the design: a Kanso port is
  owned by the process that created it and dies with that process, so it can't
  be handed to another team. **Don't change that contract.**
- `BApplication::_InitData` (`Application.cpp`, about line 434): a pre-registered
  app swaps its own `fMsgPort` for the roster's port when `appInfo.port >= 0`;
  otherwise it keeps its own port and passes it to `CompleteRegistration`.
  `TRoster::HandleCompleteRegistration` stores whatever port it is given.
- `_LaunchApp` then calls `_SendToRunning`, which looks up `info.port` with
  `GetRunningAppInfo` and sends `B_ARGV_RECEIVED`, `B_REFS_RECEIVED` and the
  launch message list. On Kanso the roster-created port already existed, so
  these messages waited in its queue until the app's looper ran.

app_server ran into the same problem and fixed it by keeping the port where it
was made and watching the client's pidfd (`servers/app_server/ClientTeamWatcher.h`).
The registrar already watches teams through `TeamWatch` (pidfd).

## What to build

1. **The app owns its looper port.** `HandleSetThreadAndTeam` records the team and
   thread, creates no port and doesn't call `set_port_owner`. The pre-registered
   entry has `port == -1` until the app sends `CompleteRegistration` with its own
   `fMsgPort` (the existing `_InitData` else-branch). Look for other code in
   `TRoster`/`Roster.cpp` that assumes a pre-registered app has a valid port, and
   fix it.
2. **Messages sent before the app is ready.** `_SendToRunning` can run before the
   new process reaches `CompleteRegistration`. Those messages must arrive, in
   order, and must not be lost or sent twice. Pick **one** way to do it and explain
   it in `IPC_TRANSPORT.md`. Two options:
   - (a) the launcher waits until the team is registered. Use a registrar request
     that is answered when `CompleteRegistration` arrives, like the existing
     `fIARRequestsByID` queue for `IsAppRegistered`, with a timeout.
   - (b) the registrar holds the messages and forwards them once the port is
     known.

   No sleep-and-poll loops. A `B_ARGV_ONLY` app gets argv only, as now. A launch
   with `launchSuspended` (the `_appThread` out-parameter) must still return before
   the app runs, because the caller resumes it. Make sure your choice doesn't
   deadlock that case.
3. **The process dies before it registers.** If the launched process exits or
   crashes before `CompleteRegistration`, remove the pre-registered entry and
   answer any waiting launcher or `IsAppRegistered` request with an error. Use
   `TeamWatch` (pidfd). Start watching the team at `SetThreadAndTeam`, not only
   after registration completes. A second launch of the same signature
   afterwards must not get `B_ALREADY_RUNNING`.
4. **Single-launch and already-running.** `B_SINGLE_LAUNCH` and
   `B_EXCLUSIVE_LAUNCH` must still work. A second `Launch` of a running
   single-launch app sends the refs/argv to the running team (`B_REFS_RECEIVED` /
   `B_ARGV_RECEIVED` / `B_SILENT_RELAUNCH`) and returns `B_ALREADY_RUNNING`. Two
   launches at once of an exclusive app start one process.
5. **Deskbar uses the roster again.** Remove the `load_image`/`resume_thread`
   workaround in `BarApp.cpp` (about lines 755–795). Launch the menu entry with
   `be_roster->Launch(&ref)`. The same comment says the registrar "accepts an
   entry_ref only when that process has already opened the parent directory".
   Check whether that is true. If `entry_ref` → path resolution fails for
   directories the resolving process hasn't opened, that is a real bug: find
   where it lives and either fix it (if it is in the files you own) or report it
   with file and line. Don't paper over it by resolving links in each caller. Keep
   the symlink-to-binary behaviour (`BRoster` resolves an app ref that is a
   symlink).
6. Leave `set_port_owner` calls in `Message.cpp` and `KMessage.cpp` alone unless
   one of them breaks launch. They already treat `B_NOT_SUPPORTED` as harmless.
   List any you find that don't.

## Tests

- GTest (host, registrar running in-process or as a child, as the existing L-tests
  do):
  - `Launch` of a test app binary returns `B_OK` with a team id.
  - The child receives `B_ARGV_RECEIVED` with the given argv.
  - `Launch` with a ref sends `B_REFS_RECEIVED`.
  - A child that exits before registering leaves no roster entry, and a second
    launch works.
  - A second launch of a single-launch app returns `B_ALREADY_RUNNING`, and the
    running child gets the message.
  - `launchSuspended`: the app doesn't run until it is resumed.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop). Show each step with a screendump:
  1. an app started from Deskbar's leaf menu through `BRoster::Launch`;
  2. an app started by double-clicking it in a Tracker window of
     `/usr/share/kanso/apps`;
  3. `Terminal` opening a second window (Terminal's "new window" path uses
     `Launch`);
  4. the Deskbar team list showing each launched app once.

## Done when
- `BRoster::Launch` starts apps and delivers their launch messages; Deskbar uses
  it; Tracker double-click launches.
- `set_port_owner` still returns `B_NOT_SUPPORTED` for another team.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus the screendumps, the option you chose in
  step 2 and why, and the result of the `entry_ref` check in step 5.
