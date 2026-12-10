# Kanso OS

Kanso is a Linux-native operating system. It keeps the Haiku application kits and stays out of the way. The kernel is unmodified Linux, libc is glibc, and applications are standard x86-64 ELF binaries.

Kanso is based on Haiku, but it is not the official distribution from the Haiku Project. https://haiku-os.org

## Project status

**Kanso boots.** Development is moving quickly, and the repository is an evolving snapshot of the implementation rather than a complete description of everything in progress.

Current work focuses on media integration: connecting ALSA and PipeWire with Haiku's Media Kit using direct, maintainable mappings. The goal is to keep abstractions minimal and avoid unnecessary code and maintenance burden. More work is landing in the tree soon.

## Architecture

- **Kernel:** unmodified Linux
- **Libc:** glibc
- **Binary format:** native ELF
- **Target:** x86-64 (ARM64 deferred)
- **Build system:** CMake

Kanso maps those kernel-level primitives to Linux mechanisms rather than recreating the Haiku kernel API:

| Haiku primitive | Kanso mechanism |
|---|---|
| Ports (IPC) | `io_uring` or `eventfd` + `epoll` |
| Semaphores | Linux futexes |
| Areas (shared memory) | `memfd_create` + `mmap` |
| Threads | glibc `pthread_create`, with Linux syscalls around thread management |
| Teams (processes) | `posix_spawn`/`fork` and pidfds |
| Object waiting | `epoll` + `eventfd` |
| Node monitoring | `inotify` |
| Filesystem attributes | extended attributes (`xattr`) |
| Display and input bring-up | fbdev and evdev, owned by `app_server` and `input_server` |

Linux syscalls are used directly where they provide the best fit for the performance-critical substrate. glibc is used for general-purpose file I/O, networking, and standard library operations. Threads are created through glibc, not raw `clone3`.

## Repository layout

```
src/
  haiku-upstream/   # Read-only Haiku source reference submodule
  linux-upstream/   # Read-only Linux kernel headers reference submodule
  renku/            # All new and ported Renku code
    kits/           # Ported Haiku kits
    servers/        # System servers
    apps/           # Applications
    libs/           # Shared libraries and compatibility headers
    init/           # AOS Init and ServiceDaemon
    tools/          # Build tools and test harnesses
docs/
  plan/             # Master plan, task graph, manifests, and agent plans
  analysis/         # Haiku dependency analysis reports
  bridge-archive/   # Historical documentation from the prototype phase
scripts/            # Build automation and CI helpers
config/             # Buildroot, CMake, and toolchain configuration
```

The upstream submodules are read-only references. New and ported code belongs in `src/renku/`.

## Planning and migration documentation

The `docs/` tree contains the project's planning and migration material, including dependency analysis and implementation task tracking:

- [Master plan](docs/plan/MASTER_PLAN.md)
- [Stub audit and Linux mappings](docs/plan/STUB_AUDIT.md)
- [Planning manifests](docs/plan/)
- [Haiku dependency analysis](docs/analysis/)
- [Historical bridge archive](docs/bridge-archive/)

Because implementation is moving quickly, check the source tree and these documents together for the latest project state.

## License

TBD
