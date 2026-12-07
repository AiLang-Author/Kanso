# Stub Audit — Compilation Shims That Must Not Ship

**Purpose**: Every entry here is a declaration or shim added solely to make
Haiku source compile against glibc. None have implementations. Each must be
either replaced with a Linux syscall/POSIX equivalent or deleted (along with
the code that calls it) before the kit can link into a running binary.

**Strategy**: Use Linux syscalls directly for the performance spine (IPC,
threading, shared memory, synchronization). Use glibc for file I/O,
networking, strings, math. Do not recreate Haiku's kernel semantics — map
each primitive to the best Linux mechanism. See CLAUDE.md for the full table.

**Rule**: When you add a new stub to compile a kit, add it here. When you
implement or delete one, check it off. Periodic audits should verify nothing
is left unchecked that has been sitting for more than one milestone.

---

## OS.h API stubs (66 declarations, 0 implemented)

These are `extern` declarations in `src/renku/libs/include/renku/kernel/OS.h`
with no corresponding `.cpp` body anywhere.

### Threading (10) → `pthread_create` + futex gate + `gettid`/`tgkill`
glibc must create every thread (TLS, errno, malloc arenas, stack guard), so
never raw `clone3`. Haiku threads start suspended and Linux threads don't:
`spawn_thread` starts a pthread that waits on a futex gate before running the
user function. thread_id = the kernel TID (`gettid`), kept in a TID → record
registry with the pthread_t, gate and exit status.
- [x] `spawn_thread` → `pthread_create` with a trampoline that blocks on the futex gate
- [x] `kill_thread` → `tgkill(getpid(), tid, SIGKILL)` kills the whole process on Linux; use a cancel request plus `pthread_cancel` instead, and document the difference
- [x] `resume_thread` → futex wake on the gate (first resume); later resumes wake a suspend
- [x] `suspend_thread` → cooperative futex wait at safe points. There is no safe per-thread SIGSTOP; audit callers (TX-008)
- [x] `rename_thread` → `pthread_setname_np` (15-char limit)
- [x] `set_thread_priority` → `setpriority(PRIO_PROCESS, tid, nice)` from a Haiku priority → nice table; `SCHED_FIFO` only for real-time priorities
- [x] `exit_thread` → `pthread_exit` (stores status in the registry)
- [x] `wait_for_thread` → `pthread_join`; registry returns the status
- [x] `find_thread` → thread-local TID + name→TID registry
- [x] `send_signal` → `tgkill`

### Thread/team info (7) → `/proc` reads
- [x] `_get_thread_info` → read `/proc/self/task/<tid>/stat`
- [x] `_get_next_thread_info` → iterate `/proc/<pid>/task/`
- [x] `_get_team_info` → read `/proc/<pid>/stat` + `/proc/<pid>/status`
- [x] `_get_next_team_info` → iterate `/proc/`
- [x] `kill_team` → `kill(pid, SIGKILL)`
- [x] `send_data` / `receive_data` / `has_data` → per-thread `eventfd` + ring buffer, or fold into IPC layer

### Semaphores (7) → `futex` (FUTEX_WAIT / FUTEX_WAKE / FUTEX_WAIT_BITSET)
Atomic int32 + futex. `acquire_sem_etc` timeout maps to
`FUTEX_WAIT_BITSET` with `CLOCK_MONOTONIC` abs timeout.
`get_sem_count` reads the atomic.
- [x] `create_sem` → allocate atomic int32 (mmap anon or heap) + metadata
- [x] `delete_sem` → wake all waiters, free
- [x] `acquire_sem` → atomic decrement, `futex(FUTEX_WAIT)` if contended
- [x] `acquire_sem_etc` → `futex(FUTEX_WAIT_BITSET, ..., &timeout)` for timed; `B_CAN_INTERRUPT` maps to SA_RESTART off
- [x] `release_sem` → atomic increment, `futex(FUTEX_WAKE, 1)`
- [x] `release_sem_etc` → `futex(FUTEX_WAKE, count)`; `B_RELEASE_ALL` → `FUTEX_WAKE(INT_MAX)`
- [x] `get_sem_count` → `atomic_load`

### Sem info (2)
- [x] `_get_sem_info` → read from sem metadata struct
- [x] `_get_next_sem_info` → iterate sem registry

### Areas (8) → `memfd_create` + `mmap` + `mprotect`
Anonymous shared memory via `memfd_create` (no filesystem path, fd-passable
via `SCM_RIGHTS`). `clone_area` = receive fd + `mmap`. Area registry tracks
name→fd+addr mapping.
- [ ] `create_area` → `memfd_create(name)` + `ftruncate` + `mmap`
- [ ] `clone_area` → receive fd via `SCM_RIGHTS` + `mmap`
- [ ] `find_area` → name lookup in area registry
- [ ] `area_for` → address lookup in area registry (walk /proc/self/maps or internal table)
- [ ] `delete_area` → `munmap` + `close(fd)`
- [ ] `resize_area` → `ftruncate` + `mremap`
- [ ] `set_area_protection` → `mprotect`
- [ ] `_get_area_info` / `_get_next_area_info` → read from area registry

### Ports (12) → `io_uring` or `eventfd` + `epoll`
This is IPC-001, the critical path. Message bytes use an eventfd + epoll + a
shared ring first, and io_uring later. A Unix socket is only for connection
setup, discovery, and passing the ring's memfd (SCM_RIGHTS).
- [x] `create_port` → `IdTable<Port>` + `eventfd` doorbell + epoll fd (`librenku/port/port.cpp`)
- [ ] `find_port` → name lookup in the discovery registry (Unix socket namespace, not the data path)
- [x] `read_port` → dequeue from the process-local queue
- [x] `write_port` → enqueue + `eventfd` doorbell
- [x] `close_port` → mark closed, wake waiters; readers drain, writers fail
- [x] `delete_port` → unpublish id, wake waiters with `B_BAD_PORT_ID`
- [x] `port_buffer_size` → peek queue head
- [x] `port_count` → queued message count
- [x] `port_buffer_size_etc` → peek with `Timeout.h` deadline
- [x] `read_port_etc` → futex wait + dequeue; short buffer truncates
- [x] `write_port_etc` → capacity futex, not epoll
- [x] `set_port_owner` → same team `B_OK`, other team `B_NOT_SUPPORTED`

### Port info (2)
- [x] `_get_port_info` → read from port registry
- [x] `_get_next_port_info` → iterate this team's open ports

### Time (5) → `clock_gettime` (vDSO, zero syscall overhead)
These are trivial. `clock_gettime(CLOCK_MONOTONIC)` for system_time,
`clock_gettime(CLOCK_REALTIME)` for real_time_clock. The vDSO makes
these userspace reads with no kernel transition.
- [x] `real_time_clock` → `clock_gettime(CLOCK_REALTIME)` → tv_sec (`librenku/time/time.cpp`, via `renku::RealtimeMicros`)
- [x] `set_real_time_clock` → `clock_settime(CLOCK_REALTIME)`. The header returns `void`, so EPERM cannot come back as `B_PERMISSION_DENIED`.
- [x] `real_time_clock_usecs` → `clock_gettime(CLOCK_REALTIME)` → µs
- [x] `system_time` → `renku::MonotonicMicros()` (`CLOCK_MONOTONIC`)
- [x] `system_time_nsecs` → `clock_gettime(CLOCK_MONOTONIC)` → ns

### Sleep (3) → `clock_nanosleep`
- [x] `snooze` → `snooze_etc` with `B_RELATIVE_TIMEOUT|B_CAN_INTERRUPT` (the kernel ORs the interrupt bit; the libroot wrapper does not)
- [x] `snooze_etc` → `renku::MakeDeadline` + `clock_nanosleep` `TIMER_ABSTIME` on that deadline's clock. `B_CAN_INTERRUPT` returns `B_INTERRUPTED`; otherwise EINTR retries the same deadline. Completed sleep is `B_OK`. Haiku time base `-1` is realtime; `0` is monotonic. Never pass a Haiku time base to `clock_nanosleep`.
- [x] `snooze_until` → absolute `snooze_etc` with `B_CAN_INTERRUPT`

### Debugger (2)
- [x] `debugger` → stderr `debugger(): <msg>`, then `raise(SIGTRAP)` unless disabled (`librenku/time/debugger.cpp`)
- [x] `disable_debugger` → returns 1 if it was enabled; nonzero disables and `prctl(PR_SET_DUMPABLE, 0)`, zero re-enables and sets dumpable to 1

### System info (1) → `/proc` + `sysinfo`
- [x] `get_system_info` → `sysinfo` + `sysconf(_SC_NPROCESSORS_ONLN)` + `/proc/meminfo` + `/proc/vmstat` + `uname` (`librenku/time/system_info.cpp`). Left 0: block cache, ignored pages, needed memory, sem/port/thread/team max and used, kernel build date/time, `kernel_version`. `cpu_info` is not filled.
- [x] `get_cpuid` → `__get_cpuid_count` with subleaf 0 (`librenku/time/cpuid.cpp`). `cpuNum` must be below the online CPU count; the instruction runs on the calling thread. A leaf the CPU does not support returns `B_NOT_SUPPORTED`.

### Wait (2) → `epoll_create1` + `epoll_wait`
- [ ] `wait_for_objects` → build `epoll` set from object_wait_info array, `epoll_wait(-1)`
- [ ] `wait_for_objects_etc` → `epoll_wait(timeout_ms)` with flag translation

### Alarm (1)
- [ ] `set_alarm` → `timer_create(CLOCK_REALTIME)` + `timer_settime`

### Misc (2) — delete outright
- [ ] `is_computer_on` → delete; return 1 inline if anything still calls it
- [ ] `is_computer_on_fire` → delete; return 0.0 inline

### Other (1)
- [ ] `get_stack_frame` (in SupportDefs.h) → `__builtin_frame_address(0)`

---

## syscalls.h _kern_* stubs (48 declarations, 0 implemented)

File: `src/renku/libs/include/renku/system/syscalls.h`

These are Haiku kernel syscall wrappers. Every one must be either replaced
by a POSIX call at the call site, or wrapped into a shim that does the
POSIX equivalent.

### Area syscalls (7) → same `memfd_create`+`mmap` layer as OS.h area stubs
- [ ] `_kern_reserve_address_range` → `mmap(MAP_ANONYMOUS|MAP_NORESERVE)` to reserve VA range
- [ ] `_kern_transfer_area` → `SCM_RIGHTS` fd pass + `mmap` in target
- [ ] `_kern_set_area_protection` → `mprotect`
- [ ] `_kern_create_area` → `memfd_create` + `ftruncate` + `mmap`
- [ ] `_kern_delete_area` → `munmap` + `close(fd)`
- [ ] `_kern_area_for` → address lookup in area registry
- [ ] `_kern_get_area_info` → read from area registry

### Port syscalls (8) → same `eventfd`+`epoll` layer as OS.h port stubs
- [ ] `_kern_create_port` → delegates to port layer
- [ ] `_kern_close_port` → delegates to port layer
- [ ] `_kern_delete_port` → delegates to port layer
- [ ] `_kern_writev_port_etc` → `writev` semantics into port ring buffer
- [ ] `_kern_read_port_etc` → dequeue from port ring buffer
- [ ] `_kern_port_buffer_size_etc` → peek with timeout
- [ ] `_kern_port_count` → atomic read

### Messaging service (2) → Unix socket listener
- [ ] `_kern_register_messaging_service` → bind a well-known Unix socket + register with daemon
- [ ] `_kern_unregister_messaging_service` → close socket + deregister

### VFS (32) → glibc/POSIX file ops (these are plain I/O, no need for raw syscalls)
Haiku's _kern_* VFS calls are thin wrappers around its kernel's VFS.
On Linux, glibc's `openat`, `readlinkat`, `mkdirat`, etc. are the direct
equivalent — `*at` variants for safety with fd-relative paths.
- [x] `_kern_open` → `openat`
- [x] `_kern_open_entry_ref` → bounded `(dev, inode)` path cache (stat-validated, parent rescan), then `openat`
- [x] `_kern_open_dir` → `openat(O_DIRECTORY)`
- [x] `_kern_open_dir_entry_ref` → same resolution + `openat(O_DIRECTORY)`
- [x] `_kern_open_parent_dir` → `openat(dirfd, "..", O_DIRECTORY)`
- [x] `_kern_open_attr_dir` → list xattrs via `flistxattr`
- [x] `_kern_open_query` → `B_UNSUPPORTED` behind `IndexQueryBackend` until FS-007 (not `B_OK`, not a fake fd)
- [x] `_kern_close` → `close`
- [x] `_kern_dup` → `dup` (directories: new `openat` of `"."`)
- [x] `_kern_fsync` → `fsync`
- [x] `_kern_seek` → per-descriptor position (`lseek` for directories)
- [x] `_kern_read` → `pread` (`pos == -1` uses the descriptor cursor)
- [x] `_kern_write` → `pwrite` (`pos == -1` uses the descriptor cursor)
- [x] `_kern_read_dir` → `getdents64` translated into a Haiku `dirent`
- [x] `_kern_rewind_dir` → `lseek(dirfd, 0, SEEK_SET)`
- [x] `_kern_read_stat` → `fstatat` / `statx(STATX_BTIME)`
- [x] `_kern_write_stat` → `fchmodat` / `utimensat` / `fchownat` depending on fields. Creation time and ctime return `B_NOT_SUPPORTED` after the other fields are applied.
- [x] `_kern_read_link` → `readlinkat`
- [x] `_kern_create_symlink` → `symlinkat` (mode ignored)
- [x] `_kern_create_dir` → `mkdirat`
- [x] `_kern_remove_dir` → `unlinkat(AT_REMOVEDIR)`
- [x] `_kern_unlink` → `unlinkat`
- [x] `_kern_rename` → `renameat2`
- [x] `_kern_remove_attr` → `fremovexattr`
- [x] `_kern_rename_attr` → `fgetxattr` + `fsetxattr` + `fremovexattr` (no atomic rename for xattrs)
- [x] `_kern_lock_node` → `flock(LOCK_EX)`
- [x] `_kern_unlock_node` → `flock(LOCK_UN)`
- [x] `_kern_entry_ref_to_path` → path cache, not `name_to_handle_at`. `B_ENTRY_NOT_FOUND` when the parent cannot be scanned.
- [x] `_kern_write_fs_info` → `B_NOT_SUPPORTED` (Linux has no generic volume rename)
- [x] `_kern_start_watching` → `inotify_add_watch`. Events go to an internal sink. `TODO(L6-node-monitor-sink)` for `BMessenger`.
- [x] `_kern_stop_watching` → `inotify_rm_watch`
- [x] `_kern_stop_notifying` → drop listeners for that port/token, then `inotify_rm_watch` when the mask is empty

---

## Inline shims (10)

Superseded by `docs/plan/SHIM_REGISTER.md` (checked by `scripts/shim_audit.sh`).
This table is kept for history; the register is authoritative.

These have bodies but are wrong/incomplete for production.

| Shim | File | What it does | Correct replacement |
|------|------|-------------|-------------------|
| `debug_printf` macro | OS.h:202 | fprintf to stderr | Keep as-is or replace with syslog |
| `atfork` static func | InitTerminateLibBe.cpp:35 | pthread_atfork wrapper | Acceptable — verify child-side semantics |
| `port_message_info` struct | OS.h | Empty-ish struct def | Fill when ports are implemented |
| `dev_t` / `ino_t` overlay | posix/sys/types.h | removed; native 8-byte Linux types | Wire format stays int32 device + int64 inode in `fs/compat_types.h` |
| `st_crtime` macro | Statable.h | `statx(STATX_BTIME)` stored in `__glibc_reserved[0]` | mtime if the filesystem has no birth time |
| `O_NOTRAVERSE` | StorageDefs.h, Statable.h | constant 0x2000 (Linux `O_ASYNC`) | Stripped at open and mapped to `O_NOFOLLOW` |
| `O_RWMASK` | StorageDefs.h | `O_ACCMODE` | Keep |
| `S_IUMSK` | StorageDefs.h, Statable.h | 07777 | Keep |
| `SYMLOOP_MAX` | StorageDefs.h | 16 | Keep |
| `fs_interface.h` | drivers/fs_interface.h | flags only; kernel FS API omitted | Replace if a file system module is ported |

---

## Storage kit calls with no body (14)

Declared by copied Haiku headers. The storage kit calls them. No `.cpp` body yet.

### Attributes and volumes → `xattr` + `statvfs`
- [x] `fs_read_attr` → `fgetxattr` (payload after a native-endian `uint32` type header; `user.haiku.*`)
- [x] `fs_write_attr` → `fsetxattr` (offset 0 replaces; `pos > 0` read-modifies-writes)
- [x] `fs_stat_attr` → `fgetxattr` size and the stored type
- [x] `fs_stat_dev` → `statvfs` + `/proc/self/mountinfo`
- [x] `next_dev` → unique devices from `/proc/self/mountinfo`
- [x] `dev_for_path` → `stat(path)` → `st_dev`

### stat conversion — delete or trivialize
- [x] `convert_to_stat_beos` → field copy; birth time is `st_crtim`, not the `st_crtime` macro
- [x] `convert_from_stat_beos` → field copy back into glibc `struct stat`

### Driver settings, umask, safemode
- [x] `load_driver_settings` → parse a config file from `/etc/renku/` or XDG config (`librenku/compat/driver_settings.cpp`; `$XDG_CONFIG_HOME/renku` or `~/.config/renku`, else `/etc/renku`, plus `kernel/drivers/<name>`)
- [x] `unload_driver_settings` → free the parsed struct
- [x] `parse_driver_settings_string` → same parser on a string buffer
- [x] `get_driver_settings` → return parsed struct
- [x] `__gUmask` (data) → load-time `umask(0); umask(old)` in an init_array (`librenku/time/umask.cpp`). Later `umask()` calls are not copied.
- [x] `__get_safemode_boolean` → compiled header is `bool(const char*, bool defaultValue)`, not `status_t` with a `bool*`. No safemode file, so the default is returned. `B_ENTRY_NOT_FOUND` would be a true bool and would turn safemode on.

`kits/storage/mime/` (16) and `kits/storage/sniffer/` (9) compile into
`renku_storage`. MIME attributes go through `fs_read_attr` / `fs_write_attr`
above. No new attribute shims. `disk_device/` is not ported.

---

## Config stubs (2)

| File | Purpose | Disposition |
|------|---------|------------|
| `support_kit_config.h` | `BLOCKER_ALWAYS_SEMAPHORE_STYLE 0` | Keep — selects pthread codepath |
| `tracing_config.h` | `ENABLE_TRACING 0`, `BMESSAGE_TRACING 0` | Keep — disables Haiku kernel tracing |

---

## Interface kit calls with no body (3)

Declared by copied Haiku headers. The interface kit calls them. No `.cpp` body yet, except `gSystemCatalog`.

### Catalog and ABI → implement in librenku
- [x] `gSystemCatalog` → defined in `kits/locale/InitLocaleKit.cpp`
- [ ] `__gABIVersion` → hardcode `B_HAIKU_ABI_GCC_4` (we're GCC 13, always GCC4+ ABI); single `int32` global

### Color conversion → implement directly (pure math, ~20 lines each)
- [x] `hsl_color::from_rgb` → standard RGB→HSL conversion (`kits/shared/HSL.cpp`, lane B0)
- [x] `hsl_color::to_rgb` → standard HSL→RGB conversion (`kits/shared/HSL.cpp`, lane B0)

AGG was not referenced. No interface source included `<ft2build.h>`. No new `_kern_*` declarations.

---

## Media kit calls with no body (13)

Declared by Haiku headers. The media kit calls them. No `.cpp` body yet.
Area, port, semaphore, thread, and time calls already listed under OS.h.

### Scheduler → `sched_setattr` / `sched_getattr`
- [x] `suggest_thread_priority` → upstream `scheduler.c` table (`librenku/time/scheduler.cpp`). `period`, `jitter`, and `length` are unused, as upstream.
- [x] `estimate_max_scheduling_latency` → `sched_rr_get_interval(0)`, or 10 ms if that is 0 or fails. The Haiku thread id is ignored (per-thread ids are L2).

### Add-on images → `dlopen` / `dlsym` / `dlclose`
Haiku's image loading is its own dynamic linker. Linux uses libdl.
- [ ] `load_add_on` → `dlopen(path, RTLD_NOW|RTLD_LOCAL)`
- [ ] `unload_add_on` → `dlclose`
- [ ] `get_image_symbol` → `dlsym`
- [ ] `_get_image_info` → `dlinfo` + `/proc/self/maps` to fill the struct

### Paths and locks
- [ ] `find_paths_etc` → XDG base dirs (`$XDG_DATA_DIRS`, etc.) + hardcoded Renku paths
- [x] `__mutex_init` → `pthread_mutex_init` (or futex init to 0)
- [x] `__mutex_init_etc` → same with attributes
- [x] `__mutex_destroy` → `pthread_mutex_destroy` (or no-op for futex)
- [x] `__mutex_lock` → `pthread_mutex_lock` (or futex acquire)
- [x] `__mutex_unlock` → `pthread_mutex_unlock` (or futex release)

### Reader/writer lock → `pthread_rwlock_*`
- [x] `RWLocker` → Haiku body in `kits/shared/RWLocker.cpp` (lane B0). `RWLockManager.cpp` is deferred (see Deferred files).

Notes: `get_architecture` defined in `libs/librenku/compat/Architecture.cpp` (x86-64 only; no secondary architectures). `KMessage` container API is upstream in `compat/KMessage.cpp`; `SendTo` / `ReceiveFrom` return `B_NOT_SUPPORTED` (process-local ports are not wired in). `PANIC` calls `debugger` then `abort`. `BIconUtils` is upstream `libicon` (`libs/icon`, static) plus `libs/agg`.
`ServerInterface.h` and `DataExchange.h` match support copies.
Flat `Notifications.h` is the media header; notification kit uses `<notification/Notifications.h>`.

---

## Locale kit calls with no body (4)

Declared by Haiku headers. The locale kit calls them. No `.cpp` body yet.
`load_add_on`, `unload_add_on`, and `get_image_symbol` are already listed
under the media kit; `LocaleRosterData.cpp` calls them too.
ICU symbols resolve to libicu 74.2.

### Attribute indexes
- [x] `fs_stat_index` → `B_UNSUPPORTED` via `IndexQueryBackend` until FS-007 (not `B_OK`). InitLocaleKit.cpp. Roster.cpp calls it too
- [x] `fs_create_index` → `B_UNSUPPORTED` via `IndexQueryBackend` until FS-007 (not a no-op success). InitLocaleKit.cpp

### Images and one-time init
- [ ] `_get_next_image_info` → `dl_iterate_phdr` or walk `/proc/self/maps`. LocaleRoster.cpp, MutableLocaleRoster.cpp
- [x] `__init_once` → futex on the Haiku `int32` control word (`librenku/time/init_once.cpp`), not `pthread_once`. The init status is ignored and the word still becomes `INIT_ONCE_INITIALIZED`. Null control or init returns `B_BAD_VALUE`.

---

## Translation kit text encoding

`convert_from_utf8`, `BCharacterSet::GetConversionID`, and
`BCharacterSetRoster::FindCharacterSetByName` are implemented in
`kits/textencoding/` (glibc `iconv`). `renku_translation` links
`renku_textencoding`.
`get_system_info`, `load_add_on`, `unload_add_on`, and `get_image_symbol` are already listed.
`watch_node` and `stop_watching` are implemented in `kits/storage/NodeMonitor.cpp`.

---

## Error codes (RT-013): done, one follow-up

Done: `Errors.h` keeps glibc's `E*` values. POSIX-equivalent Haiku codes are
`-errno` (`B_ENTRY_NOT_FOUND == -ENOENT`), and Haiku-only codes keep their
INT_MIN-based values. Kit sites that returned `errno` now return
`B_FROM_POSIX_ERROR(errno)`. Tested by `src/renku/libs/tests/errors_test.cpp`.
Note: `B_NOT_ALLOWED == B_ERROR == -EPERM`.

- [x] `strerror(status_t)`: `librenku/time/strerror.cpp` provides `strerror`. Positive errno and `-errno` (up to `B_RENKU_MAX_ERRNO`) use glibc `__xpg_strerror_r` into a thread-local buffer. Haiku-only codes use the upstream table. Anything else is `Unknown error %d`.

---

## Known warnings that are real bugs (don't dismiss)

- [ ] `-Waddress-of-packed-member` in `kits/app/Message.cpp` (788, 801, 803, 817)
  and `MessageAdapter.cpp` (577, 581, 582). Taking the address of a packed
  `message_header`/`field_header` member and using it as an aligned `T*` is
  undefined behavior in C++. x86 tolerates the unaligned load, but the compiler
  may assume alignment (vectorization, folding). Fix with `memcpy` into a local
  or accessors that read unaligned. Not a blocker; fix before optimized builds ship.
- [x] `-Wformat` at `kits/storage/Entry.cpp:764`: `%d` printed with a glibc
  `__dev_t` (64-bit). Fixed by `B_PRIdDEV` / `B_PRIu64` once `dev_t` is the
  native 64-bit type. Wire conversion stays in `fs/compat_types.h`.

## Progress measure

`scripts/link_probe.sh` links every Renku archive (`--whole-archive`) plus
librenku with `-z defs` and counts undefined symbols per lane
(`scripts/link_lanes.tsv`). Baseline: `docs/plan/link_baseline.txt`
(158 on 2026-12-06). The probe fails if the count rises. That list,
not this file, is the authoritative work list for link-time stubs.

---

## libshared

45 of 48 `.cpp` files compile into `renku_shared`. No new stub bodies.

- [ ] `_get_key_map` (`input_globals.h`) → Keymap.cpp. Declared only. No body.

### Deferred files

Not compiled. Each one needs a subsystem that is not ported. The subsystem was not stubbed.

- `kits/shared/_deferred/QueryFile.cpp` — includes `tracker/MimeTypes.h` and `tracker/Utilities.h`. The tracker kit is not on main.
- `kits/shared/_deferred/ExpressionParser.cpp` — calls the MAPM library (`src/libs/mapm`, dozens of C files). MAPM is not ported.
- `kits/shared/_deferred/RWLockManager.cpp` — writes `get_user_thread()->wait_status`. That is Haiku's libroot thread-block path (`private/libroot/user_thread.h`), not a one-line shim.

## Network: BSD → Linux

Being replaced by a native Linux port (lane NET, `docs/plan/lanes/G6-NET-libnetapi-native.md`,
register rows S-09/S-10). The notes below describe the interim compiled-but-unsupported state.

`kits/network/libnetapi/` (20) compiles into `renku_network`. OpenSSL 3
implements `BCertificate` and `BSecureSocket`. TCP, UDP, and
`getaddrinfo` use glibc. `libnetservices` and `libnetservices2` are not
in this target.

No Haiku `struct ifreq`, `ifaliasreq`, `ifconf`, or `sockaddr_dl` is
defined. `sockaddr` / `sockaddr_storage` stay the glibc layouts.
`BNetworkAddress::fLength` holds the length because Linux has no
`sa_len` / `ss_len`. `IF_NAMESIZE` is Linux's 16.

`renku/net/sockio.h` is constants only. Each macro is `#ifndef`, so
Linux `SIOCATMARK`, `SIOCSPGRP`, and `SIOCGPGRP` are not replaced.
No function compiled for Linux issues those ioctls. The Haiku bodies
remain under `#ifdef __HAIKU__`.

`ifreq_stats` in `NetworkInterface.h` and `route_entry` in
`NetworkRoute.h` are in-memory records. They are not passed to `ioctl`.

glibc has no `EAI_PROTOCOL` or `EAI_BADHINTS`. Those `getaddrinfo`
cases are omitted. Unknown codes still fall through to `B_ERROR`.

Each site below returns `B_UNSUPPORTED` when the return type is
`status_t`. Counts and flags return 0, `Media()` returns -1,
`Exists()` / `HasLink()` return false, and the find methods return -1.

### NetworkAddress.cpp

- `SetTo(family, host, port)` and `SetTo(family, host, service)`: `AF_LINK` is not a Linux address family.
- `SetTo(const sockaddr&)`: no `sa_len`. Unknown families, including link addresses, are rejected.
- `SetToLinkLevel` (bytes, name, index), `SetLinkLevelIndex`, `SetLinkLevelType`, `SetLinkLevelFrameType`: would write `sockaddr_dl`.
- `LinkLevelIndex`, `LinkLevelInterface`, `LinkLevelType`, `LinkLevelFrameType`, `LinkLevelAddress`, `LinkLevelAddressLength`: would read `sockaddr_dl`.
- `ResolveForDestination`: `SIOCGETRT` with a Haiku `route_entry` of `sockaddr*`.
- `Unflatten`: a buffer whose family is not `AF_INET`, `AF_INET6`, or `AF_UNSPEC`.
- `ToString` and `operator<` drop the `AF_LINK` case. Link addresses are not stored.

### NetworkDevice.cpp

The 802.11 helpers (`get_80211`, `set_80211`, scan parsing) and
`<net80211/ieee80211_ioctl.h>` are under `#ifdef __HAIKU__` only.

- `Exists`, `Index`: `SIOCGIFINDEX` on an `AF_LINK` socket.
- `Flags`: `SIOCGIFFLAGS`.
- `HasLink`: `IFF_LINK`. On Linux `0x1000` is `IFF_MULTICAST`.
- `Media`, `SetMedia`: `SIOCGIFMEDIA` / `SIOCSIFMEDIA` and `ifr_media`.
- `GetHardwareAddress`: `SIOCGIFADDR` on `AF_LINK`. Linux is `AF_PACKET`.
- `Control`: casts the caller buffer to Haiku `ifreq` or `ieee80211req`.
- `Scan`: `ieee80211_scan_req` / `SIOCS80211`.
- `GetNetworks`, `GetNetwork(name)`, `GetNetwork(address)`: 802.11 scan results. The address match wants `AF_LINK`.
- `GetNextAssociatedNetwork(address)`: `IEEE80211_IOC_BSSID`.

`JoinNetwork` / `LeaveNetwork` only build a `BMessage`. `IEEE80211_REASON_UNSPECIFIED` is the userspace value 1 in that message, not an ioctl struct.

### NetworkInterface.cpp

- `do_ifaliasreq`: Haiku `ifaliasreq` and `B_SOCKET_*`.
- `do_request`: Haiku `ifreq` layout and ioctl numbers.
- `SetTo(index)`: `SIOCGIFNAME` / `ifr_index`.
- `Exists`, `Index`: `SIOCGIFINDEX`.
- `Flags`, `SetFlags`: `SIOCGIFFLAGS` / `SIOCSIFFLAGS`. Flag values differ.
- `MTU`, `SetMTU`: `SIOCGIFMTU` / `SIOCSIFMTU`.
- `Media`, `SetMedia`: `ifr_media`.
- `Metric`, `SetMetric`: `SIOCGIFMETRIC` / `SIOCSIFMETRIC`.
- `Type`: `SIOCGIFTYPE`. Linux has no `ifr_type`.
- `GetStats`: `SIOCGIFSTATS`. `ifreq_stats` is not an ioctl buffer.
- `HasLink`: `IFF_LINK` versus Linux `IFF_MULTICAST`.
- `CountAddresses`: `B_SOCKET_COUNT_ALIASES` / `ifr_count`.
- `FindAddress`, `FindFirstAddress`: `B_SOCKET_GET_ALIAS`.
- `RemoveAddress` (both overloads): `B_SOCKET_REMOVE_ALIAS`.
- `GetHardwareAddress`: `socket(AF_LINK)` plus `SIOCGIFADDR`.
- `AddRoute`: `SIOCADDRT` / `ifr_route`. Linux uses `struct rtentry`.
- `RemoveRoute(family, route)`: `SIOCDELRT` / `ifr_route`.

### NetworkRoster.cpp

- `CountInterfaces`: `SIOCGIFCOUNT`. Haiku stores the count in `ifconf.ifc_value`.
- `GetNextInterface`: `SIOCGIFCONF` over a Haiku `ifreq` array sized with `sa_len`.
- `AddInterface(name)`: `SIOCAIFADDR` / `ifaliasreq`.
- `RemoveInterface(name)`: `SIOCDIFADDR` / `ifreq`.

### NetworkRoute.cpp

- `GetRoutes`: `SIOCGRTSIZE` / `SIOCGRTTABLE` read `ifr_route`.
- `GetDefaultGateway` and `_AllocateAndSetAddress`: no `sa_len`. Only `AF_INET` and `AF_INET6` are copied. `RTF_*` values stored on `route_entry` are Haiku's and are not passed to Linux `SIOCADDRT`.

### NetworkSettings.cpp

- `_ConvertNetworkToSettings`: `AF_LINK` MAC formatting.
- `IsAutoConfigure`: `IFF_AUTO_CONFIGURED` and `IFF_CONFIGURING` are Haiku flags. Those values are `IFF_PORTSEL` and `IFF_AUTOMEDIA` on Linux.

### notifications.cpp

- `start_watching_network(flags, messenger)`: `_kern_generic_syscall(NET_NOTIFICATIONS_SYSCALLS)`. The other overloads forward to this one.

## Audit schedule

- After each new kit compiles: add any new stubs to this file
- Before each milestone: review unchecked items, flag any that have
  been sitting for 2+ milestones without a plan
- **Gate**: nothing links into a shipping binary with an unimplemented
  stub — the linker will catch it, but the audit catches it earlier
