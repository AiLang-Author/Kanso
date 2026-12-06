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

### Threading (10) — replace with pthreads per TX-016
- [ ] `spawn_thread`
- [ ] `kill_thread`
- [ ] `resume_thread`
- [ ] `suspend_thread`
- [ ] `rename_thread`
- [ ] `set_thread_priority`
- [ ] `exit_thread`
- [ ] `wait_for_thread`
- [ ] `find_thread`
- [ ] `send_signal`

### Thread/team info (7) — replace with /proc reads or drop
- [ ] `_get_thread_info` / `get_thread_info` macro
- [ ] `_get_next_thread_info` / `get_next_thread_info` macro
- [ ] `_get_team_info` / `get_team_info` macro
- [ ] `_get_next_team_info` / `get_next_team_info` macro
- [ ] `kill_team`
- [ ] `send_data` / `receive_data` / `has_data`

### Semaphores (7) — replace with pthreads mutexes+condvars per TX-004/TX-005
- [ ] `create_sem`
- [ ] `delete_sem`
- [ ] `acquire_sem`
- [ ] `acquire_sem_etc`
- [ ] `release_sem`
- [ ] `release_sem_etc`
- [ ] `get_sem_count`

### Sem info (2)
- [ ] `_get_sem_info`
- [ ] `_get_next_sem_info`

### Areas (8) — replace with shm_open/mmap per TX-015
- [ ] `create_area`
- [ ] `clone_area`
- [ ] `find_area`
- [ ] `area_for`
- [ ] `delete_area`
- [ ] `resize_area`
- [ ] `set_area_protection`
- [ ] `_get_area_info` / `_get_next_area_info`

### Ports (12) — replace with Unix domain sockets per IPC-001
- [ ] `create_port`
- [ ] `find_port`
- [ ] `read_port`
- [ ] `write_port`
- [ ] `close_port`
- [ ] `delete_port`
- [ ] `port_buffer_size`
- [ ] `port_count`
- [ ] `port_buffer_size_etc`
- [ ] `read_port_etc`
- [ ] `write_port_etc`
- [ ] `set_port_owner`

### Port info (2)
- [ ] `_get_port_info`
- [ ] `_get_next_port_info`

### Time (5) — replace with clock_gettime per TX-017
- [ ] `real_time_clock`
- [ ] `set_real_time_clock`
- [ ] `real_time_clock_usecs`
- [ ] `system_time`
- [ ] `system_time_nsecs`

### Sleep (3) — replace with nanosleep per TX-017
- [ ] `snooze`
- [ ] `snooze_etc`
- [ ] `snooze_until`

### Debugger (2)
- [ ] `debugger`
- [ ] `disable_debugger`

### System info (1)
- [ ] `get_system_info`

### Wait (2) — replace with epoll per TX-022
- [ ] `wait_for_objects`
- [ ] `wait_for_objects_etc`

### Alarm (1)
- [ ] `set_alarm`

### Misc (2) — delete, these are jokes from BeOS
- [ ] `is_computer_on`
- [ ] `is_computer_on_fire`

### Other (1)
- [ ] `get_stack_frame` (in SupportDefs.h)

---

## syscalls.h _kern_* stubs (48 declarations, 0 implemented)

File: `src/renku/libs/include/renku/system/syscalls.h`

These are Haiku kernel syscall wrappers. Every one must be either replaced
by a POSIX call at the call site, or wrapped into a shim that does the
POSIX equivalent.

### Area syscalls (7) — same as area stubs above
- [ ] `_kern_reserve_address_range`
- [ ] `_kern_transfer_area`
- [ ] `_kern_set_area_protection`
- [ ] `_kern_create_area`
- [ ] `_kern_delete_area`
- [ ] `_kern_area_for`
- [ ] `_kern_get_area_info`

### Port syscalls (8) — same as port stubs above
- [ ] `_kern_create_port`
- [ ] `_kern_close_port`
- [ ] `_kern_delete_port`
- [ ] `_kern_writev_port_etc`
- [ ] `_kern_read_port_etc`
- [ ] `_kern_port_buffer_size_etc`
- [ ] `_kern_port_count`

### Messaging service (2)
- [ ] `_kern_register_messaging_service`
- [ ] `_kern_unregister_messaging_service`

### VFS (32) — replace with POSIX file ops when the storage runtime lands
- [ ] `_kern_open`
- [ ] `_kern_open_entry_ref`
- [ ] `_kern_open_dir`
- [ ] `_kern_open_dir_entry_ref`
- [ ] `_kern_open_parent_dir`
- [ ] `_kern_open_attr_dir`
- [ ] `_kern_open_query`
- [ ] `_kern_close`
- [ ] `_kern_dup`
- [ ] `_kern_fsync`
- [ ] `_kern_seek`
- [ ] `_kern_read`
- [ ] `_kern_write`
- [ ] `_kern_read_dir`
- [ ] `_kern_rewind_dir`
- [ ] `_kern_read_stat`
- [ ] `_kern_write_stat`
- [ ] `_kern_read_link`
- [ ] `_kern_create_symlink`
- [ ] `_kern_create_dir`
- [ ] `_kern_remove_dir`
- [ ] `_kern_unlink`
- [ ] `_kern_rename`
- [ ] `_kern_remove_attr`
- [ ] `_kern_rename_attr`
- [ ] `_kern_lock_node`
- [ ] `_kern_unlock_node`
- [ ] `_kern_entry_ref_to_path`
- [ ] `_kern_write_fs_info`
- [ ] `_kern_start_watching`
- [ ] `_kern_stop_watching`
- [ ] `_kern_stop_notifying`

---

## Inline shims (10)

These have bodies but are wrong/incomplete for production.

| Shim | File | What it does | Correct replacement |
|------|------|-------------|-------------------|
| `debug_printf` macro | OS.h:202 | fprintf to stderr | Keep as-is or replace with syslog |
| `atfork` static func | InitTerminateLibBe.cpp:35 | pthread_atfork wrapper | Acceptable — verify child-side semantics |
| `port_message_info` struct | OS.h | Empty-ish struct def | Fill when ports are implemented |
| `dev_t` / `ino_t` overlay | posix/sys/types.h | int32 / int64 over glibc widths | Keep until node_ref matches Linux dev_t |
| `st_crtime` macro | Statable.h | maps to `st_ctim.tv_sec` | Real creation time, or drop the field |
| `O_NOTRAVERSE` | StorageDefs.h, Statable.h | constant 0x2000 | Map to `O_NOFOLLOW` at the open call |
| `O_RWMASK` | StorageDefs.h | `O_ACCMODE` | Keep |
| `S_IUMSK` | StorageDefs.h, Statable.h | 07777 | Keep |
| `SYMLOOP_MAX` | StorageDefs.h | 16 | Keep |
| `fs_interface.h` | drivers/fs_interface.h | flags only; kernel FS API omitted | Replace if a file system module is ported |

---

## Storage kit calls with no body (14)

Declared by copied Haiku headers. The storage kit calls them. No `.cpp` body yet.

### Attributes and volumes
- [ ] `fs_read_attr`
- [ ] `fs_write_attr`
- [ ] `fs_stat_attr`
- [ ] `fs_stat_dev`
- [ ] `next_dev`
- [ ] `dev_for_path`

### stat conversion
- [ ] `convert_to_stat_beos`
- [ ] `convert_from_stat_beos`

### Driver settings, umask, safemode
- [ ] `load_driver_settings`
- [ ] `unload_driver_settings`
- [ ] `parse_driver_settings_string`
- [ ] `get_driver_settings`
- [ ] `__gUmask` (data, not a function)
- [ ] `__get_safemode_boolean`

---

## Config stubs (2)

| File | Purpose | Disposition |
|------|---------|------------|
| `support_kit_config.h` | `BLOCKER_ALWAYS_SEMAPHORE_STYLE 0` | Keep — selects pthread codepath |
| `tracing_config.h` | `ENABLE_TRACING 0`, `BMESSAGE_TRACING 0` | Keep — disables Haiku kernel tracing |

---

## Interface kit calls with no body (4)

Declared by copied Haiku headers. The interface kit calls them. No `.cpp` body yet.

### Catalog and ABI
- [ ] `gSystemCatalog` (`BPrivate::BCatalog`, SystemCatalog.h) — data. Used by AboutWindow, ColorControl, ColumnTypes, DecorInfo, Dragger, Menu, PrintJob, TextView, ZombieReplicantView
- [ ] `__gABIVersion` (libroot_private.h) — data. TabView.cpp compares it to `B_HAIKU_ABI_GCC_2_HAIKU`

### Color conversion
- [ ] `hsl_color::from_rgb` (HSL.h) — TextControl.cpp
- [ ] `hsl_color::to_rgb` (HSL.h) — TextControl.cpp

AGG was not referenced. No interface source included `<ft2build.h>`. No new `_kern_*` declarations.

---

## Media kit calls with no body (13)

Declared by Haiku headers. The media kit calls them. No `.cpp` body yet. Area, port, semaphore, thread, and time calls are already listed under OS.h.

### Scheduler
- [ ] `suggest_thread_priority` (scheduler.h) — MediaClientNode.cpp, MediaRecorderNode.cpp
- [ ] `estimate_max_scheduling_latency` (scheduler.h) — MediaEventLooper.cpp

### Add-on images
- [ ] `load_add_on` (image.h) — AddOnManager.cpp, PluginManager.cpp, DormantNodeManager.cpp
- [ ] `unload_add_on` (image.h) — same files
- [ ] `get_image_symbol` (image.h) — same files
- [ ] `_get_image_info` (image.h, via `get_image_info`) — Controllable.cpp

### Paths and locks
- [ ] `find_paths_etc` (FindDirectory.h) — AddOnManager.cpp. Storage PathFinder.cpp calls it too
- [ ] `__mutex_init` (locks.h) — RealtimeAlloc.cpp, TimedEventQueue.cpp
- [ ] `__mutex_init_etc` (locks.h) — RealtimeAlloc.cpp
- [ ] `__mutex_destroy` (locks.h) — RealtimeAlloc.cpp
- [ ] `__mutex_lock` (locks.h) — `MutexLocker` in MediaRoster.cpp, MediaTheme.cpp, RealtimeAlloc.cpp, TimedEventQueue.cpp
- [ ] `__mutex_unlock` (locks.h) — same `MutexLocker` sites

### Reader/writer lock
- [ ] `RWLocker` (RWLocker.h) — constructor, destructor, `ReadLock`, `ReadUnlock`, `WriteLock`, `WriteUnlock`. AdapterIO.cpp. No `RWLocker.cpp`

`get_architecture` is defined in `libs/libroot/Architecture.cpp`. `ServerInterface.h` and `DataExchange.h` matched the copies already under support. Flat `Notifications.h` is the media header. The notification kit includes `<notification/Notifications.h>`.

---

## Audit schedule

- After each new kit compiles: add any new stubs to this file
- Before each milestone: review unchecked items, flag any that have
  been sitting for 2+ milestones without a plan
- **Gate**: nothing links into a shipping binary with an unimplemented
  stub — the linker will catch it, but the audit catches it earlier
