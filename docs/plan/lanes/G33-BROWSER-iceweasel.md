# Grok 33: a real browser, Iceweasel with the native Haiku widget backend (lane BROWSER)

Lane: `BROWSER`. Directories: new `src/renku/apps/iceweasel/` (mozconfig, the
Renku patches, the launcher, the build script), `scripts/renku-stage.sh` (install
rows), `src/renku/data/deskbar/categories`, their tests and
`docs/plan/API_DIFFERENCES.md`. The Gecko source stays **outside** the repo.
Task IDs: BRW-001 and up.
Work in `~/renku-wt/BROWSER` on branch `lane/BROWSER`, from current main.
Read `COMMON.md` and CLAUDE.md ("No shoehorning"). Commit to `lane/BROWSER`
only; push nothing.

## Why this browser

HaikuPorts ships Firefox-family browsers with a **native Haiku UI backend**
(`www-client/firefox`, `iceweasel`, `librewolf`, `waterfox`; recipes set
`UI_BACKEND="NATIVE"`, i.e. Gecko's `widget/haiku` drawing with cairo-haiku into
`BWindow`/`BView`). Source: kenz-gelsoft's fork,
https://github.com/kenz-gelsoft/gecko-dev. That is Haiku-API code, which is what
Renku runs. No GTK, no X11, no Wayland, and no WebKit port.

Start with **Iceweasel ESR** (HaikuPorts `iceweasel_esr-153.5.1.recipe`; read it
and its patches for the build steps). ESR moves less while we port. Follow the
current release (161) once ESR works.

## The port: Linux underneath, Haiku on top

On Haiku the whole tree is built for `OS_TARGET=Haiku`. On Renku, Gecko is a
**Linux** program (glibc, Linux IPC and process model, Linux sandbox code where
it applies, `/proc`, epoll) whose **widget layer** is the Haiku one, linked
against Renku's `libbe` and kits.
- Decide how to express that in Gecko's build (`moz.configure`, `old-configure`,
  `MOZ_WIDGET_TOOLKIT`): Linux `OS_TARGET` with the Haiku toolkit is the expected
  shape. Write down every place that keyed on `OS_TARGET == Haiku` and which side
  it belongs on.
- Drop the fork's Haiku-POSIX workarounds (missing syscalls, libroot quirks,
  BSD-isms). Keep the Haiku GUI code. Where the Haiku widget code calls a Haiku
  API Renku lacks, implement it in Renku (that is the product), or report it with
  the call site. Don't stub success.
- Media, clipboard, drag and drop, IME, printing, notifications: take what
  `widget/haiku` does; report what is missing.
- Patches live in `src/renku/apps/iceweasel/patches/` as a series against a pinned
  upstream commit, so they rebase.

## Build

- Build on the **host** (FX-8320, 8 cores, 31 GB). Rust is already in `~/.cargo`
  (1.95). `./mach bootstrap` puts clang and the rest in `~/.mozbuild`. **No system
  package installs.** If something can only come from the system package
  manager, stop and ask.
- Link against Renku: the buildroot sysroot (`~/renku-br/host/x86_64-buildroot-linux-gnu/sysroot`)
  for glibc and system libraries, and a Renku build for `libbe` and headers. The
  result runs on the Renku image, not the host.
- **CPU baseline: plain x86-64.** The first real test PC is an AMD Phenom II (no
  SSSE3, SSE4.1, SSE4.2, AVX). The host has AVX, so check that no `-march=native`
  or `target-cpu=native` sneaks into C++ or Rust flags. Scan the result for
  SSE4/AVX instructions and report.
- Disk: the build tree is 30-40 GB. Keep it under `~/renku-wt/BROWSER-obj/` (or
  similar outside the repo), and report its size. Clean scratch.
- Linking: follow G34's decision on static vs dynamic for apps once it lands.
  Until then build what Gecko builds (libxul plus the launcher) and say so.

## Install and run

- Stage it in the image (install rows in `renku-stage.sh`, Deskbar entry under
  Haiku's category for WebPositive).
- Test in your own headless QEMU guest first (own SSH port and monitor socket).
  Then the real PC: `ssh root@10.42.0.240`, push with `scripts/renku-dev.sh` if it
  has a `--host` option by then, or `scp`. Never touch the host desktop.

## Done when

- Iceweasel opens on Renku as a native window, loads https pages (a news site, a
  wiki, GitHub), runs modern JavaScript, plays a short HTML5 audio clip through
  G26, and has working keyboard, mouse, copy and paste, and tabs. Screendumps from
  QEMU and a photo or screenshot from the PC.
- The patch series, every `OS_TARGET == Haiku` site and its decision, the Haiku
  APIs Renku had to add, the build size and time, the CPU-baseline scan.
- ctest passes, `link_probe.sh` 0, `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md.
