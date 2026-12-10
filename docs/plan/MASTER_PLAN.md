# Kanso OS — Linux Migration Master Plan

**Generated:** 2026-12-06
**Source data:** TASK_GRAPH.json (87 active tasks in this plan, 270.5 person-days; 4 ARM64 tasks deferred)
**Architecture:** Linux kernel, glibc, native ELF, x86-64 (ARM64 deferred — out of scope for v1)
**Init system:** AOS Init (AILang, PG-driven service registry)

---

## Fixed Architectural Decisions

These are non-negotiable. Do not revisit.

| Decision | Rationale |
|----------|-----------|
| Linux kernel (not Kanso kernel) | Kanso is a Linux-native OS with Kanso's userland UX |
| glibc (not musl, not libroot) | POSIX layer provided by glibc; libroot deleted except 5 retained files |
| Native ELF (not Kanso's modified ELF) | Standard Linux dynamic linker; no runtime_loader |
| x86-64 only (ARM64 deferred) | ARM64 requires AILang compiler backend — deferred to post-v1 |
| No Kanso kernel compatibility layer | Direct replacement, not emulation |
| AOS Init (not systemd, not OpenRC) | AILang PID 1 + PG-driven ServiceDaemon; 5 gaps to close |
| Ports / IPC | Message bytes: eventfd + epoll + shared ring first, io_uring later. Unix domain sockets only for connection setup, discovery, and SCM_RIGHTS |
| Areas | memfd_create + mmap, fd passed with SCM_RIGHTS. Not shm_open |
| Semaphores | futex (FUTEX_WAIT / FUTEX_WAKE / FUTEX_WAIT_BITSET). Not pthread_mutex + condvar. BLocker (TX-003) may stay pthread_mutex. MultiLocker (TX-011, GFX-007) may stay pthread_rwlock |
| Threads | pthread_create with a futex start gate. Never raw clone3 |
| Teams | posix_spawn or fork, then pidfd_open, pidfd_send_signal, waitid(P_PIDFD) |
| CMake replaces Jam | 1,342 Jam files deleted; CMake for all C++ builds |
| xattr replaces typed attributes | Linux extended attributes on ext4; sidecar fallback for >4KB |
| inotify replaces node monitoring | watch_node reimplemented over inotify; graceful degradation on watch limits |

---

## Milestones

Status is `done`, `in progress`, or `—`. Finished rows stay in the table.


### M0 — Bootstrap (6 tasks, 7 person-days)

**Gate:** Kanso source tree exists, CMake builds retained kits, Buildroot produces x86-64 rootfs.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| BUILD-001 | build | 1d | — | done | Git repo with retained files, no deleted files |
| BUILD-002 | build | 3d | BUILD-001 | done | done. Static libkanso_*.a for support 27, app 36, storage 39, interface 116, media 61, locale 27, translation 5 (311). textencoding is headers only; sniffer headers sit in storage; mime, shared, libnetapi, and tracker have no .cpp on main. Shared libraries are later. |
| BUILD-006 | build | 1d | — | — | Buildroot rootfs with glibc, PG, OpenSSH |
| BUILD-010 | build | 0.5d | BUILD-001 | — | No Jamfile/.jam/.rdef/.ld in tree |
| TX-018 | transform | 1d | — | — | Kernel add-on source removed |
| TX-019 | transform | 0.5d | — | — | tools/fs_shell deleted |

**Completion criteria:** `cmake --build` succeeds on retained source with zero Kanso kernel header includes. Buildroot image boots in QEMU (Linux only, no Kanso userland yet).

---

### M1 — libroot Replacement (7 tasks, 11 person-days)

**Gate:** libroot deleted, compat headers in place, first native executable runs.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| RT-001 | runtime | 1d | BUILD-001 | — | All POSIX symbols resolve via glibc |
| RT-002 | runtime | 1d | RT-001 | — | No _kern_* references in retained libroot |
| RT-003 | runtime | 1d | RT-001 | — | Only os/ direct files and retain list remain |
| RT-004 | runtime | 3d | — | done | done. types_test passes: int8..int64 and unsigned forms, status_t 4, bigtime_t and nanotime_t 8, addr_t == sizeof(void*), phys_addr_t 8, the five ids are 4, B_PRId64 round trip, B_KANSO_64_BIT and __KANSO_ARCH_64_BIT == 1, off_t 8, dev_t 4, ino_t 8. |
| RT-013 | runtime | 2d | RT-004 | done | done (02bb38a). POSIX-equivalent B_* are -errno, E* stay glibc, call sites return B_FROM_POSIX_ERROR(errno). errors_test passes. |
| RT-014 | runtime | 1d | RT-013 | — | Kanso strerror(status_t) names -errno codes and Kanso-only codes. Call sites stop passing status_t to glibc strerror. |
| BUILD-004 | build | 2d | RT-004 | — | Binary runs on Linux; ldd shows only glibc deps |

**Completion criteria:** A test program that creates a BString, acquires a BLocker, and calls find_directory compiles, links against glibc, and runs on the Buildroot rootfs. Zero _kern_* symbols in the link.

---

### M2 — Core Primitives (20 tasks, 67 person-days)

**Gate:** Semaphores are futex, threads are pthread_create (never clone3), teams are pidfd, add-ons are dlopen, time is clock_gettime, attributes are xattr.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| RT-005 | runtime | 1d | RT-004 | — | system_time() returns monotonic microseconds |
| RT-006 | runtime | 3d | RT-004 | — | load_add_on + get_image_symbol work via dlopen |
| RT-007 | runtime | 2d | RT-004 | — | get_system_info correct CPU count and memory |
| RT-008 | runtime | 1d | RT-004 | — | debugger() raises SIGTRAP |
| RT-009 | runtime | 3d | RT-004 | — | find_directory maps to XDG dirs |
| RT-011 | runtime | 2d | RT-004 | — | fs_open_query returns B_UNSUPPORTED; statfs works |
| TX-002 | transform | 2d | RT-004 | — | 341+298 files sed-replaced; compile succeeds |
| TX-003 | transform | 5d | RT-004, RT-002 | — | BLocker stays on pthread_mutex on purpose. BAutolock is RAII. Not a raw futex. 269 files compile. |
| TX-004 | transform | 3d | RT-004, RT-002 | — | 46 create_sem(1) files use a futex (FUTEX_WAIT / FUTEX_WAKE), not pthread_mutex. BLocker remains TX-003. |
| TX-005 | transform | 5d | RT-004, RT-002 | — | sem(0) sites use FUTEX_WAIT / FUTEX_WAKE, not pthread_cond. |
| TX-006 | transform | 10d | TX-005 | — | acquire_sem_etc uses FUTEX_WAIT_BITSET with an absolute CLOCK_MONOTONIC deadline. Not pthread_cond_timedwait. |
| TX-007 | transform | 5d | RT-004, RT-002 | — | pthread_create plus a futex start gate. Never raw clone3. 160 files compile. |
| TX-009 | transform | 3d | RT-004 | — | All dlopen replacements compile |
| TX-011 | transform | 2d | RT-004, RT-002 | — | MultiLocker stays pthread_rwlock. Other counting sems use futex, not POSIX sem_t. |
| TX-012 | transform | 4d | TX-004, TX-005 | — | Mixed files split into futex semaphores, pthread_mutex (BLocker), and pthread_rwlock (MultiLocker). |
| TX-016 | transform | 5d | RT-004 | — | POSIX-equivalent _kern_ calls replaced |
| TX-021 | transform | 5d | RT-004 | — | Rule test suite with before/after cases |
| GFX-007 | graphics | 1d | RT-002 | — | MultiLocker uses pthread_rwlock on purpose. Stress test passes. |
| GFX-009 | graphics | 2d | RT-001, RT-002 | — | Interface kit semaphores become futex. snooze becomes clock_nanosleep. BLocker stays pthread_mutex. |
| FS-001 | filesystem | 3d | RT-001, RT-004 | — | ReadAttr/WriteAttr round-trip on ext4 via xattr |

**Completion criteria:** All retained C++ source compiles with zero Kanso semaphore, thread, or add-on API calls. The transformation rule test suite passes. `fs_attr` tests pass on ext4.

**Risk:** TX-005/TX-006 (futex semaphores, including FUTEX_WAIT_BITSET deadlines) are not purely mechanical. The benaphore counter still needs review. BLocker stays pthread_mutex.

---

### M3 — IPC Foundation (4 tasks, 18 person-days)

**Gate:** BLooper, BMessage, and BMessenger move message bytes on eventfd + a shared ring. Unix sockets are only for connection setup and discovery. This is the most critical milestone.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| IPC-001 | ipc | 8d | RT-001 | — | BLooper waits on eventfd and reads a shared ring. PostMessage enqueues and writes the eventfd. The Unix socket only connects the peer and passes the ring fd. io_uring is later. |
| IPC-002 | ipc | 4d | IPC-001 | — | SendMessage and SendReply use rings + eventfds, not a socketpair. Payloads over 40KB pass a memfd. |
| IPC-003 | ipc | 3d | IPC-001 | — | BMessenger names a remote team and a discovery path. SendMessage moves bytes on the ring, not on the socket. |
| IPC-005 | ipc | 3d | IPC-003 | — | Discovery by socket path under /run/kanso/. Message bytes stay on the ring. |

**Completion criteria:** A two-process test exchanges BMessages on the shared ring. SendReply works. BRoster discovers the registrar on its Unix socket. Run Kanso's BLooper unit tests if they exist.

**Risk (HIGH):** IPC-001 (eventfd + ring BLooper) is on the critical path for M3–M7. Subtle bugs (ordering, lock contention, reply deadlocks) will cascade. Build a standalone test harness before integrating.

---

### M4 — Shared Memory (3 tasks, 16 person-days)

**Gate:** Area APIs replaced with memfd_create + mmap. app_server and media kit shared buffers work. Not shm_open.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| TX-015 | transform | 10d | RT-003 | — | create_area is memfd_create + mmap. clone_area receives the fd via SCM_RIGHTS. Not shm_open. |
| GFX-003 | graphics | 4d | RT-003, IPC-003 | — | ClientMemoryAllocator uses memfd_create + mmap, not shm_open. Client receives the fd via SCM_RIGHTS. |
| GFX-010 | graphics | 2d | GFX-003, IPC-003 | — | BBitmap mmaps a memfd received via SCM_RIGHTS. Not shm_open. Bits() is valid. |

**Completion criteria:** A client process creates a BBitmap, renders to it, and the app_server reads the shared buffer. No area_* or clone_area calls remain.

---

### M5 — System Services (11 tasks, 50.5 person-days)

**Gate:** System servers (app_server, registrar) initialize via socket IPC. Node monitoring works. Service discovery operational.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| RT-012 | runtime | 2d | RT-004, INIT-003 | — | BLaunchRoster retrieves service info |
| TX-014 | transform | 15d | IPC-001, IPC-004 | — | Direct port users move bytes on eventfd + a shared ring. Sockets only for setup, discovery, and SCM_RIGHTS. |
| TX-022 | transform | 3d | IPC-001, TX-010 | — | wait_for_objects is epoll_create1 + eventfd. Sem and port waits are eventfds, not sockets. |
| IPC-004 | ipc | 2d | IPC-001 | — | LinkSender/LinkReceiver move protocol bytes on the ring. connect() to /run/kanso/app_server.sock is setup only. |
| IPC-006 | ipc | 5d | IPC-004 | — | Listening socket accepts clients. Per-client bytes use eventfd + ring. No port APIs. |
| GFX-005 | graphics | 2d | IPC-003, IPC-001 | — | AppServer init without BApplication |
| GFX-006 | graphics | 4d | IPC-003 | — | MessageLooper uses epoll on eventfds and reads the ring, not a socket byte stream. |
| INIT-010 | init | 0.5d | INIT-001 | — | Well-known socket paths for discovery |
| INIT-013 | init | 3d | INIT-010, IPC-003 | — | BLaunchRoster consumers use socket discovery |
| FS-003 | filesystem | 10d | IPC-001, RT-003 | — | Tracker real-time directory updates via inotify |
| FS-004 | filesystem | 4d | RT-001 | — | BVolumeRoster enumerates mounts; BVolume correct |

**Completion criteria:** app_server starts, accepts connections on its discovery socket, and exchanges messages on the ring. BRoster can find it. Node monitoring delivers B_ENTRY_CREATED when a file is touched. Zero port API calls in system server startup.

**Risk:** TX-014 (direct port consumers, 15d) has more files than initially estimated (76 actual vs 46 claimed). Create a complete per-file audit before starting.

---

### M6 — Display + Input (9 tasks, 20 person-days)

**Gate:** Framebuffer output and keyboard/mouse input work on QEMU. First pixels on screen.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| IPC-011 | ipc | 2d | IPC-004 | — | Port wakeup becomes eventfd. app_server traffic uses the ring. InputServer ownership is not decided here. |
| GFX-001 | graphics | 2d | BUILD-001 | in progress | In progress: kanso_hw FBDevice and kanso-fbtest. Not done: LinuxFBHWInterface and a solid color fill on QEMU. Do not assume BGRA. |
| GFX-002 | graphics | 3d | — | in progress | In progress: kanso_hw evdev and kanso-evtest. Not done: keyboard and mouse through app_server on QEMU. |
| GFX-004 | graphics | 1d | GFX-001 | — | ScreenManager creates LinuxFBHWInterface, the app_server class. kanso_hw is the bring-up library, not this class. |
| GFX-008 | graphics | 2d | GFX-002 | — | app_server reads input directly |
| GFX-011 | graphics | 1d | GFX-001, GFX-004 | — | Kanso-specific HW backends deleted |
| GFX-013 | graphics | 1d | — | — | Overlay support deleted |
| FS-002 | filesystem | 2d | FS-001 | — | Large attributes via sidecar files |
| FS-005 | filesystem | 6d | FS-001, FS-004 | — | BMimeType via shared-mime-info; Tracker icons |

**Completion criteria:** Boot Kanso QEMU image. app_server renders to /dev/fb0. Keyboard and mouse events reach Desktop::EventDispatcher. AGG rendering pipeline produces visible output. This is the first "see something on screen" milestone.

---

### M7 — Desktop Shell (4 tasks, 7 person-days)

**Gate:** The tracker kit compiles (BUILD-011) before registrar and Tracker work. User can browse directories.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| BUILD-011 | build | 2d | BUILD-002 | — | libkanso_tracker.a builds from the tracker kit (libtracker, 74 files). M7 does not start until this compiles. Sources are not on main yet. |
| IPC-007 | ipc | 3d | IPC-003, IPC-005, BUILD-011 | — | Registrar is discovered at /run/kanso/registrar.sock. The 97 protocol codes travel the ring. |
| IPC-010 | ipc | 1d | IPC-002, BUILD-011 | — | load_image errors come back on a pipe. The team is a pidfd. Not the BMessage data path. |
| FS-006 | filesystem | 1d | BUILD-011 | — | BQuery stubbed; Tracker launches without crash |

**Completion criteria:** Kanso boots to a desktop with Tracker visible. User can navigate directories, see file icons (via BMimeType), and open files. Find menu shows "disabled" message. No crashes on query-dependent code paths.

---

### M8 — Advanced Transforms (6 tasks, 22.5 person-days)

**Gate:** All remaining Kanso-specific API calls replaced. Package filesystem deleted.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| TX-008 | transform | 5d | TX-007 | — | suspend_thread parks at a safe point on a futex. No per-thread SIGSTOP. |
| TX-010 | transform | 3d | RT-004 | — | posix_spawn or fork+exec, then pidfd_open, pidfd_send_signal, and waitid(P_PIDFD). |
| TX-017 | transform | 10d | TX-015, TX-014, FS-001 | — | All Kanso-specific _kern_ calls replaced |
| TX-020 | transform | 2d | TX-002, TX-003, TX-007, TX-009 | — | Compat typedefs removed; headers deleted |
| IPC-008 | ipc | 0.5d | — | — | Debug port consumers deleted |
| FS-008 | filesystem | 2d | — | — | Package filesystem infrastructure deleted |

**Completion criteria:** `grep -r '_kern_\|create_sem\|create_port\|create_area\|spawn_thread\|load_image' src/` returns zero hits in the Kanso source tree (excluding test fixtures). Compat headers deleted.

---

### M9 — Init + Build (11 tasks, 16.5 person-days)

**Gate:** AOS Init forked for Kanso with all 5 gaps closed. Bootable image pipeline works.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| INIT-001 | init | 1d | — | — | Kanso init sources forked from AOS |
| INIT-002 | init | 1d | INIT-001 | — | Syscall numbers arch-conditional |
| INIT-003 | init | 2d | INIT-001 | — | depends_on column wired in ServiceDaemon |
| INIT-004 | init | 1d | INIT-001 | — | run_as column enforced |
| INIT-005 | init | 1d | INIT-001 | — | env_vars passed to service processes |
| INIT-006 | init | 3d | INIT-003 | — | Readiness notification protocol |
| INIT-007 | init | 2d | INIT-001 | — | Graceful shutdown in reverse dependency order |
| INIT-009 | init | 1d | INIT-001, INIT-003, BUILD-001 | — | System services defined in PG table |
| INIT-012 | init | 0.5d | INIT-009 | — | Kanso launch_daemon deleted |
| BUILD-005 | build | 2d | BUILD-002, INIT-001 | — | build_image.sh produces bootable QEMU image |
| BUILD-009 | build | 2d | BUILD-005 | — | CI: clean checkout -> bootable image, fail on error |

**Completion criteria:** `build_image.sh` produces a Kanso image that boots with AOS Init as PID 1, starts PostgreSQL, populates the services table, and launches app_server + registrar + Tracker via ServiceDaemon. Services respect dependency ordering and restart policies.

---

### M10 — Advanced Features (6 tasks, 35 person-days)

**Gate:** Media kit, DRM/KMS, query engine, and advanced service management.

| Task | Agent | Effort | Depends On | Status | Acceptance |
|------|--------|--------|------------|--------|------------|
| IPC-009 | ipc | 8d | IPC-001 | — | Media bytes use eventfd + shared ring, or PipeWire/ALSA. Not a Unix socket stream. Defer past M6. io_uring later. |
| GFX-012 | graphics | 8d | GFX-001 | — | Later, after fbdev: DRM/KMS on /dev/dri/card0 for modes, page flip/vsync, multi-monitor, and a hardware cursor, behind the same HWInterface. |
| TX-023 | transform | 2d | libnetapi compile (not started; kits/network is empty) | — | Review sockaddr_dl to sockaddr_ll and ifreq/ioctl differences. Written call-site list. Placed in M10 because the first desktop does not need libnetapi. |
| INIT-008 | init | 1d | INIT-001 | — | Conditional launch on file/setting |
| INIT-014 | init | 1d | INIT-001 | — | Exponential backoff for restarts |
| FS-007 | filesystem | 15d | FS-001, FS-003 | — | BQuery + live queries via SQLite/PG |

**Completion criteria:** Video plays through the media kit. DRM/KMS renders with page flipping on QEMU virtio-gpu. BQuery finds files by attribute. Tracker Find panel works.

---

### M11 — ARM64 *(DEFERRED — out of scope for v1)*

> **Status:** All 4 ARM64 tasks (39 person-days) are deferred. The AILang ARM64 code generation backend (BUILD-008, 30d) is a project-sized effort that has not started. ARM64 work will begin after x86-64 Kanso reaches M10.
>
> **Deferred tasks:** BUILD-008 (AILang ARM64 backend, 30d), BUILD-007 (ARM64 Buildroot, 2d), INIT-011 (ARM64 syscall table, 5d), GFX-014 (ARM64 input adaptation, 2d).
>
> **Prerequisite for resuming:** AILang compiler must have a working ARM64 emit backend with register allocator, instruction selector, and ABI implementation. INIT-002 (arch-conditional syscall FixedPool) prepares the init code for this in M9 but does not itself require ARM64.

---

## Critical Path

The longest dependency chain determines minimum project duration: **~52 days** assuming sequential execution on the critical path.

```
BUILD-001 (1d) -> RT-001 (1d) -> IPC-001 (8d) -> IPC-003 (3d) -> GFX-003 (4d)
  -> GFX-010 (2d) -> ... -> TX-017 (10d) -> ...
```

Key bottleneck: **IPC-001 (eventfd + shared-ring BLooper)** blocks 7 milestones. Its actual completion time calibrates all downstream estimates. Prioritize it as the first deep implementation.

---

## Agent Assignments

| Agent | Tasks | Effort | Primary Milestones |
|-------|-------|--------|--------------------|
| **runtime-libc** | 13 | 23d | M1, M2 |
| **source-transform** | 21 | 100.5d | M2, M5, M8 (heaviest workload) |
| **messaging-ipc** | 11 | 39.5d | M3, M5, M7 |
| **graphics-input** | 13 | 33d | M2, M4, M6 |
| **init-services** | 13 | 18d | M9, M5 |
| **filesystem-storage** | 8 | 43d | M2, M5, M6, M10 |
| **build-deployment** | 8 | 13.5d | M0, M7, M9 |

---

## Risk Register

| # | Risk | Severity | Tasks | Mitigation |
|---|------|----------|-------|------------|
| R1 | ~~ARM64 AILang compiler~~ | DEFERRED | BUILD-008, INIT-011, BUILD-007, GFX-014 | Entire M11 deferred to post-v1. Not in scope. |
| R2 | BLooper eventfd + ring replacement on critical path | HIGH | IPC-001 | Standalone test harness before integration. Run Kanso's BLooper tests. |
| R3 | Port consumer count underestimated (76 actual) | MEDIUM | TX-014, IPC-006 | Complete per-file port audit with disposition before starting IPC work. |
| R4 | Semaphore-to-futex not purely mechanical | MEDIUM | TX-005, TX-006, TX-012 | BLocker stays pthread_mutex. Direct create_sem becomes futex. acquire_sem_etc uses FUTEX_WAIT_BITSET. |
| R5 | PG dependency blocks service startup | MEDIUM | INIT-003, INIT-006 | static_services in boot config for pre-PG services. |
| R6 | Total effort underestimated (270.5d assumes no rework) | MEDIUM | All | IPC stack (M3) calibrates downstream. Budget 1.5x for IPC and futex semaphore work. |

---

## Source Disposition Summary

| Category | Files | Action |
|----------|-------|--------|
| Clean (no kernel deps) | 8,743 | Retain as-is |
| Delete (kernel/build/package) | 1,412 | Remove from Kanso tree |
| Automated transform | 7 | Sed/awk rule-based replacement |
| Manual rewrite | 22 | Per-file analysis required |
| libroot delete | 1,350 | Replaced by glibc |
| libroot replace | 13 | New Linux-native implementation |
| libroot retain | 5 | os/support/*, BLocker.cpp, BString internals |

---

## How to Use This Plan

1. **Implementation agents** should read this document first, then consult `TASK_GRAPH.json` for the precise dependency graph and `TRANSFORMATION_RULES.json` for automated rewrite patterns.
2. **Before starting any task**, verify its prerequisites are marked complete.
3. **Before modifying any file**, check `DELETE_MANIFEST.json` — if the file is listed there, don't transform it, just delete it.
4. **For transform tasks**, apply rules from `TRANSFORMATION_RULES.json` first, then handle manual cases.
5. **After completing a task**, verify its acceptance criteria, then check if it unblocks downstream tasks.
6. **Report risks** if actual effort exceeds estimate by >50% — the downstream schedule needs recalibration.

---

## File Index

| File | Contents |
|------|----------|
| `MASTER_PLAN.md` | This document |
| `TASK_GRAPH.json` | Tasks with effort, prereqs, acceptance, file lists (includes RT-014, BUILD-011, TX-023) |
| `DEPENDENCY_GRAPH.json` | 95 nodes, 116 edges |
| `DELETE_MANIFEST.json` | 1,412 files to remove |
| `TRANSFORM_MANIFEST.json` | Files requiring automated transformation |
| `MANUAL_WORK_MANIFEST.json` | Files requiring manual rewrite |
| `TRANSFORMATION_RULES.json` | 25 automated rewrite rules |
| `agents/agent1_runtime.json` | Runtime/libc agent investigation |
| `agents/agent2_transform.json` | Source transform agent investigation |
| `agents/agent3_ipc.json` | IPC agent investigation |
| `agents/agent4_graphics.json` | Graphics/input agent investigation |
| `agents/agent5_init.json` | Init/services agent investigation |
| `agents/agent6_filesystem.json` | Filesystem agent investigation |
| `agents/agent7_build.json` | Build/deployment agent investigation |
| `agents/agent8_verification.json` | Cross-agent verification and corrections |
