# Grok 30: the kernel team and team names (lane TEAMS)

Lane: `TEAMS`. Directories: `src/renku/libs/librenku/thread/` (team and thread
info), `src/renku/libs/include/renku/kernel/OS.h` (`B_SYSTEM_TEAM` only), the
`B_SYSTEM_TEAM` call sites listed below, their tests, and
`docs/plan/API_DIFFERENCES.md`.
Task IDs: RT-020 and up.
Work in `~/renku-wt/TEAMS` on branch `lane/TEAMS`, from current main.
Read `COMMON.md` and CLAUDE.md. Don't change ProcessController or ActivityMonitor
to work around librenku. The point is that they work unchanged.

## The problem

ProcessController's "Threads and CPU usage" menu shows dozens of teams with no
name, and no kernel row. ActivityMonitor and anything else that walks teams is
affected the same way.

- `_get_team_info` (`thread/Thread.cpp`, around line 1369) builds
  `team_info.args` only from `/proc/<pid>/cmdline`. Linux kernel threads have an
  empty cmdline, so each kernel thread becomes a nameless team.
- Haiku has one kernel team, `B_SYSTEM_TEAM`, that owns every kernel thread.
  ProcessController draws it as a special row (`TeamBarMenuItem.cpp`,
  `Utilities.cpp`, `MemoryBarMenuItem.cpp` check `B_SYSTEM_TEAM`).
- Renku defines `B_SYSTEM_TEAM` as 1 (`OS.h:60`). On Linux, pid 1 is
  `/sbin/init`, an ordinary process. So the kernel row never appears, and init is
  treated as the kernel.

## The design (decided; implement it)

Linux already has a kernel team: **`kthreadd`, pid 2**, the parent of every
kernel thread.

1. **`B_SYSTEM_TEAM` becomes 2.** There is no binary compatibility, so everything
   rebuilds. Grep every use of `B_SYSTEM_TEAM` and of a literal team 1, and say
   what each one meant:
   - `servers/registrar/TRoster.cpp` (~1492) adds the kernel team to the vital
     system apps. With team 2 that stays right; check that shutdown never tries to
     quit or signal it.
   - `kits/app/MessageAdapter.cpp` (~303) uses `B_SYSTEM_TEAM` as the reply team
     of a converted kernel message. Find out what reads that team, and make sure
     2 doesn't send a reply anywhere wrong. If the value is only a marker, say so
     in a comment.
2. **One kernel team in the team list.** A process is a kernel thread when
   `PF_KTHREAD` (`0x00200000`) is set in the flags field (field 9) of
   `/proc/<pid>/stat`. kthreadd itself has it too. Don't decide by an empty
   cmdline or by parent pid.
   - `get_next_team_info` returns team 2 once and skips every other kernel
     thread.
   - `get_team_info(B_SYSTEM_TEAM)` reports `args` = `kernel_team` (Haiku's
     name), `thread_count` = the number of kernel threads, and the kernel's
     memory if Linux gives a meaningful number (say which: `/proc/meminfo`
     fields, not a sum of kernel-thread RSS, which is 0). `uid`/`gid` 0.
   - `get_team_info(<pid of some other kernel thread>)` returns
     `B_BAD_TEAM_ID`. The thread belongs to team 2.
3. **Kernel threads as the kernel team's threads.**
   `get_next_thread_info(B_SYSTEM_TEAM, ...)` walks every kernel thread. Each one
   is a `thread_info` with `team` = 2, its pid as the thread id, the name from
   `/proc/<pid>/comm`, its state and priority, and `user_time`/`kernel_time` from
   its `stat`. `get_thread_info(<kthread pid>)` works too and reports team 2.
4. **Usage.** `get_team_usage_info(B_SYSTEM_TEAM, ...)` is the sum over the
   kernel threads. ProcessController's CPU bars for the kernel row and for each
   kernel thread in its submenu must move under load.
5. **Names for every other team.** When cmdline is empty for a process that is
   *not* a kernel thread (a zombie, or a process that cleared its own argv), use
   `/proc/<pid>/comm`. No team should have an empty `args`.
6. **The kernel team can't be hurt.** `kill_team(B_SYSTEM_TEAM)`,
   `send_signal` to team 2 or to a kernel-thread id, `kill_thread` of a kernel
   thread and `set_thread_priority` on one all return `B_NOT_ALLOWED` without
   calling the kernel. Today `kill_team` checks only `team <= 0` and its own
   pid. Haiku refuses these too; check Haiku's behavior for each call and match
   it.

Write the mapping in `API_DIFFERENCES.md` (team 2, `PF_KTHREAD`, the memory
numbers, the refused calls).

## Also check while you are there

- **CPU bars.** In the screenshot every team's bar is empty. That may just be an
  idle guest. Prove it either way: run a busy loop in the guest and check that
  its team's bar and its thread's bar in "Threads and CPU usage" show it near one
  CPU, against `top` in the same guest.
- **"Gone teams..."**: check its numbers after a team exits.
- **ActivityMonitor**: its "Threads" and kernel numbers after the change.

## Tests

- GTest (host):
  - the team walk has exactly one team with `PF_KTHREAD` (team 2, `kernel_team`)
    and no team with an empty `args`;
  - `get_next_thread_info(B_SYSTEM_TEAM)` returns the kernel threads, and their
    names match `/proc/<pid>/comm`;
  - `get_team_info` of another kernel-thread pid is `B_BAD_TEAM_ID`;
  - `kill_team`, `send_signal`, `kill_thread` and `set_thread_priority` against
    the kernel team and a kernel thread return `B_NOT_ALLOWED`, and the kernel
    thread is still there afterwards (no signal was sent; never test this by
    actually signalling);
  - a child that clears its argv still has a name (from comm);
  - team usage of a busy child rises.
  The host test machine is the user's desktop. Only read the host's kernel
  threads. Never signal them.
- QEMU guest (your own, headless, with its own SSH port and monitor socket; never
  the host desktop): screendumps of ProcessController's "Threads and CPU usage"
  menu showing the `kernel_team` row first and no blank rows, its submenu with
  named kernel threads, and a busy loop's bar. Same for ActivityMonitor.

## Done when

- ProcessController and ActivityMonitor show one kernel team and no nameless
  teams, without changes to either app.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus every `B_SYSTEM_TEAM` site and what it
  needed, the memory numbers you chose for the kernel team, and the CPU-bar
  finding.
