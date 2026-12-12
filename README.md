<p align="center">
  <img src="docs/assets/kanso_os_icon.svg" alt="Kanso OS katana-Ø logo" width="220">
</p>

# Kanso OS

**No bullshit. No filler. All OS.**

**Kanso OS** (簡素 — simplicity by eliminating everything unnecessary) is a Linux-native operating system that keeps Haiku and BeOS application kits and stays out of the way. The unmodified Linux kernel is the hardware abstraction layer; everything above the syscall boundary is clean-room Haiku/BeOS and Increasingly Kanso code that clleans up improves and refines the work it is derived from. Linux provides drivers, scheduling, and memory management so Kanso won't spend no time rebuilding those parts.

Kanso does not carry the distro middleware pile above Linux. It has no systemd, no udev, no D-Bus system bus, no X11, no Wayland compositor, and no `/etc` config sprawl. Native C++17 kits retain the desktop behavior and application model of Kanso, while Linux mechanisms replace the primitives underneath.

- **Development is moving quickly.** Work on a capability-based multi-user system and a new, low-bloat package-management VFS is in final verification and edge-case testing, with changes landing over the next few days.

- **Performance replacement work continues.** Targeted work is replacing bloated system components to improve performance, reduce memory consumption, and make Kanso lighter, snappier, and less resource-intensive while shipping modern OS features.

- **Application expansion is under way.** Multiple ports underway at all time until the backlog is cleared.

- **Many Linux applications already run on Kanso**  while others are being ported through HaikuPorts forked to KansoPorts now or replaced and pruned when redundant.

- **MailHound is planned as the native mail** application, as a  Thunderbird port deleting the broken and unreliable Mail daemon. the native Haiklu mail application is a big maintenance burden , and it is not modern or capable of working with many services and does not support protocols like Oauth etc. 

- **Base Package install aims to be under 2gb, full driver load with firmware** no having to sudo for wifi, video audio drivers etc and includes a minimal set of useful applications with more growing through the repo rapidly over time. 

## Current Status

- Boots on real bare-metal hardware: AMD Phenom II plain x86-64 with a Radeon R9 290X.
- Post-POST boot completes in roughly 10 seconds.
- DRM/KMS owns desktop scanout; `fbdev` remains the bring-up fallback.
- `input_server` reads `evdev` directly; `app_server` owns the display glass.
- PipeWire and ALSA provide HDMI and jack-sense audio through `media_server`.
- PostgreSQL-backed VFS handles transactional metadata, attributes, and indexes.
- FireFox/Iceweasel runs Gecko with Kanso-native widget integration and streams HD YouTube over multiple processes.
- The live desktop footprint stays under 1 GB RAM: `app_server` is roughly 65 MB and the entire base OS plus desktop is roughly 250 MB.

## Architecture at a Glance

| Kanso primitive | Kanso/Linux mechanism |
|---|---|
| Ports (IPC) | `io_uring` submission/completion rings or `eventfd` + `epoll` |
| Semaphores | `futex` wait/wake and timed wait-bitset operations |
| Areas (shared memory) | `memfd_create` + `mmap`; `process_vm_*` where cross-process access is required |
| Threads | glibc `pthread_create` with futex start gates, `gettid`, `tgkill`, and `prctl(PR_SET_NAME)`; glibc—not `clone3`—creates threads |
| Teams / processes | `posix_spawn` or `fork` + `pidfd_open`, `pidfd_send_signal`, `waitid(P_PIDFD)` |
| `wait_for_objects` | `epoll_create1` + `eventfd` |
| Node monitoring | `inotify_init1` + `inotify_add_watch` |
| Filesystem attributes | `fsetxattr` / `fgetxattr` / `flistxattr`, heading toward PostgreSQL-backed VFS |
| Display / input | DRM/KMS + `libdrm`, `fbdev` fallback; direct `evdev` |
| Init / supervision | AOS Init: AILang PID 1 plus ServiceDaemon |
| Native desktop apps | Tracker, Deskbar, Terminal, `media_server`, and native Iceweasel |

Linux syscalls provide the performance-critical substrate. glibc handles normal file I/O, networking, strings, math, and threads. The goal is mapping Kanso primitives to the Linux mechanism that fits, not recreating Kanso's kernel API.

## The Zero-Parts Rule

Kanso deliberately does not ship:

- systemd or another legacy service supervisor
- udev or a userspace node-manager sprawl
- D-Bus as a system bus
- X11 or a Wayland compositor
- out-of-tree kernel modules or DKMS shims
- `libroot` or other compatibility shims around a non-native libc
- musl or Kanso kernel ABI emulation

## Repository Layout & Docs

```text
src/
  haiku-upstream/   # Read-only Haiku source reference
  linux-upstream/   # Read-only Linux kernel-header reference
  kanso/            # New and ported Kanso code (rename in progress)
    kits/           # Ported Kanso kits: app, interface, storage, support
    servers/        # app_server, registrar, input_server
    apps/           # Tracker, Deskbar, Terminal
    libs/           # libkanso and compatibility headers
    init/           # AOS Init: AILang PID 1 and ServiceDaemon
    tools/          # Build tools and test harnesses
docs/
  plan/             # Master plan, task graph, agent JSONs, manifests
  analysis/         # Kanso dependency analysis
  bridge-archive/   # Historical prototype documentation
  assets/           # Kanso branding assets
scripts/            # Build automation and CI helpers
config/             # Buildroot defconfig and CMake toolchain files
```

The two upstream directories are read-only submodules. All implementation work goes under `src/kanso/`. Public branding is Kanso OS.

- [Master plan](docs/plan/MASTER_PLAN.md)
- [Stub audit and Linux mapping](docs/plan/STUB_AUDIT.md)
- [Planning documents](docs/plan/)
- [Kanso dependency analysis](docs/analysis/)
- [Historical bridge archive](docs/bridge-archive/)
- [Official Haiku Project](https://haiku-os.org)

Kanso is based on Haiku and is not the official Haiku distribution. Copyright lines naming Haiku, Inc. remain; app signatures, `__HAIKU__`, `libbe`, and `user.haiku.*` compatibility prefixes remain part of the implementation contract.

## License

TBD
