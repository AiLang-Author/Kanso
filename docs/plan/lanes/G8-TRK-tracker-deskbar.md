# Grok 8: tracker kit, Tracker and Deskbar (lane TRK)

Lane: `TRK`. Directories: `src/kanso/kits/tracker/` (libtracker),
`src/kanso/apps/Tracker/`, `src/kanso/apps/Deskbar/`. Task IDs: BUILD-011,
FS-003 (live directory updates), FS-006 (BQuery), IPC-010.
Read `COMMON.md` (including section 5b) and `docs/plan/SYSCALL_AUDIT.md`.

Upstream: `src/haiku-upstream/src/kits/tracker/` (74 files, 69k lines),
`src/apps/tracker/`, `src/apps/deskbar/` (23 files).

## Work

- Compile libtracker as `kanso_tracker` (static), Tracker and Deskbar per
  COMMON 5b. Tracker's app is tiny; the work is libtracker.
- **Un-defer libshared's `QueryFile.cpp`** once `tracker/MimeTypes.h` and
  `tracker/Utilities.h` exist (STUB_AUDIT libshared section).
- **`suspend_thread` on another thread** (`TaskLoop.cpp:607`,
  `StatusWindow.cpp:396`): Tracker pauses its scan/copy threads. Port each site
  to a cooperative pause: a flag plus a futex/condition the worker checks between
  units of work, and resume wakes it. Not an emulation of `suspend_thread`.
- **Queries**: Tracker leans on BQuery (find panel, Trash, recent items, query
  folders). Until FS-007 (Ext4BFS queries), `fs_open_query` returns
  `B_UNSUPPORTED`. Make Tracker degrade visibly and safely: query windows show
  "Queries not supported yet", no crashes, no fake empty results presented as
  real. List each query-dependent feature and how it behaves.
- **Trash**: use the freedesktop Trash layout from
  `docs/plan/FILESYSTEM_LAYOUT.md` (lane L4), not Kanso's per-volume
  `/boot/home/Desktop/Trash` query.
- **Node monitoring**: Tracker windows update through `watch_node`
  (lane L5's inotify path). Make sure nothing assumes Kanso-only opcodes beyond
  what L5 delivers; list gaps.
- **Deskbar**: replicant tray, team list (registrar roster, team = PID),
  `be_roster` calls. Anything that reads Kanso kernel team/thread info goes
  through L2's `_get_team_info`/`_get_thread_info`.
- Volume handling (`BVolumeRoster`): mounts come from `/proc/self/mountinfo`
  (L5); hide pseudo filesystems (proc, sysfs, cgroup, tmpfs under /run ...) from
  the desktop the way file managers do.

## Acceptance
- `kanso_tracker`, Tracker and Deskbar archives build; new probe symbols all owned;
  shim audit clean; `QueryFile.cpp` un-deferred.
- Tests: the cooperative pause at both former `suspend_thread` sites (pause,
  resume, quit while paused); pseudo-filesystem filtering; Trash path mapping.
