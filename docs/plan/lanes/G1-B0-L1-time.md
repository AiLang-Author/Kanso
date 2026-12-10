# Grok 1: Bucket 0, then L1 (time, sleep, system info, misc runtime)

Lanes: `B0` then `L1`. Directories: `libkanso/compat/` and `libkanso/time/`.
Task IDs: RT-001, RT-005, RT-007, RT-008. Read `COMMON.md` first.

## Part 1: Bucket 0 first (no new code; establishes the real baseline)

Wait until the "skipped pieces" work (textencoding, libshared, storage
mime + sniffer, libnetapi) is on `origin/main`: check `git log origin/main`
for those commits. Then:

1. **One runtime library.** Kanso's libroot userland code that we keep
   (`src/kanso/libs/libroot/`: driver_settings, parsedate, Architecture,
   KMessage, ...) must end up in `libkanso.so`, not in a separate static lib.
   `git mv` those sources into `libkanso/compat/` (headers into
   `libkanso/compat/include/`, added as a PRIVATE include dir in libkanso's
   CMakeLists; this is the one libkanso CMake edit you may make). **Delete `stack_protector.cpp`** instead of moving it
   (register row S-14: it would override glibc's stack protection). Then delete the
   `libs/libroot` target and its `add_subdirectory`. agg, icon and libshared stay
   separate static libs (they're part of libbe, not the runtime).
2. **Build every remaining B0 symbol from upstream source**, not new code:
   `scripts/link_probe.sh build --lane B0` must reach 0. libshared must include
   `HSL.cpp` (hsl_color) and `RWLocker.cpp`. Move those two rows from L1/L3 to B0
   in `scripts/link_lanes.tsv`.
3. Land Part 1 as its own commit with `--update-baseline`. This is the real
   unresolved-symbol baseline the other lanes measure against, so push it as soon
   as it's green.

4. **libshared's deferred `ExpressionParser.cpp`** needs MAPM
   (`<m_apm.h>`), which Kanso vendors as plain C in `src/haiku-upstream/src/libs/mapm`
   (38 files). Build it as a static lib `src/kanso/libs/mapm/` from upstream
   source, un-defer `ExpressionParser.cpp`, and update STUB_AUDIT's libshared section.

## Part 2: L1 time and misc runtime (`libkanso/time/`)

Port from upstream where it exists: `src/system/libroot/os/time.cpp`,
`system_info.cpp`, `scheduler.c`, `debug.c`, `safemode_settings.cpp`,
`locks/init_once.cpp`, `arch/x86_64/*` byte-order helpers,
`posix/string/strerror.c`. Kernel semantics: `src/system/kernel/thread.cpp`
(snooze_etc) and `src/system/kernel/real_time_clock.cpp`.

### Time: preserve monotonic vs wall-clock semantics
- `system_time()` = CLOCK_MONOTONIC in µs; `system_time_nsecs()` in ns. Use
  `kanso::MonotonicMicros()` from `core/Timeout.h` so every lane shares one clock.
- `real_time_clock()` (s) / `real_time_clock_usecs()` (µs) = CLOCK_REALTIME.
- `set_real_time_clock()` → `clock_settime`; EPERM → `B_PERMISSION_DENIED`.
- Never mix the clocks: a relative timeout is never computed from wall time.

### Sleep: timeout units and interrupted-sleep behavior
- `snooze`, `snooze_etc(amount, timeBase, flags)`, `snooze_until(time, timeBase)`.
  Build the deadline with `kanso::MakeDeadline` and sleep with
  `clock_nanosleep(clock, TIMER_ABSTIME, ...)` on the deadline's clock, so an
  interrupted sleep resumes toward the **same** deadline and never stretches.
- Signal handling exactly as upstream: read `snooze_etc` in the kernel. With
  `B_CAN_INTERRUPT`, EINTR returns `B_INTERRUPTED`; without it, keep sleeping to
  the deadline. Check which flags the public `snooze()` passes upstream and match.
- Return codes as upstream (completed sleep returns `B_OK`, not B_TIMED_OUT, if
  that's what Kanso does; verify). Zero/negative amounts return at once.
- `snooze_until` with `B_SYSTEM_TIMEBASE` is absolute on system_time().

### System info, debugger, misc
- `get_system_info`: `sysinfo`, `sysconf(_SC_NPROCESSORS_ONLN)`, `/proc/meminfo`,
  `uname`. Fields we can't know honestly are 0 and listed in your report.
  `get_cpu_info` if referenced.
- `debugger(msg)`: print `"debugger(): <msg>"` to stderr, then `raise(SIGTRAP)`
  (RT-008). `disable_debugger`: as upstream semantics allow, via
  `prctl(PR_SET_DUMPABLE)`; document.
- `__init_once(int32* control, status_t (*init)(void*), void* data)`: port
  upstream `init_once.cpp` onto a futex on `*control` (not pthread_once: the
  control word is Kanso's int32 and init takes data). Test concurrent first calls.
- `__gUmask`: a `mode_t` variable initialized at load (read-and-restore umask in
  an init_array function). Document that later umask() changes aren't reflected.
- `__get_safemode_boolean(param, &value)`: Kanso has no safemode settings yet;
  return the upstream "not set" result (`B_ENTRY_NOT_FOUND`), not B_OK.
- `estimate_max_scheduling_latency`, `suggest_thread_priority`: port upstream
  `scheduler.c` logic.
- `__swap_float`, `__swap_double`: port upstream.
- **strerror for status codes** (STUB_AUDIT "Error codes" follow-up): Kanso code
  calls `strerror(status_t)`. libkanso is the libc-level runtime, so it provides
  `strerror` itself, as Kanso's libroot does: positive errno and `-errno` codes
  → glibc's text (via `strerror_r`/`strerror_l`; must stay thread-safe), Kanso-only
  codes → upstream `strerror.c`'s table, unknown → "Unknown error %d".
  Test that `strerror(B_ENTRY_NOT_FOUND)` and `strerror(ENOENT)` both read
  "No such file or directory".


## Shims you own (docs/plan/SHIM_REGISTER.md)
- **S-08** `kernel/OS.h`: make `debug_printf` a real libkanso function (stderr,
  printf-format checked) instead of a macro; keep `B_PAGE_SIZE`/`PAGESIZE` but
  check it against `sysconf(_SC_PAGESIZE)` at load and abort with a clear
  message if they differ.
- Platform guards in `libs/libroot/driver_settings.cpp` and `KMessage.cpp`
  (moving into `libkanso/compat/`): keep one path each, delete the guards.


## Server-side additions (SYSCALL_AUDIT section 3; component lanes G7–G10 will need them)
- `get_cpuid` (app_server): port upstream semantics onto `__get_cpuid_count`.
- `debug_printf` as a real function (S-08) has 130+ server call sites; make it
  thread-safe and line-buffered.
- Do **not** implement `_kern_set_timezone`/`_kern_set_real_time_clock_is_gmt`
  (approved decision: privileged helper, not libkanso).

## Acceptance
- Probe: B0 = 0, L1 = 0 (or each leftover explained).
- Tests cover: clock monotonicity, snooze duration within tolerance, snooze
  interrupted by a signal with and without `B_CAN_INTERRUPT` (use a second thread
  and `pthread_kill`), absolute deadlines in the past, `__init_once` race,
  strerror mapping.
