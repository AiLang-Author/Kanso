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
- Unix domain sockets replace Haiku ports
- POSIX shm_open/mmap + SCM_RIGHTS replace areas
- pthreads replace Haiku threading primitives
- CMake replaces Jam (all Jamfiles deleted)
- xattr replaces typed filesystem attributes
- inotify replaces node monitoring
- AOS Init (AILang PID 1) — not systemd, not OpenRC

### How to pick up a task
1. Read `docs/plan/MASTER_PLAN.md` for the milestone and task table
2. Check the task's prerequisites — don't start until they're done
3. Read the agent JSON in `docs/plan/agents/` for full task details
4. Read the relevant Haiku source in `src/haiku-upstream/`
5. Write your replacement in the matching path under `src/renku/`
6. Verify against the task's acceptance criteria before marking done

### Code conventions
- C++17 for all kit/server/app code
- POSIX.1-2017 for all system interfaces
- `#include` paths: `<renku/kits/app/BLooper.h>` not Haiku-style `<app/Looper.h>`
- Use glibc headers directly — no libroot shims
- Error codes: map Haiku status_t to errno where needed; see RT-013
- Threading: pthreads only; no Haiku semaphore or thread APIs
- IPC: Unix domain sockets (SOCK_STREAM); no port_id anywhere
- Shared memory: shm_open + mmap; no area_id anywhere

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
