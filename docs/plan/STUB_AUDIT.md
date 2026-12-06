# Stub Audit — Compilation Shims That Must Not Ship

**Purpose**: Every entry here is a declaration or shim added solely to make
Haiku source compile against glibc. None have implementations. Each must be
either replaced with a POSIX equivalent or deleted (along with the code that
calls it) before the kit can link into a running binary.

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

## syscalls.h _kern_* stubs (17 declarations, 0 implemented)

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

---

## Inline shims (3)

These have bodies but are wrong/incomplete for production.

| Shim | File | What it does | Correct replacement |
|------|------|-------------|-------------------|
| `debug_printf` macro | OS.h:202 | fprintf to stderr | Keep as-is or replace with syslog |
| `atfork` static func | InitTerminateLibBe.cpp:35 | pthread_atfork wrapper | Acceptable — verify child-side semantics |
| `port_message_info` struct | OS.h | Empty-ish struct def | Fill when ports are implemented |

---

## Config stubs (2)

| File | Purpose | Disposition |
|------|---------|------------|
| `support_kit_config.h` | `BLOCKER_ALWAYS_SEMAPHORE_STYLE 0` | Keep — selects pthread codepath |
| `tracing_config.h` | `ENABLE_TRACING 0`, `BMESSAGE_TRACING 0` | Keep — disables Haiku kernel tracing |

---

## Audit schedule

- After each new kit compiles: add any new stubs to this file
- Before each milestone: review unchecked items, flag any that have
  been sitting for 2+ milestones without a plan
- **Gate**: nothing links into a shipping binary with an unimplemented
  stub — the linker will catch it, but the audit catches it earlier
