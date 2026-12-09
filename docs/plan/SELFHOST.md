# Native toolchain (SELFHOST)

A Renku machine builds Renku software on itself. The normal image stays
the lean defconfig. The toolchain, the SDK, Rust, and clang live on a
second image built from that defconfig plus
`config/buildroot/configs/renku_dev.fragment`.

Buildroot 2024.02 has no `BR2_PACKAGE_GCC_TARGET`. The gcc package is
the cross compiler only (`gcc-initial` and `gcc-final`).

## Dev image

`scripts/renku-buildroot-dev.sh` configures `~/renku-br-dev` from
`renku_qemu_x86_64_defconfig`, merges the fragment with
`merge_config.sh -m`, then runs `olddefconfig`. It refuses
`savedefconfig`, so the lean defconfig is never rewritten. Download
cache and ccache stay shared with the lean build (`~/buildroot/dl`,
`~/.buildroot-ccache`). `~/renku-br` is not used.

The fragment turns on `BR2_PACKAGE_RENKU_DEV`, sets the rootfs to 8G
(the lean image stays 2G), and sets `BR2_JLEVEL=2`. One package builds
at a time. libLLVM's link is several gigabytes; two of those fit in
this host's RAM.

`BR2_PACKAGE_RENKU_DEV` selects the pieces. Packages Buildroot already
builds for the target are selected as-is: binutils (with the target
binaries), cmake and ctest, pkgconf, flex, libtool, make, perl,
python3 and pip, git, patch, diffutils, tar, xz, zstd, gtest, clang
(which selects LLVM 15), gmp, mpfr, mpc, zlib. Patch, diffutils, and
tar also need `BR2_PACKAGE_BUSYBOX_SHOW_OTHERS`, which the dev package
selects. BusyBox stays on the image.

Packages Buildroot 2024.02 builds only for the host are external
packages under `config/buildroot/package/`:

| Package | Version | What it is |
| --- | --- | --- |
| renku-gcc | 12.3.0, same as the cross gcc | Native gcc and g++ |
| renku-m4 | 1.4.19 | m4 |
| renku-autoconf | 2.72 | autoconf |
| renku-automake | 1.16.5 | automake |
| renku-bison | 3.8.2 | bison, built with `make -j1` |
| renku-ninja | 1.11.1 Kitware jobserver fork | ninja |
| renku-rust | 1.74.1 official tarball | rustc and cargo |
| renku-sdk | — | headers, CMake package, wrappers |

## Native gcc

`renku-gcc` is a cross build of a native compiler: `--build` is the
host, `--host` and `--target` are `x86_64-buildroot-linux-gnu`. It is
not a Canadian cross. Configure uses `--with-arch=x86-64
--with-tune=generic`, `--enable-languages=c,c++`,
`--disable-bootstrap`, `--disable-multilib`, and disables libsanitizer,
libgomp, libquadmath, libssp, libitm, libvtv, lto, and plugins. The
build is `make all-gcc` and `make install-gcc`. The compiler just
produced cannot run on the build machine, so it does not build libgcc
or libstdc++. Those already exist from the cross toolchain. The SDK
copies the cross compiler's private directory
(`crtbegin*`, `libgcc.a`, `libgcc_eh.a`) and the C++ headers onto the
target. `--with-as` and `--with-ld` are not passed: those would bake
the host cross-binutils path into the driver. On Renku, gcc finds
`/usr/bin/as` and `/usr/bin/ld`.

cc1 links the target gmp, mpfr, and mpc (`libgmp.so.10`,
`libmpfr.so.6`, `libmpc.so.3`). The same Buildroot 12.3.0 patches are
applied. The tarball is the one already in `~/buildroot/dl/gcc`.

## Rust and LLVM

Clang is Buildroot's target clang 15, which selects target LLVM 15
with the X86 backend. That also builds host LLVM, which the target
clang link needs. Buildroot's clang package then deletes
`/usr/bin/clang*` and `/usr/lib/clang` from the target, because it
does not expect the driver to be used there. Staging still has both.
The SDK hook copies `clang-15` and the resource directory back before
`fix-rpath` runs, and clears the host sysroot out of the driver's
RPATH. The binary is the small driver linked to `libclang-cpp.so.15`
and `libLLVM-15.so`, which stay on the target. The clang wrapper and
`clang.renku.cfg` pass `-march=x86-64 -mtune=generic`. `clang++` is a
symlink to the wrapper; `exec -a` keeps argv0 so the language mode
stays C++.

Rust is the official `rust-1.74.1-x86_64-unknown-linux-gnu` tarball
(the same version Buildroot uses for host rustc). There is no target
rustc package in Buildroot 2024.02. `install.sh` is run with
`--prefix=/usr --destdir=TARGET --disable-ldconfig
--components=rustc,cargo,rust-std-x86_64-unknown-linux-gnu`. The
`rustc` driver, `libstd`, and `librustc_driver` have no
`GNU_PROPERTY_X86_ISA_1_NEEDED` note, so the dynamic loader does not
demand x86-64-v2. Wrappers set `RUSTFLAGS=-C target-cpu=x86-64` when
the variable is unset, so programs this rustc builds stay on the
baseline too. Docs and the rustlib src tree are not installed.

## SDK

`/usr/lib/cmake/Renku/RenkuConfig.cmake` defines `Renku::be`.
`/usr/share/renku/renku-sdk.cmake` is the toolchain file. It does not
set `CMAKE_SYSTEM_NAME`. It sets `CMAKE_C_FLAGS_INIT` and
`CMAKE_CXX_FLAGS_INIT` to `-march=x86-64 -mtune=generic`, and it sets
`CMAKE_BUILD_PARALLEL_LEVEL` from `/usr/lib/renku/renku-jobs`.

`renku-jobs` is one compile job per 1.5 GiB of `MemTotal`
(1572864 KiB), at least 1, never more than `nproc`.

| Machine | RAM | Cores | Jobs |
| --- | --- | --- | --- |
| Phenom II X6 1055T | 7.8 GiB | 6 | 5 |
| 8 GiB, any core count at least 5 | 8 GiB | — | 5 |
| QEMU guest used for the proof | 4 GiB | 4 | 2 |
| This build host | 31 GiB | 8 | 8 |

The make, cmake, and ninja wrappers apply the same cap when the user
did not pass `-j` and `MAKEFLAGS` has no jobserver. They also export
`CMAKE_BUILD_PARALLEL_LEVEL`. The cmake wrapper points
`CMAKE_TOOLCHAIN_FILE` at the SDK file unless the command already names
one. Non-interactive ssh does not source `/etc/profile.d`, which is why
the wrappers exist. A login shell also exports the toolchain file and
the parallel level.

Buildroot's `target-finalize` deletes `/usr/include`, every `*.a`, and
every `*.cmake` after `TARGET_FINALIZE_HOOKS`. A copy made from a
package hook does not survive into the image. `post-build.sh` runs
after that purge and, only when `/usr/bin/gcc` is already on the
target, puts the SDK back. The lean image has no native gcc, so the
same script leaves it unchanged.

That restore copies glibc headers, the C++ headers, the text linker
scripts (`libc.so`, `libm.so`), `crt*.o`, and `*_nonshared.a` from
staging. `libgcc_s.so` on the target is a linker script that pulls in
`libgcc.a`, so that archive has to sit in the gcc private directory.
GTest's static libraries and its CMake package are copied too; the
image build sets `FETCHCONTENT_FULLY_DISCONNECTED`, and an installed
GTest wins over FetchContent. pkg-config files under `usr/lib/pkgconfig`
are copied. `*.la` files are not. `RenkuConfig.cmake` and
`renku-sdk.cmake` are installed again because the purge removes them.

Buildroot's cmake package deletes `/usr/bin/cmake` after install and
keeps ctest. The cmake build directory's `bin/cmake` is the target
binary, so it cannot run the install script on the build machine.
`post-build.sh` replays `cmake_install.cmake` with `/usr/bin/cmake`
and then deletes Help, completions, and editors. The cmake wrapper is
installed after that restore.

Autotools shebangs that captured the host perl or m4 are rewritten to
`/usr/bin/perl` and `/usr/bin/m4`.

`/etc/pip.conf` sets `no-index` and disables the version check. See
`docs/plan/API_DIFFERENCES.md` (Native SDK).

Examples are installed at `/usr/share/renku/examples/selfhost`: a C
hello, a C++ hello, a small autotools project, and a CMake Haiku app.

## Building on Renku

```sh
gcc -o hello hello.c
g++ -o hello hello.cpp
cd autotools && autoreconf -fi && ./configure && make
cmake -B build -S hello-haiku && cmake --build build
```

The Haiku app is `application/x-vnd.renku-selfhost-hello`. It opens a
titled window and draws a yellow view. `Draw` writes
`/tmp/selfhost-drawn` after the pixels are painted.

librenku, without the kits and without Init:

```sh
cmake -S . -B build \
  -DRENKU_BUILD_KITS=OFF \
  -DRENKU_LINK_PROGRAMS=OFF \
  -DRENKU_BUILD_TESTS=ON \
  -DFETCHCONTENT_FULLY_DISCONNECTED=ON
cmake --build build
ctest --test-dir build
```

Init is skipped when `AILANG_COMPILER` does not exist. The default cache
path is `/home/bob/Ailang-Self-Hosting-/ailang.x`, which is not on the
target. Building `Init.ailang` needs an AILang compiler that is itself
an x86-64-baseline ELF (SSE2, no SSE4.2). A compiler built on the host
with a higher `-march` will not run on the Phenom. Until that compiler
is on the machine, point `-DAILANG_COMPILER` at it or leave Init out.
The image's `/sbin/init` is still the one the host cross-built.

## Proof

QEMU uses `run-qemu.sh --tcg --cpu phenom`. KVM cannot virtualize the
Phenom model on this host: the host CPU has no SSE4a, and `-cpu phenom`
requires it. `--tcg` is software emulation. `--memory` and `--smp`
default to 2G and 4, which is the shared guest's command line when
those flags are omitted. The proof guest uses 4G and 4 cpus so the job
cap is 2, on its own SSH port and monitor socket.

The Phenom is `root@10.42.0.240` on the ethernet port `enp6s0`. The
toolchain is copied onto the running system after `resize2fs` grows the
root filesystem. `rsync --ignore-existing` does not replace the running
`libc.so.6` or the dynamic linker. The make, cmake, and ninja wrappers
are copied over the files they wrap.

## Sizes

Filled from the built dev image. Not measured yet.

## Build times

Filled from the QEMU guest and the Phenom. Not measured yet.
