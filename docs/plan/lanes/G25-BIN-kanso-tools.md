# Grok 25: Kanso's command-line tools (lane BIN)

Lane: `BIN`. Directories: `src/kanso/bin/` (where `mimeset` and `resattr` live), its
`CMakeLists.txt`, `scripts/kanso-stage.sh` (the `/usr/bin` tool list only),
`src/kanso/data/deskbar/categories` (skip rows), their tests and
`docs/plan/API_DIFFERENCES.md`. Task IDs: APP-040 and up, one per small group.
Work in `~/kanso-wt/BIN` on branch `lane/BIN`, from current main (`d95eaba` or later).
Read `COMMON.md` and CLAUDE.md ("No shoehorning", dev loop), and look at how
`src/kanso/bin/mimeset` was ported. G22, G23 and G24 are running.
**Don't touch** kits, servers or apps. If a tool needs a kit fix, report it with
file, line and owner.

## The problem

Kanso's scripting and attribute tools are missing: `hey`, `query`, `open`,
`listattr` and the rest. Users and scripts on Kanso depend on them. They are thin
programs on top of the kits, so they are good tests of the kits too.

## What to port

From `src/haiku-upstream/src/bin/`, grouped:
1. **Attributes:** `addattr`, `catattr`, `listattr`, `rmattr`, `copyattr`, `mvattr`.
   Typed attributes are xattrs on Kanso. The tools go through the storage kit
   (`BNode`), not raw xattr calls, so they show what Kanso apps see.
2. **Types and resources:** `setmime`, `settype`, `setversion`, `version`,
   `listres`, `xres`. `mimeset` and `resattr` are already there.
3. **Queries and indexes:** `query`, `lsindex`, `mkindex`, `rmindex`, `reindex`. Check
   them against `libkanso/fs/index_query.cpp`. An index operation Kanso can't do
   returns its real error, and you list it.
4. **Scripting and roster:** `hey`, `roster`, `open`, `quit`, `waitfor`, `message`,
   `spybmessage`.
5. **Desktop:** `desklink` (adds Deskbar items; G22 makes them load, so test it after
   G22 lands or say it waits on G22), `alert`, `notify`, `clipboard`, `filepanel`,
   `trash`, `draggers`, `setdecor`, `setcontrollook`, `screeninfo`, `listfont`,
   `modifiers`, `translate`, `urlwrapper`, `finddir`, `findpaths`, `isvolume`.
6. **System:** `shutdown` (through the registrar, same path as Deskbar's menu),
   `sysinfo` (from Linux `/proc` and `/sys`, the same data `get_system_info` uses).

**Don't port:** tools that inspect Kanso kernel objects Kanso doesn't have
globally (`listarea`, `listport`, `listsem`, `listimage`, `catarea`), file systems
and disks (`bfs_tools`, `mkfs`, `mount`, `unmount`, `checkfs`, `resizefs`,
`makebootable`, `writembr`, `diskimage`, `driveinfo`, `eject`), package tools
(`package`, `pkgman`, `package_repo`), `launch_roster` (no launch_daemon),
Bluetooth, media (`beep`, `media_client`, `installsound`, `setvolume`; wait for the
media lane), and tools Linux already has (`ps`, `top`, `df`, `pidof`, `renice`,
`prio`, `tty`, `logname`, `id`, `clear`, `printenv`, `watch`, `unzip`). List these in
the report with the reason.

**Names.** A tool must not replace a program buildroot already installs in
`/usr/bin`. Check the staged tree. On a clash, keep the Linux one and report it.
For each tool that carries a `.rdef`, add `skip <tool>` to
`src/kanso/data/deskbar/categories`, or it shows up in Deskbar's Applications menu.

## Tests

- GTest or a shell test driven by ctest, per group: attribute round trip
  (`addattr` → `catattr` → `listattr` → `rmattr`), `settype` then `catattr BEOS:TYPE`,
  `query` finds a file by name and by an indexed attribute, `hey` gets a property from
  a test app, `roster` lists the test app, `open` launches a file's preferred app.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop): run each tool once and capture the output in the report;
  screendumps for `alert` and `notify`.

## Done when
- Every tool in groups 1–6 is ported or listed with its blocker.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus a table (tool, status, blocker), the guest
  output per tool, and any name clashes.
