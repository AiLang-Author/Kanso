# Renku OS — Agent Guide

## What is this

Renku OS is a Linux-native operating system with Haiku's userland UX.
We keep Haiku's application framework (kits, servers, apps) but replace
every kernel-level primitive with Linux/POSIX equivalents. The kernel is
unmodified Linux. The libc is glibc. Binaries are standard ELF x86-64.

## Repository layout

```
src/
  haiku-upstream/   # READ-ONLY git submodule — Haiku source reference
  linux-upstream/   # READ-ONLY git submodule — Linux kernel headers reference
  renku/            # ALL new/ported code goes here
    kits/           # Ported Haiku kits (app, interface, storage, support, etc.)
    servers/        # Ported system servers (app_server, registrar, input_server)
    apps/           # Ported apps (Tracker, Deskbar, Terminal)
    libs/           # Shared libraries (librenku, compat headers)
    init/           # AOS Init (AILang PID 1 + ServiceDaemon)
    tools/          # Build tools, test harnesses
docs/
  plan/             # MASTER_PLAN.md, task graph, agent JSONs, manifests
  analysis/         # Haiku dependency analysis reports
  bridge-archive/   # Historical docs from the prototype phase
scripts/            # Build automation, CI helpers
config/             # Buildroot defconfig, CMake toolchain files
```

## Rules

### Never modify the submodules
`src/haiku-upstream/` and `src/linux-upstream/` are read-only references.
Never commit changes inside them. Read from them, write to `src/renku/`.

### Fixed architectural decisions — do not revisit
- Linux kernel, not Haiku kernel
- glibc, not musl, not libroot
- Native ELF, standard dynamic linker
- x86-64 only (ARM64 is deferred, out of scope)
- Linux syscalls for the performance spine (see below), glibc for everything else
- CMake replaces Jam (all Jamfiles deleted)
- xattr replaces typed filesystem attributes
- inotify replaces node monitoring
- AOS Init (AILang PID 1) — not systemd, not OpenRC

### Linux syscall strategy — prefer direct syscalls over POSIX wrappers

Use Linux syscalls directly for the performance-critical substrate.
Use glibc normally for file I/O, networking, strings, math — no need to go raw there.

The goal is not to emulate Haiku's kernel API. It is to map each Haiku
primitive to the best Linux mechanism, which is often a syscall that has
no POSIX wrapper.

| Haiku primitive | Linux replacement | Why not POSIX |
|-----------------|-------------------|---------------|
| Ports (IPC) | `io_uring` SQ/CQ or `eventfd` + `epoll` | Socket sendmsg/recvmsg adds copies and context switches; io_uring batches submissions |
| Semaphores | `futex` (FUTEX_WAIT/WAKE/WAIT_BITSET) | pthread mutex+condvar is two kernel objects and can't do timed acquire with the same semantics |
| Areas (shared mem) | `memfd_create` + `mmap` + `process_vm_readv` | shm_open needs a filesystem path and cleanup; memfd is anonymous and fd-passable via SCM_RIGHTS |
| Threads | `clone3` | Full control over flags (CLONE_VM, CLONE_FILES, stack); can emulate Haiku's start-suspended |
| Teams | `pidfd_open` + `pidfd_send_signal` | Raceless process management; no PID reuse bugs |
| wait_for_objects | `epoll_create1` + `eventfd` | Maps almost 1:1 to Haiku's wait model |
| Time | `clock_gettime` (vDSO, no syscall) | This one IS the POSIX call — it's already optimal |
| Sleep | `clock_nanosleep` | Same — POSIX is fine here |
| Node monitoring | `inotify_init1` + `inotify_add_watch` | Direct replacement, well-supported |
| Filesystem attrs | `fsetxattr` / `fgetxattr` / `flistxattr` | Direct replacement for Haiku's typed attributes |

Stubs in `OS.h` and `syscalls.h` become a thin translation layer to the
appropriate Linux syscall, not a recreation of Haiku's kernel semantics.
See `docs/plan/STUB_AUDIT.md` for the full mapping.

### Display and input — app_server owns the glass
app_server opens `/dev/dri/card0`, becomes DRM master, and drives KMS
itself. No X11, no Wayland compositor, no display daemon.
- Output: KMS connector/CRTC/mode setup, dumb buffers (`DRM_IOCTL_MODE_CREATE_DUMB`
  + `drmModeAddFB2`), double buffering with page flip
- Cursor: DRM cursor plane
- Input: raw evdev `/dev/input/event*` (rescan for hotplug), no udev/libinput daemon

Reference: the AILang OS display server (`~/Ailang-Self-Hosting-`, built as
`display.x`) already runs on real hardware with **fbdev + evdev**:
`Librarys/Display/System/Library.SysDisplay.ailang` mmaps `/dev/fb0` and uses
the kernel's boot mode. The input loop (`DInputDiscover`, `Evdev_Poll`) is in
`dev/compiler-regression/test_main.ailang`. It does **not** use DRM/KMS yet;
AOS has that as ranked item 3 in `~/Ailang-OS/docs/aos/DEVICE_INTERFACES.md`.
Use AOS for the evdev and framebuffer-blit pattern. The KMS layer is new work.
Bring-up order: fbdev first so we see pixels, then KMS.

### How to pick up a task
1. Read `docs/plan/MASTER_PLAN.md` for the milestone and task table
2. Check the task's prerequisites — don't start until they're done
3. Read the agent JSON in `docs/plan/agents/` for full task details
4. Read the relevant Haiku source in `src/haiku-upstream/`
5. Write your replacement in the matching path under `src/renku/`
6. Verify against the task's acceptance criteria before marking done

### Code conventions
- C++17 for all kit/server/app code
- Linux syscalls for the substrate, glibc for everything else
- `#include` paths: `<renku/kits/app/BLooper.h>` not Haiku-style `<app/Looper.h>`
- Use glibc headers directly — no libroot shims
- Error codes: map Haiku status_t to errno where needed; see RT-013
- Threading: `clone3` for creation, futex for synchronization
- IPC: `io_uring` or `eventfd`+`epoll`; no port_id anywhere
- Shared memory: `memfd_create` + `mmap`; no area_id anywhere
- Semaphores: `futex` directly; no Haiku sem API anywhere

### Build system
CMake 3.20+. The top-level CMakeLists.txt defines the project.
Each kit/server/app has its own CMakeLists.txt under `src/renku/`.
Build with:
```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

### Testing
Write tests alongside the code. Test files go next to the source:
`src/renku/kits/app/tests/BLooperTest.cpp`. Use Google Test.
Run tests with `ctest --test-dir build`.

### Commit style
Short imperative subject line. Reference the task ID:
```
IPC-001: implement socket-based BLooper message dispatch
```

## Agent roles

| Agent | Scope |
|-------|-------|
| runtime | libroot replacement, POSIX compat headers, type defs |
| transform | Mechanical API replacements (sed, AST transforms) |
| ipc | BLooper/BMessage/BMessenger socket implementation |
| graphics | app_server, framebuffer, input, Interface Kit |
| init | AOS Init, ServiceDaemon, launch infrastructure |
| filesystem | xattr, inotify, MIME, BVolume, BQuery |
| build | CMake, Buildroot, packaging, CI |

## Critical path

IPC-001 (socket-based BLooper) is the single biggest bottleneck —
it blocks 7 milestones. Prioritize it above all else.

## Key files for reference

- `docs/plan/MASTER_PLAN.md` — full plan with all 84 tasks
- `docs/plan/TASK_GRAPH.json` — machine-readable task graph
- `docs/plan/DEPENDENCY_GRAPH.json` — dependency edges
- `docs/plan/agents/agent*_*.json` — per-agent task details
