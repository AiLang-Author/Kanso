# Grok 35: build on Renku itself, a native toolchain (lane SELFHOST)

Lane: `SELFHOST`. Directories: the toolchain rows in the defconfig and
`config/buildroot/package/renku/` (only for packages buildroot lacks),
`scripts/renku-stage.sh`, a new `docs/plan/SELFHOST.md`, their tests and
`docs/plan/API_DIFFERENCES.md`. G32 and G34 also edit the defconfig; keep your rows
together.
Task IDs: SH-300 and up.
Work in `~/renku-wt/SELFHOST` on branch `lane/SELFHOST`, from current main.
Read `COMMON.md` and CLAUDE.md. Commit to `lane/SELFHOST` only; push nothing.

## Goal

A Renku machine can build Renku software in place: ports (G34), apps, and
Renku itself, with no cross toolchain. The first real machine (AMD Phenom II X6,
8 GB RAM, legacy BIOS, on the user's LAN at `10.42.0.240`) is where in-situ
builds will run, but the result must work on any x86-64 Renku install.

## What to build

1. **Base toolchain on the target**: gcc and g++ (same major version as the
   buildroot cross gcc), binutils, make, cmake, ninja, pkg-config, autoconf,
   automake, libtool, m4, bison, flex, perl, python3 (with pip disabled from
   reaching the network unless the user allows it), git, patch, diffutils,
   tar/xz/zstd, and glibc headers (`BR2_TOOLCHAIN_..._HEADERS` / a staging copy in
   the target). Buildroot has `BR2_PACKAGE_GCC_TARGET` only in some versions;
   check 2024.02 and say what it offers. If it lacks a native gcc, decide between
   (a) a Renku package that builds gcc for the target with the cross toolchain
   (Canadian cross is not needed: build=host, host=target=x86_64-renku), and
   (b) another route. Report sizes.
2. **Rust and clang/LLVM** on the target, as a second step: needed by G33's
   browser and many ports. Buildroot builds host Rust and LLVM; say what it takes
   to have them on the target.
3. **The Renku SDK on the target**: Renku's headers (`src/renku/libs/include`),
   the kit libraries (static and/or shared per G34's linking decision), and a
   CMake toolchain file or package config, so `cmake -B build -S .` on Renku
   builds a Haiku app with no extra flags.
4. **Building Renku on Renku**: `cmake` + `ctest` of RenkuLin itself on the
   target, AILang Init excepted until the AILang compiler runs there (say what
   that needs).
5. **A separate image variant** if the toolchain is large: a `renku-dev` image
   (with SDK and toolchain) beside the normal one, from the same defconfig with a
   fragment. The normal image stays lean.

## Rules

- **Plain x86-64 baseline** everywhere (the Phenom has no SSSE3/SSE4.1/SSE4.2/AVX).
  The native gcc's default `-march` must be `x86-64`; check `gcc -Q --help=target`.
- 8 GB RAM on the test PC: set sensible parallelism defaults (`-j` by memory as
  well as cores) in the SDK's toolchain file and say what they are.
- Never install packages on the host. The host builds the image; the target
  builds in situ.

## Tests

- QEMU guest (own SSH port and monitor socket, `-cpu` without SSE4.2 for one run,
  e.g. `-cpu phenom` under TCG, to prove the baseline): on the guest, build a
  hello-world C and C++ program, a small autotools project, a CMake Haiku app
  using `BApplication`/`BWindow` that opens a window, and RenkuLin's `librenku`
  plus its tests. For the real PC, list the commands in your report (COMMON.md
  4b: lanes do not touch it); they get run there for you.
- Report build times on the guest and the PC.

## Done when

- The toolchain, the SDK and an in-situ build of a Haiku app and of `librenku`
  work in QEMU, with the commands for the PC check in the report.
- `SELFHOST.md`: what is on the image, the dev-image variant, sizes, defaults, and
  what Rust/LLVM need.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md.
