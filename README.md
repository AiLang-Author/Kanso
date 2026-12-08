# Renku OS

A Linux-native operating system with Haiku's userland UX. Renku keeps Haiku's application framework—kits, servers, and apps—while replacing kernel-level primitives with Linux/POSIX equivalents. The kernel is unmodified Linux, libc is glibc, and applications are standard x86-64 ELF binaries.

## Project status

**Renku now boots.** Work is moving quickly, and the repository is an evolving snapshot of the current implementation rather than a complete description of everything in active development.

Current work is focused on media integration: bringing ALSA and PipeWire together with Haiku's Media Kit in a direct, maintainable way. The goal is to keep abstractions to a minimum and avoid unnecessary code and long-term maintenance burden. More work is expected to land in the tree soon.

## Architecture

- **Kernel:** unmodified Linux
- **Libc:** glibc
- **Binary format:** native ELF
- **Target:** x86-64 (ARM64 deferred)
- **Build system:** CMake

Renku maps Haiku's kernel-level primitives to Linux mechanisms rather than recreating Haiku's kernel API:

| Haiku primitive | Renku/Linux mechanism |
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

Linux syscalls are used directly where they are the right fit for the performance-critical substrate; glibc is used normally for general-purpose file I/O, networking, and other standard library functions. Threads are created through glibc, not raw `clone3`.

## Repository layout

```
src/
  haiku-upstream/   # Read-only Haiku source reference submodule
  linux-upstream/   # Read-only Linux kernel headers reference submodule
  renku/            # New and ported Renku code
    kits/           # Ported Haiku kits
    servers/        # System servers
    apps/           # Applications
    libs/           # Shared libraries and compatibility headers
    init/           # AOS Init and ServiceDaemon
    tools/          # Build tools and test harnesses
docs/
  plan/             # Master plan, task graph, manifests, and agent plans
  analysis/          # Haiku dependency analysis
  bridge-archive/   # Historical prototype documentation
scripts/            # Build automation and CI helpers
config/             # Build and toolchain configuration
```

The upstream submodules are read-only references. New and ported code belongs in `src/renku/`.

## Project documentation

The planning documents provide migration context and task tracking; because implementation is moving quickly, check the source tree for the latest project state.

- [Master plan](docs/plan/MASTER_PLAN.md)
- [Stub audit and Linux mappings](docs/plan/STUB_AUDIT.md)

## License

TBD
