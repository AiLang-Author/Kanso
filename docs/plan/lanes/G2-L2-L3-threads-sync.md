# Grok 2: L2 threads and teams, then L3 semaphores and locks

Lanes: `L2` then `L3`. Directories: `libkanso/thread/`, `libkanso/sync/`.
Task IDs: TX-003..TX-008, TX-010, TX-012. Read `COMMON.md` first.
You can start now; nothing here depends on other lanes.

Upstream semantics: `src/system/kernel/thread.cpp`, `team.cpp`, `sem.cpp`;
userland `src/system/libroot/os/thread.c`, `team.c`, `sem.c`,
`locks/mutex.cpp`, `locks/recursive_lock.cpp`, `locks/rw_lock.cpp`. Kanso's
`src/build/libroot/sem.cpp` and `thread.cpp` are single-threaded placeholders;
don't use them.

## L2: threads (`libkanso/thread/`)

Model: `thread_id` = kernel TID (`gettid()`). One `ThreadRecord` per thread in an
`IdTable<ThreadRecord>` keyed with `AddWithId(tid)`. Every thread is created by
`pthread_create` and detached; nobody calls `pthread_join` (Kanso lets any
thread, or several, wait for a thread; join can't do that).

- **`spawn_thread(func, name, priority, data)`**: create the record, then
  `pthread_create` a trampoline. The trampoline gets its TID, registers itself,
  stores a thread-local pointer to its record, and **signals the spawner**.
  `spawn_thread` waits for that signal and only then returns the TID. **Registration
  must be complete before spawn_thread returns**, so the caller can immediately
  `resume_thread`, `rename_thread` or `wait_for_thread` on the ID. The trampoline then
  blocks on a futex start gate (Kanso threads are created suspended).
- **`resume_thread`**: opens the gate. Return codes as upstream (e.g.
  `B_BAD_THREAD_STATE` when not suspended; check `thread.cpp`).
- **`suspend_thread`**: not referenced by the kits. Support suspending the
  *calling* thread only (futex wait until resumed); another thread →
  `B_NOT_SUPPORTED`. Linux has no safe per-thread stop.
- **`wait_for_thread(id, &status)`**: futex wait on the record's "exited" word;
  any number of waiters; returns the exit status. Match upstream: if the target is
  still in its initial suspended state, check whether Kanso resumes it.
- **`exit_thread(status)`**: store status, mark exited, wake waiters, `pthread_exit`.
  A thread that returns from its function does the same.
- **`kill_thread(id)`**: Kanso kills at once; Linux can't kill one thread without
  the process. Use `pthread_cancel` (deferred) and record "killed" status
  (`B_INTERRUPTED`?). Check the one kit call site and upstream for the status a
  waiter sees. **Be careful with cancellation and cleanup:** cancellation only takes
  effect at cancellation points; locks held are not released; C++ unwinding
  happens (forced unwind). Test that a killed thread's waiters wake, the record
  is removed, and nothing leaks. `kill_thread(find_thread(NULL))` = exit.
- **Record cleanup**: remove the record when the thread has exited **and** no
  waiter still needs its status. Define the rule (Kanso keeps the status until
  someone waits or the team dies) and test it. No unbounded growth from
  fire-and-forget threads.
- **Main/adopted threads**: `find_thread(NULL)` returns `gettid()` for any
  thread, including ones not created by spawn_thread (the main thread, glibc or
  ICU internal threads). Calls that need a record for such a thread create one
  lazily ("adopt").
- `find_thread(name)`: this process's records by name (first match, as upstream).
- `rename_thread`: keep the full name in the record; `pthread_setname_np` gets the
  first 15 chars.
- `set_thread_priority(id, prio)`: returns the **previous** priority, as
  upstream. Kanso priority → nice table for normal priorities;
  `B_REAL_TIME_*` → `SCHED_FIFO` if permitted. Raising priority without privileges
  fails on Linux: store the requested value, keep running, and **list this** in
  your report as a deliberate B_OK-without-effect (priority is advisory). Test the
  return-previous-value contract.
- `_get_thread_info`/`_get_next_thread_info`: record + `/proc/self/task/<tid>/stat`
  (user/kernel time to µs, state).
- `send_data`/`receive_data`/`has_data`: per-record one-slot mailbox with
  Kanso blocking semantics (sender blocks while the target's slot is full;
  receiver blocks until data). Check upstream for buffer size limits and codes.

## L2: teams (`libkanso/thread/`)

`team_id` = PID.
- `kill_team(team)`: `pidfd_open` + `pidfd_send_signal(SIGKILL)`; own team →
  exit. Unknown → `B_BAD_TEAM_ID`.
- `_get_team_info`/`_get_next_team_info`: `/proc/<pid>/stat`, `status`, `cmdline`.
- `load_image(argc, argv, envp)`: Kanso returns the new team's main thread ID
  **suspended**; the caller starts it with `resume_thread`. Implement with `fork`:
  the child blocks reading a pipe, then `execve`s. In the child, only
  async-signal-safe calls between fork and exec. Remember the child in a
  "pending teams" table; `resume_thread(childPid)` writes the pipe;
  `wait_for_thread(childPid)` waits through the pidfd (`waitid(P_PIDFD)`) and
  returns the exit status. Exec failure must reach the parent (CLOEXEC status
  pipe pattern) as an error, not a silent dead child.

## L3: semaphores (`libkanso/sync/`)

Model: `IdTable<Semaphore>`. Correctness first, FIFO like Kanso's kernel:
a mutex-protected count plus a FIFO queue of waiters, each waiting on its own
futex word. The uncontended acquire/release must not make a syscall
(a futex-based mutex is fine for that). Deadlines come from `core/Timeout.h`
(`FUTEX_WAIT_BITSET` with an absolute timespec on the deadline's clock).

**Test counting semantics, contention, timeout behavior and deletion while waiting.**

- `create_sem(count, name)`: count ≥ 0 else `B_BAD_VALUE`.
- `acquire_sem_etc(id, count, flags, timeout)`: waits until `count` units are
  available, FIFO (a large request at the head blocks smaller ones behind it,
  as in Kanso; verify in kernel `sem.cpp`). `get_sem_count` reports negative
  values as Kanso does when threads wait; match upstream exactly.
  Flags: `B_RELATIVE_TIMEOUT`/`B_ABSOLUTE_TIMEOUT`/`B_ABSOLUTE_REAL_TIME_TIMEOUT`;
  a zero relative timeout → `B_WOULD_BLOCK` if not immediately available;
  expired deadline → `B_TIMED_OUT`; `B_CAN_INTERRUPT` + signal → `B_INTERRUPTED`
  (without the flag, keep waiting toward the same deadline); `count <= 0` →
  `B_BAD_VALUE`.
- `release_sem_etc(id, count, flags)`: `B_RELEASE_ALL`, `B_RELEASE_IF_WAITING_ONLY`
  exactly as upstream; `B_DO_NOT_RESCHEDULE` is advisory (no effect, listed).
- `delete_sem(id)` while threads wait: they wake and return `B_BAD_SEM_ID`
  (IdTable keeps the object alive; see its comment). Test with several waiters,
  some with timeouts.
- `_get_sem_info`/`_get_next_sem_info`: this process's sems; `latest_holder`
  tracked.

## L3: Kanso private locks (`libkanso/sync/`)

`locks.h` (`mutex`, `recursive_lock`, `rw_lock`, `__mutex_*`,
`__recursive_lock_*`, `__rw_lock_*`) is used by the kits with its struct layout
from the header. Port upstream `src/system/libroot/os/locks/*.cpp`, replacing
`_kern_mutex_*` syscalls with futex operations on the same int32 fields. Keep
the struct layout. Tests: mutual exclusion under contention, recursion depth,
rw-lock reader concurrency and writer exclusion.
`RWLocker` belongs to B0 (libshared); if it's still undefined when you finish,
note it rather than implementing it here.


## L3: libshared's deferred `RWLockManager.cpp`

It parks waiters with Kanso's libroot thread-block path
(`get_user_thread()->wait_status`, `_kern_block_thread`,
`_kern_unblock_thread`). Port it to a futex per waiter (the same pattern as
your semaphores), don't recreate the Kanso calls. Then un-defer it in
`src/kanso/kits/shared/` and update STUB_AUDIT's libshared section.

## Shims you own (docs/plan/SHIM_REGISTER.md)
None registered today. Don't add any: thread and sync semantics are product
code (Kanso public API on Linux), not shims.


## Server-side additions (SYSCALL_AUDIT section 3; component lanes G7–G10 will need them)
- `send_signal(thread_id, sig)`: `tgkill` for a thread of this process, `kill`
  (or `pidfd_send_signal`) when the ID is a team. Kanso signal numbers vs Linux:
  check upstream `signal.h`; map at this boundary, never redefine `SIG*`.
- `get_extended_team_info` (Terminal): `/proc/<pid>/{stat,status,cmdline,cwd}`
  into the upstream message layout.
- `_kern_load_image` and `__flatten_process_args` (Tracker): the same path as
  `load_image`.
- Do **not** implement `_kern_shutdown` (approved decision: registrar asks AOS
  Init over `\0kanso/init/control`).

## Acceptance
- Probe: L2 = 0 and L3 = 0 (or each leftover explained).
- A stress test: 32 threads × 10k acquire/release on one sem; final count
  correct; no deadlock within 10 s.
- spawn → immediately rename/resume/wait works for 1000 threads in a loop.
- `load_image` + `resume_thread` + `wait_for_thread` runs `/bin/true` and
  `/bin/false` with the right exit statuses; a missing executable reports an error.
