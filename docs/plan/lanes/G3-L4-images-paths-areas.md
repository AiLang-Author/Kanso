# Grok 3: L4 images (add-ons), standard paths, process-local areas

Lane: `L4`. Directories: `librenku/image/`, `librenku/area/`.
Task IDs: RT-006, RT-009, TX-009, TX-015 (local part). Read `COMMON.md` first,
then `docs/plan/IPC_TRANSPORT.md` section 5 (areas). You can start now.

Upstream: `src/system/libroot/os/image.cpp`, `find_directory.cpp`,
`find_paths.cpp`, `area.c`; kernel `src/system/kernel/vm/vm.cpp` (area
semantics), `src/system/runtime_loader/` (image init/term hooks). Haiku's build
libroot `src/build/libroot/find_directory.cpp` is a small reference for
mapping directories onto a host system.

## Images: treat dynamic loading as transitional

Renku's eventual deployment model is static applications. Keep every `dlopen`
behind one internal interface in `image/`, so a static build can swap it for a
compile-time add-on registry without touching the kits:

- Internal registry first: `renku_register_static_add_on(name, lookup_fn)`
  (C, in a Renku header under `librenku/image/`), consulted by `load_add_on`
  before `dlopen`. Implement it and test it with a fake add-on. It's small and
  it's the seam the static model needs.
- `load_add_on(path)`: registry, else `dlopen(path, RTLD_NOW | RTLD_LOCAL)`.
  Returns an `image_id` from an `IdTable<Image>`. Errors as upstream
  (`B_MISSING_LIBRARY`, `B_MISSING_SYMBOL`, `B_NOT_AN_EXECUTABLE`; map `dlerror`
  sensibly and document the mapping).
- **Haiku image init hooks.** Haiku's runtime loader calls `initialize_before`,
  `initialize_after`, `terminate_before`, `terminate_after` (`image_id` argument)
  in add-ons and libraries. dlopen doesn't. Call them in `load_add_on` /
  `unload_add_on` when present (check order and conditions in
  `src/system/runtime_loader/`). Also: **libbe itself** defines
  `initialize_before/after` and `terminate_after` in
  `src/renku/kits/app/InitTerminateLibBe.cpp`. As a normal ELF library loaded by
  ld.so nothing calls them, so BApplication globals never get initialized. Add
  `__attribute__((constructor/destructor))` shims in that file that call them
  with libbe's image_id, in the right order. This is the one kit file you edit.
- `unload_add_on` → terminate hooks, `dlclose`, remove the ID.
- `get_image_symbol(id, name, type, &ptr)`: `dlsym`. Honor
  `B_SYMBOL_TYPE_TEXT`/`DATA`/`ANY` via `dladdr1(..., RTLD_DL_SYMENT)` and the
  ELF symbol type; a wrong type → `B_BAD_VALUE` (match upstream code).
  `get_nth_image_symbol` if referenced.
- `_get_image_info`/`_get_next_image_info`: `dl_iterate_phdr`. Fill `image_info`
  (type app/library/add-on/system, path, text/data address and size from
  PT_LOAD, init/term routine addresses, device/node from `stat`). Images not
  loaded through `load_add_on` (the executable, shared libs) get stable IDs
  assigned on first sight, keyed by load base.

## Standard paths

- Write `docs/plan/FILESYSTEM_LAYOUT.md`: the mapping from every
  `directory_which` constant and every `path_base_directory` to Renku paths.
  Use XDG for user directories (`$XDG_CONFIG_HOME/renku` for settings,
  `$XDG_DATA_HOME/renku`, `$XDG_CACHE_HOME/renku`, `user-dirs.dirs` for Desktop,
  freedesktop Trash) and `/usr/lib/renku`, `/usr/share/renku`, `/etc/renku` for
  system directories. Put the table in that doc and implement exactly that
  table; Claude reviews the doc.
- `find_directory(which, volume, create, path, length)`, `__find_directory`,
  `find_path(_etc)`, `find_path_for_path(_etc)`, `find_paths(_etc)`: as
  upstream semantics (buffer too small → `B_BUFFER_OVERFLOW`, unknown constant →
  `B_BAD_VALUE`, `create` → `mkdir -p` with upstream permissions, `B_FIND_PATH_*`
  flags honored). Volume argument: non-boot volumes → `B_NOT_SUPPORTED` (document).

## Process-local areas (`librenku/area/`)

Per `IPC_TRANSPORT.md` section 5. `IdTable<Area>`; each area owns a memfd.
- `create_area(name, &addr, spec, size, lock, protection)`: size rounded to
  `B_PAGE_SIZE` (non-multiple → `B_BAD_VALUE` as upstream). Address specs:
  `B_ANY_ADDRESS`, `B_EXACT_ADDRESS` (`MAP_FIXED_NOREPLACE`; occupied →
  `B_NO_MEMORY`/upstream code), `B_BASE_ADDRESS` (hint at or above),
  `B_RANDOMIZED_ANY_ADDRESS`. Lock: `B_NO_LOCK`/`B_LAZY_LOCK` normal;
  `B_FULL_LOCK` → `mlock` (failure is an error, not ignored); `B_CONTIGUOUS` →
  `B_NOT_SUPPORTED` (driver-only). Protection → PROT_*.
- `delete_area`, `area_for(address)` (range lookup), `find_area(name)`,
  `set_area_protection` (`mprotect`), `resize_area` (`ftruncate` + `mremap`
  **without** MAYMOVE: Haiku keeps the address; can't grow in place →
  upstream error), `_get_area_info`/`_get_next_area_info` (this process).
- `clone_area(name, &addr, spec, protection, source)` for this process's areas:
  map the same memfd again (writes visible through both). Foreign/unknown →
  `B_BAD_VALUE`.
- `renku_area_import(int fd, const char* name, void** addr, uint32 spec,
  uint32 protection)` → area_id, and `renku_area_fd(area_id)` (the memfd, for
  sending): the hooks L6 uses for cross-process sharing. Declare them in a Renku
  header under `librenku/area/`.


## Shims you own (docs/plan/SHIM_REGISTER.md)
- **S-07** `storage/Elf.h` redefines `ELFCLASS*`/`ELFDATA*`: include `<elf.h>`
  and delete the duplicates.
- **S-12** `kits/app/InitTerminateLibBe.cpp` `static atfork()` wrapper: call
  `pthread_atfork` directly and delete the wrapper (you're editing that file
  for the init hooks anyway).

## Acceptance
- Probe: L4 = 0 (or each leftover explained).
- Tests: load a test add-on built in the test tree (a tiny .so target in your
  tests' CMake, the one other CMake edit you may make, under `area/tests` or
  `image/tests`), with init hooks recorded in order; symbol type checks; static
  registry; find_directory table round trips with a fake `$HOME`/XDG env;
  area clone sees writes; exact-address conflicts; resize in place;
  `area_for` on interior addresses.
- A test that libbe's init hooks run: link `renku_app` + `renku_support` +
  librenku into a test, check the initialized globals (e.g. `be_app == NULL`
  and the global token space exists). If kit linking isn't possible yet because
  of other lanes' symbols, say so and leave the test in place, disabled.
