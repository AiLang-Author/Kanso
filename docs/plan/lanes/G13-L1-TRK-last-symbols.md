# Grok 13: the last three probe symbols (lanes L1 + TRK)

Lanes: `L1` (`src/kanso/libs/libkanso/time/`, the system_info code) and `TRK`
(`src/kanso/kits/tracker/`). Small, two independent parts, one commit each.
Read `COMMON.md` and CLAUDE.md "No shoehorning".

Removes `get_cpu_info`, `__flatten_process_args` and `_kern_load_image` from
the link probe. Together with G12, the probe should reach 0.

## Part 1 (L1): `get_cpu_info` on Linux

`get_cpu_info` is public Kanso API (OS.h), so implementing it on Linux is the
product, not emulation. Caller today: Tracker `TaskLoop.cpp` ActivityLevel(), which
sums `active_time` per CPU to see whether the machine is idle.
- Put it next to `get_system_info` in `libkanso/time/system_info.cpp`.
- `active_time` (µs): from `/proc/stat` `cpuN` lines, the sum of
  user+nice+system+irq+softirq+steal (not idle or iowait), converted with
  `sysconf(_SC_CLK_TCK)`. Read the file once per call with `pread`, not once per CPU.
- `current_frequency` (Hz): `/sys/devices/system/cpu/cpuN/cpufreq/scaling_cur_freq`
  (kHz × 1000). If it's absent (QEMU often has none), use 0 and document that
  in `API_DIFFERENCES.md`. Don't make up a number.
- `enabled`: `/sys/devices/system/cpu/cpuN/online` (cpu0 has no such file, so
  it's online).
- Arguments: `firstCPU + cpuCount > system cpu_count` → `B_BAD_VALUE`; null →
  `B_BAD_VALUE`. Match `get_system_info`'s cpu_count source so the two agree.
  Offline CPUs keep their slot.
- Tests: active_time doesn't go down between calls; it rises while a thread spins
  for 100 ms; bad args. Run under `KANSO_TEST_TIME_SCALE`.

## Part 2 (TRK): Tracker's "why won't this app launch" without `_kern_load_image`

`FSUtils.cpp` `LoaderErrorDetails` (~3593) flattens args and calls
`_kern_load_image` with `B_WAIT_TILL_LOADED` purely so that Kanso's runtime
loader writes the missing-library message to an error port. Linux has no such
port. Port the function, don't emulate it:
- Run the target with `posix_spawn`, with `LD_TRACE_LOADED_OBJECTS=1` set in a
  **copy** of the environment (glibc's ld.so then lists dependencies and exits
  without running `main`), and stdout/stderr on a pipe. Collect the
  `=> not found` lines and any ld.so error line into `details`, in the format
  the old port message produced (look at what the caller shows in its alert).
- Non-ELF or not executable → return the `execve` error from the spawn
  (`B_FROM_POSIX_ERROR`), as today's caller expects a failure status.
- Reap the child (`waitpid`, or a pidfd), close the pipe, and bound the read
  (64 KB, 5 s), so a weird binary can't hang Tracker.
- Delete `__flatten_process_args` from `libroot_private.h` and
  `_kern_load_image` from `syscalls.h` if no other caller uses them (grep
  `src/kanso`). If one does, port that caller too, or list it in the report.
- Test: a tiny test binary linked against a `.so` that the test then deletes →
  details name the missing library; a text file → an error status.

## Done when
- `scripts/link_probe.sh`: L1 = 0, and Tracker's two symbols are gone; `--update-baseline`
  in each commit (rebase onto G12 if it landed first; the baseline only goes down).
- `shim_audit.sh` 0 unregistered; the 7-item report from COMMON.md.
