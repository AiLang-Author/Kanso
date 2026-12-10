# Syscall audit: what's left of libroot to implement or translate

Snapshot: 2026-12-06, `origin/main` at 2da4246. Method:
1. `scripts/link_probe.sh` on a clean checkout of main: every Kanso archive
   linked `--whole-archive` with libkanso and `-z defs`. That gives what the
   compiled kits need today.
2. Every function name declared in Kanso's kernel-facing headers
   (`headers/os/kernel/*.h`, `FindDirectory.h`, `private/system/syscalls.h`,
   `private/libroot/*.h`) matched against the upstream sources of the servers
   and apps we'll port next. That gives what's coming beyond the kits.
3. The upstream libroot code we carry (`src/kanso/libs/libroot/`) read for its
   own system dependencies.

Rerun with `scripts/link_probe.sh` (step 1). Per-symbol Linux mappings are in
`docs/plan/STUB_AUDIT.md`; this file is the inventory and the decisions.

## 1. The kits today: 149 undefined symbols, all owned

(The probe previously showed 206: 57 were OpenSSL functions libnetapi links,
not Kanso work. The probe now links OpenSSL.)

| Lane | Count | What | Linux mechanism | Agent |
|---|---|---|---|---|
| B0 | 33 | KMessage (17), BIconUtils (5), driver_settings (4), architecture (3), parsedate | Upstream code, just build it (`libs/libroot` → `libkanso/compat`, `libs/icon`) | G1 |
| L1 | 12 | `system_time`, `real_time_clock`, `snooze`(`_until`), `get_system_info`, `debugger`, `__init_once`, `__gUmask`, `__get_safemode_boolean`, scheduler hints, `__swap_float` | vDSO `clock_gettime`, `clock_nanosleep(TIMER_ABSTIME)`, `sysinfo`, futex | G1 |
| L2 | 14 | `spawn/resume/wait_for/exit/kill_thread`, `find_thread`, `rename_thread`, `set_thread_priority`, `_get_thread_info`, `send/receive_data`, `kill_team`, `_get_team_info`, `load_image` | pthread + futex gate, `gettid`, `/proc`, pidfd, fork+exec with start pipe | G2 |
| L3 | 18 | semaphores (6), Kanso private locks: `__mutex_*` (5), `__recursive_lock_*` (2), `__rw_lock_*` (5) | futex | G2 |
| L4 | 15 | add-ons (5), `find_directory`/`find_path*` (4), areas (6) | `dlopen` behind a static-registry seam, XDG paths, memfd + mmap | G3 |
| L5 | 42 | 33 `_kern_*` VFS calls, `fs_*_attr`, `fs_stat_dev`, `next_dev`, `dev_for_path`, stat conversion, index | `*at` calls, xattr, `statx`, `/proc/self/mountinfo`, inotify | G4 |
| L6 | 15 | ports (11), `get_launch_daemon_port`, `_kern_transfer_area`, `_kern_reserve_address_range`, `set_port_owner` | eventfd + epoll queue; abstract SEQPACKET + memfd cross-process (IPC_TRANSPORT.md) | G5 |

`_kern_*` declarations: 48 in `system/syscalls.h`, 34 referenced. **14 have no
callers and can be deleted now** (L6, register row S-11):
`_kern_area_for`, `_kern_close_port`, `_kern_create_area`, `_kern_create_port`,
`_kern_delete_area`, `_kern_delete_port`, `_kern_get_area_info`,
`_kern_port_buffer_size_etc`, `_kern_port_count`, `_kern_read_port_etc`,
`_kern_set_area_protection`, `_kern_writev_port_etc`,
`_kern_register_messaging_service`, `_kern_unregister_messaging_service`.

## 2. Upstream libroot code we carry

| File | Depends on | Verdict |
|---|---|---|
| `parsedate.cpp` (1165 lines) | nothing | Keep, build into libkanso (B0) |
| `Architecture.cpp` | `stat` | Keep; report `x86_64` only (B0) |
| `driver_settings.cpp` | `open`/`read`/`stat`, settings paths | Keep; paths from `find_directory` per FILESYSTEM_LAYOUT (B0, then L4) |
| `KMessage.cpp` | ports (`SendTo`) | Keep; `SendTo` gets a team argument and uses `SendToPort` (B0, then L6 phase B) |
| `stack_protector.cpp` | defines `__stack_chk_fail`, `__stack_chk_fail_local`, `__stack_chk_guard` | **Delete.** glibc provides these. Building it into libkanso would override glibc's stack-smashing protection. Register row S-14 |

## 3. What the servers and apps add (not compiled yet)

Measured from upstream sources of app_server, registrar, input_server,
launch_daemon, Tracker (kit + app), Deskbar, Terminal, media_server. Each
component uses 28–66 distinct libroot/kernel API names; **25 of them aren't
already needed by the kits** (after removing comment-text noise). Most land in
existing lanes. A few are decisions.

### Extends an existing lane

| Call | Users | Lane | Mapping |
|---|---|---|---|
| `area_for`, `resize_area` | app_server | L4 | already in scope |
| `get_sem_count` | Terminal | L3 | already in scope |
| `port_buffer_size` | input_server | L6 | already in scope |
| `real_time_clock_usecs` | app_server | L1 | already in scope |
| `debug_printf` (130+ call sites) | app_server, registrar, launch_daemon, Terminal | L1 | real function, S-08 |
| `get_cpuid` | app_server | L1 | `__get_cpuid` / `cpuid` instruction |
| `send_signal(thread, sig)` | registrar, launch_daemon, Terminal | L2 | `tgkill` for threads, `kill`/`pidfd_send_signal` for teams |
| `get_extended_team_info` | Terminal | L2 | `/proc/<pid>/{stat,status,cwd,cmdline}` |
| `_kern_load_image`, `__flatten_process_args` | Tracker | L2 | same path as `load_image` |
| `fs_mount_volume` | launch_daemon | L5 | `mount(2)` / new mount API (`fsopen`/`fsmount`), privileged |
| `query(...)` users (Tracker queries) | Tracker | L5 → FS-007 | `B_UNSUPPORTED` until the Ext4BFS query backend |

### Port the callers (no emulation)

| Call | Users | Why not implement | Plan |
|---|---|---|---|
| `suspend_thread(other)` | Terminal `TermParse.cpp:231`, Tracker `TaskLoop.cpp:607`, `StatusWindow.cpp:396`, app_server remote backend | Linux can't safely stop one thread of a process | TX-008: cooperative pause flag + futex at each site. app_server's remote backend goes away with GFX-011 |
| `_kern_shutdown` | registrar (4) | Shutdown belongs to PID 1 | Registrar asks AOS Init over its control socket (INIT-007); until then `reboot(2)` after `sync`, privileged |
| `_kern_set_timezone`, `_kern_set_real_time_clock_is_gmt` | launch_daemon | No kernel timezone on Linux | Write `/etc/localtime` (symlink to zoneinfo), RTC mode via `/etc/adjtime`; owned by the time preferences path, not libkanso |
| `set_registrar_authentication_port`, `parse_passwd_line`, `parse_group_line`, `parse_shadow_pwd_line` | registrar, launch_daemon | Kanso's registrar runs its own user database | **Decision needed** (below) |

### Delete with their callers

| Call | Users | Why |
|---|---|---|
| `_kern_kernel_debugger` | registrar | Enters Kanso's kernel debugger; no equivalent, not wanted |
| `_kern_frame_buffer_update` | app_server | Tells Kanso's kernel debugger where the framebuffer is |
| `ktrace_printf` | app_server | Kanso kernel tracing; use ordinary logging |
| `debug_thread` | app_server | Kanso debugger API |
| `_kern_register/unregister_messaging_service` | registrar | Kanso kernel → registrar messaging; Kanso's registrar gets its events from inotify/rtnetlink/its own sockets |

## 4. Decisions (approved by the user, 2026-12-06)

1. **User accounts: the registrar's authentication server is dropped.** Kanso
   uses the Linux user database through glibc (`getpwnam`, `getgrouplist`, NSS;
   PAM later). Don't port `AuthenticationManager`, `parse_passwd_line`,
   `parse_group_line`, `parse_shadow_pwd_line` or
   `set_registrar_authentication_port`; delete their callers. Registrar keeps the
   app roster, MIME and clipboard duties only.
2. **Shutdown/reboot: registrar decides, AOS Init acts.** Registrar quits apps
   in Kanso's order, then asks AOS Init over its control socket to power off or
   reboot (INIT-007). No `_kern_shutdown` in libkanso.
3. **Timezone/RTC: a small privileged helper** owned by the time preferences
   app writes `/etc/localtime` and `/etc/adjtime`. Not libkanso; no
   `_kern_set_timezone`/`_kern_set_real_time_clock_is_gmt`.

## 5. Totals

- Kits: 149 symbols across 7 lanes, 0 unowned. Floor: B0 removes 33 with no new code.
- Servers/apps add ~25 names: ~13 extend existing lanes, ~7 need caller ports,
  5 get deleted, plus 3 decisions above.
- `_kern_*`: 48 declared → 34 referenced → after L5/L6 and TX-017, 0 (header deleted).
