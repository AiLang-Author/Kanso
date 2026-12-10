# Grok 16: resources and icons (lane RSRC)

Lane: `RSRC`. Directories: new `src/kanso/tools/rc/`, `cmake/KansoResources.cmake`,
`src/kanso/kits/storage/ResourceFile.cpp` (+ tests), the `CMakeLists.txt` of every
app/server/kit that has upstream `.rdef` files, `config/buildroot/package/`
(a host package for rc). Task ID: BUILD-007.
Read `COMMON.md`, CLAUDE.md ("No shoehorning", dev loop), and `docs/plan/API_DIFFERENCES.md`.

Deskbar runs on screen but its leaf menu and every app icon are blank. No
Kanso binary carries resources: the `.rdef` files were never imported and
nothing compiles them. Kanso apps load icons, cursors, menu bitmaps and some
strings from resources, so this blocks most visible UI.

## Design decision (fixed, don't revisit)

Kanso appends resources after the end of the ELF file. On Linux that doesn't
survive `strip` (buildroot strips every target binary; strip rewrites the file and drops
trailing bytes) and is invisible to every ELF tool. **Kanso stores resources in
a named ELF section `.kanso.rsrc`** (non-alloc, read-only), added after link
with `objcopy --add-section`. Check that `strip --strip-unneeded` (buildroot's
flags) keeps the section; if it doesn't, use the flags that do and say so.
- `ResourceFile` (storage kit): for an ELF file, find `.kanso.rsrc` through the
  section headers and read the resource container from that file range. The
  appended-data path for ELF goes away (one code path). Writing resources into an
  ELF file returns `B_NOT_SUPPORTED`; non-ELF resource files (plain `.rsrc`,
  attribute-only) work as before. Put the difference in `API_DIFFERENCES.md`.
- `BApplication::AppResources()`, `BResources(image file)` and
  `BTranslationUtils`/`BIconUtils` callers must work unchanged on top of that.

## 1. Port `rc` as a host tool

- Upstream `src/haiku-upstream/src/bin/rc/` (rc.cpp, compile.cpp,
  decompile.cpp, lexer.l, parser.y, about 3.9k lines) → `src/kanso/tools/rc/`, built
  as `kanso-rc` for the **build machine**. It writes `.rsrc` files via BResources,
  so it links the host build of the storage and support kits. Keep `-d`
  (decompile), which is useful for checking.
- flex/bison: use buildroot's `host-flex`/`host-bison` inside buildroot (`$(HOST_DIR)/bin`).
  On the developer host, `find_program` them and fail with a clear message if they're missing.
  Don't install anything on the host system.
- Buildroot: add `host-kanso-rc` (a host-cmake package from the same checkout,
  building only the tool and what it links) and make `kanso` depend on it. Pass
  its path to the target build as `-DKANSO_RC=$(HOST_DIR)/bin/kanso-rc`.
  `scripts/kanso-dev.sh` must work too: build the host tool in
  `build-host-tools/` with the host compiler and pass `-DKANSO_RC` the same way.

## 2. CMake: `kanso_add_resources(<target> <rdef>...)`

In `cmake/KansoResources.cmake`: compile each `.rdef` with `kanso-rc` (include
paths for the `#include`s the rdefs use, and the `-D` defines they need), merge
them into one `.rsrc`, and attach it as a POST_BUILD step with
`${CMAKE_OBJCOPY} --add-section .kanso.rsrc=<rsrc> --set-section-flags .kanso.rsrc=readonly,noload`.
The rsrc is a dependency, so editing an rdef relinks. Works for executables and shared
libraries. libtracker and libbe have resources upstream; check, don't assume.

## 3. Import the rdefs

For every app, server, preference and kit Kanso builds, copy the upstream
`.rdef` files (147 under apps/preferences/servers/kits today; include only the
targets we build) next to the sources and call `kanso_add_resources`. Start
with Deskbar, Tracker (libtracker + Tracker), Terminal, app_server,
input_server and registrar, then the rest. Resource *content* is unchanged:
signatures, icons, versions. Where an rdef refers to something Kanso doesn't
have, keep the resource and list the gap.

## 4. Tests

- GTest: build a tiny program with a two-resource rdef, `strip --strip-unneeded`
  a copy, and read both resources back through `BResources` from the stripped file.
- GTest: `ResourceFile` on an ELF without the section → no resources, no error;
  writing to an ELF → `B_NOT_SUPPORTED`.
- `kanso-rc -d` round-trips one real upstream rdef (for example Deskbar.rdef).
- QEMU guest (headless, port 2223, screendump through the monitor socket; never on the host
  desktop): the Deskbar leaf icon draws, and app icons show in the team list.
  Attach the screendump.

## Done when
- Image build and `kanso-dev.sh` both produce binaries with `.kanso.rsrc`
  (`readelf -S` on the guest's `/usr/bin/Deskbar`).
- Deskbar's leaf and team icons are visible in QEMU.
- ctest passes; `link_probe.sh` stays 0; `shim_audit.sh` 0 unregistered.
- The 7-item report from COMMON.md, plus: the rdef count imported per target, the
  resources that reference missing things, and the size the sections add to the image.
