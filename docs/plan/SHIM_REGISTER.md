# Shim register

Every compatibility shim in the tree, with the reason it exists and how it goes
away. `scripts/shim_audit.sh` finds shims mechanically and fails on any finding
whose file isn't listed here. The goal is zero shims. This file shrinks over time.

## What counts as a shim

| Kind | Example | Verdict |
|---|---|---|
| **Product**: Haiku public API implemented on Linux | `create_sem` on futex, `BMessenger` over sockets | Not a shim. That's Renku. |
| **Port**: Haiku code changed to call Linux directly | `_kern_read_stat` → `fstatat` at the call site | The goal |
| **Boundary conversion**: one named place where a Haiku format meets a Linux one (wire format, on-disk attribute encoding) | `fs/compat_types.h` | Allowed, if it lives in a `*compat*` file and is listed here |
| **Shim**: makes Linux look like Haiku/BSD so unchanged code compiles | shadowing `<dirent.h>`, redefining `SIOC*`, typedef'ing `dev_t`, `#ifdef __HAIKU__` dead bodies, fake success stubs | Must be listed here with an exit plan, then removed |

Never allowed, even temporarily: a header that **shadows a glibc or kernel
header** (same relative path, so `-I` order picks the struct layout); a
**redefinition of a number the kernel interprets** (ioctl requests, open flags,
errno, address families). Both compile cleanly and corrupt at runtime.

Renku does not define `__HAIKU__`. Code under `#ifdef __HAIKU__` assumes the
Haiku kernel. Each such guard is resolved by keeping exactly one path.

## Open shims

| ID | Where | What | Why it exists | Exit plan | Owner |
|---|---|---|---|---|---|
| S-01 | `src/renku/libs/include/renku/posix/sys/types.h` (via `flat/sys/types.h`) | Shadows `<sys/types.h>`; `dev_t` int32, `ino_t` int64 | Haiku's 32-bit `dev_t` | Delete; native glibc types; conversions in `fs/compat_types.h` | L5 (G4) |
| S-02 | `src/renku/libs/include/renku/posix/dirent.h` (via `flat/dirent.h`) | Shadows `<dirent.h>` with Haiku's `struct dirent` (`d_dev`, `d_pdev`, `d_pino`) | `BDirectory::GetNextDirents`/`_kern_read_dir` Haiku layout | Delete. Native glibc `dirent`; dev/parent come from the directory's `node_ref`. **Live bug:** `kits/locale/LocaleRosterData.cpp` calls glibc `readdir()` against the Haiku layout | L5 (G4) |
| S-03 | `src/renku/libs/include/renku/posix/compat/sys/stat.h` | `struct stat_beos` | BeOS binary-compat stat conversion | Delete with `convert_*_stat_beos` callers if they only serve BeOS binaries; else a boundary in `fs/compat_types.h` | L5 (G4) |
| S-04 | `src/renku/libs/include/renku/storage/Statable.h` | `#define st_crtime st_ctim.tv_sec` (wrong: ctime is change time), duplicate `S_IUMSK`, `O_NOTRAVERSE` | No creation time in `struct stat` | `statx(STATX_BTIME)`; delete the macros | L5 (G4) |
| S-05 | `src/renku/libs/include/renku/storage/StorageDefs.h` | `O_NOTRAVERSE` 0x2000 (a number the kernel interprets as something else), `O_RWMASK`, `S_IUMSK`, `SYMLOOP_MAX` | Haiku open flags | Call sites use `O_NOFOLLOW`; delete `O_NOTRAVERSE`. The others: use glibc's names where they exist, otherwise keep one Haiku API constant that doesn't collide | L5 (G4) |
| S-06 | `src/renku/libs/include/renku/drivers/fs_interface.h` | Flags-only stub of the Haiku kernel FS-module API | Kits include it for a few constants | Move the needed constants to their user, delete the header | L5 (G4) |
| S-07 | `src/renku/libs/include/renku/storage/Elf.h` | Redefines `ELFCLASS*`/`ELFDATA*` that `<elf.h>` owns | Haiku's private ELF header | `#include <elf.h>`; delete the duplicates | L4 (G3) |
| S-08 | `src/renku/libs/include/renku/kernel/OS.h` | `#define PAGESIZE 4096`; `debug_printf` as a macro | Haiku constants/API | `B_PAGE_SIZE` checked against `sysconf(_SC_PAGESIZE)` at load; `debug_printf` as a real librenku function | L1 (G1) |
| S-09 | `src/renku/libs/include/renku/net/sockio.h` (via `flat/sys/sockio.h`) | Haiku `SIOC*` ioctl numbers (each `#ifndef`, so Linux's win where both exist) | BSD/Haiku socket ioctls | Delete; libnetapi uses `<linux/sockios.h>`, rtnetlink, ethtool. Latent hazard: the Haiku-only numbers are only used by bodies under `#ifdef __HAIKU__` today, but un-guarding one would send a Haiku number to the Linux kernel | NET (G6) |
| S-10 | `src/renku/libs/include/renku/net/if_media.h`, `src/renku/libs/include/renku/net/if_types.h` (copied BSD headers: `IFM_*`, `IFT_*`), `src/renku/libs/include/renku/net/NetworkAddress.h`, `src/renku/libs/include/renku/net/NetworkInterface.h`, `src/renku/libs/include/renku/net/NetworkRoute.h`, and `src/renku/kits/network/libnetapi/NetworkAddress.cpp`, `src/renku/kits/network/libnetapi/NetworkDevice.cpp`, `src/renku/kits/network/libnetapi/NetworkInterface.cpp`, `src/renku/kits/network/libnetapi/NetworkRoster.cpp`, `src/renku/kits/network/libnetapi/NetworkRoute.cpp`, `src/renku/kits/network/libnetapi/NetworkSettings.cpp`, `src/renku/kits/network/libnetapi/notifications.cpp` | BSD headers (`net/if_dl.h`, `net/if_types.h`, `net/if_media.h`, `sys/sockio.h`), `AF_LINK`/`sockaddr_dl`, ~130 `__HAIKU__`/`RENKU-TODO(NET)` guards | Compiled the BSD-flavored code without porting it: every interface/device/route method returns `B_UNSUPPORTED` on Linux | Native Linux port: `sockaddr_ll`, rtnetlink, ethtool, wpa_supplicant control socket | NET (G6) |
| S-11 | `src/renku/libs/include/renku/system/syscalls.h` | 48 Haiku `_kern_*` syscall declarations, implemented in librenku | The kits call Haiku's syscall layer | Transitional boundary. TX-017 replaces each `_kern_*` call in the kits with the direct Linux call; delete declarations as their callers go; delete the header | L5, L6, then TX-017 |
| S-12 | `src/renku/kits/app/InitTerminateLibBe.cpp` | `static atfork()` wrapper over `pthread_atfork` | Haiku libroot API | Call `pthread_atfork` directly; delete the wrapper | L4 (G3) |
| S-13 | `config/buildroot/configs/renku_qemu_x86_64_defconfig` | BusyBox init as PID 1 | Bring-up before AOS Init | INIT-001 (AOS Init) | init |
| S-14 | `src/renku/libs/libroot/stack_protector.cpp` | Defines `__stack_chk_fail`, `__stack_chk_fail_local`, `__stack_chk_guard` | Haiku's libroot provides stack protection itself | **Delete** (don't move it into librenku): glibc provides these, and an override would replace glibc's stack-smashing protection | G1 (B0) |

## Upstream platform guards to resolve (one path each)

Haiku's own `__HAIKU__`/`HAIKU_TARGET_PLATFORM_*` guards. Renku compiles the
non-Haiku branch by accident today. For each: read both branches, keep the one
that's right for Renku, delete the guard, note the decision in the commit.

| File | Owner |
|---|---|
| `src/renku/libs/libroot/driver_settings.cpp`, `src/renku/libs/libroot/KMessage.cpp` (moving to `librenku/compat/`) | G1 with Bucket 0 |
| `src/renku/kits/app/RegistrarDefs.cpp`, `src/renku/kits/interface/Window.cpp` | L6 (G5), messaging paths |
| `src/renku/kits/storage/CopyEngine.cpp`, `src/renku/kits/storage/Resources.cpp`, `src/renku/kits/storage/mime/database_support.cpp` | L5 (G4) |
| `src/renku/kits/support/BlockCache.cpp`, `src/renku/kits/support/String.cpp`, `src/renku/kits/support/Url.cpp`, `src/renku/kits/translation/TranslationUtils.cpp`, `src/renku/kits/shared/Keymap.cpp`, `src/renku/libs/include/renku/shared/EntryFilter.h`, `src/renku/libs/icon/IconUtils.cpp` | audit pass (unassigned) |

## Closed shims

| ID | What | Closed by |
|---|---|---|
| S-00 | `Errors.h` redefined glibc `E*` macros with Haiku values (errno comparisons always false) | RT-013, commit 02bb38a |
