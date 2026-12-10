# Grok 4: L5 filesystem (_kern_* VFS, attributes, volumes, node monitoring)

Lane: `L5`. Directory: `libkanso/fs/`. Task IDs: TX-016 (VFS part), FS-001,
FS-004, RT-011. Read `COMMON.md` first. You can start now.

This lane is also the future integration point for Kanso's own filesystem
(Ext4BFS: ext4 plus Kanso-style typed attributes and queries). Keep the
attribute and query backends behind small internal interfaces so that backend
can slot in later.

## Start from Kanso's own POSIX implementation

Kanso builds itself on Linux, so its build tools carry a POSIX implementation
of exactly these calls: `src/haiku-upstream/src/build/libroot/`:
`fs.cpp` (1586 lines: `_kern_open*`, `_kern_read_stat`, `_kern_entry_ref_to_path`,
directory iteration, with a (dev, inode) → path mapping in `NodeRef.h`),
`fs_descriptors.cpp/.h` (descriptor table), `fs_attr_untyped.cpp` +
`fs_attr_xattr.h` (Kanso typed attributes over Linux xattr), `errors.cpp`.
**Port these** into `libkanso/fs/` rather than writing new code. Then fix what a
build-tool shim gets away with and a desktop runtime can't:

- **Thread safety.** The build libroot assumes one thread. Every table needs
  locking; descriptors are used across threads.
- **Native Linux types.** Use glibc `dev_t`/`ino_t` (64-bit) everywhere inside.
  Today `src/kanso/libs/include/kanso/posix/sys/types.h` overlays `dev_t` as int32
  in some translation units. That's an ABI hazard (struct stat and node_ref
  disagree between files) and the cause of the `Entry.cpp:764` `-Wformat`
  warning. Remove the overlay, make `node_ref`/`entry_ref` use native types, and
  convert only at explicit compatibility boundaries. Write those boundaries in one
  header `fs/compat_types.h` (e.g. BMessage flattening of `B_REF_TYPE`, if its wire
  format assumes 32-bit dev_t: check `kits/app/Message.cpp` and
  `kits/storage/Entry.cpp`). Rebuild all kits; fix the format warning properly.
- **Errors**: every `return errno` becomes `B_FROM_POSIX_ERROR(errno)` (RT-013);
  the build libroot predates that.
- **Creation time**: replace the `st_crtime → st_ctim` macro hack with
  `statx(STATX_BTIME)`. Where the filesystem has no btime, fall back to
  mtime and document it.
- **The (dev, inode) → path problem**: Linux can't open a file by inode without
  `CAP_DAC_READ_SEARCH`. Keep the build libroot's approach (remember paths when
  we see them, validate with `stat` before use, re-resolve by scanning the parent
  when stale), but make the cache bounded and thread-safe, and return
  `B_ENTRY_NOT_FOUND` when it truly can't resolve. Never return a wrong file.
  Document the limits.

## Calls to cover (`scripts/link_probe.sh build --lane L5`)

- VFS: `_kern_open`, `_kern_open_entry_ref`, `_kern_open_dir(_entry_ref)`,
  `_kern_open_parent_dir`, `_kern_close`, `_kern_dup`, `_kern_fsync`,
  `_kern_seek`, `_kern_read`/`_kern_write` (positioned: pread/pwrite;
  pos -1 = current), `_kern_read_dir` (`getdents64` into Kanso `dirent`),
  `_kern_rewind_dir`, `_kern_read_stat`/`_kern_write_stat` (statmask fields →
  `fchmodat`/`fchownat`/`utimensat`/`truncate`), `_kern_read_link`,
  `_kern_create_symlink`, `_kern_create_dir`, `_kern_remove_dir`, `_kern_unlink`,
  `_kern_rename` (`renameat2`), `_kern_lock_node`/`_kern_unlock_node`
  (`flock`), `_kern_entry_ref_to_path`. Use `*at` calls with directory fds.
- Attributes over xattr: `fs_read_attr`, `fs_write_attr`, `fs_stat_attr`,
  `fs_remove_attr`, `_kern_remove_attr`, `_kern_rename_attr`,
  `_kern_open_attr_dir`. Kanso attributes are typed; store the type the way
  `fs_attr_xattr.h`/`fs_attr_untyped.cpp` do (namespace `user.kanso.*` and type
  encoding) and keep that format documented in `docs/plan/FILESYSTEM_LAYOUT.md`
  (a section; another lane writes the paths part of that file, so add your
  section, don't rewrite theirs). Large attributes: xattr size limits differ per
  filesystem; over the limit → upstream error, and note FS-002 (sidecar files)
  as follow-up.
- Volumes: `fs_stat_dev` (`statvfs` + `/proc/self/mountinfo` for name, type,
  device, flags), `next_dev` (iterate mountinfo), `dev_for_path`.
- stat conversion: `convert_to_stat_beos`/`convert_from_stat_beos` (upstream
  layouts).
- Index and query: `fs_create_index`, `fs_stat_index`, `_kern_open_query` →
  `B_UNSUPPORTED` until FS-007 (that's the Ext4BFS query work). Real errors, not
  B_OK. Behind an internal interface.
- `_kern_write_fs_info`: Linux can't rename a volume or change most of these
  fields generically → `B_NOT_SUPPORTED`.
- Node monitoring: `_kern_start_watching`, `_kern_stop_watching`,
  `_kern_stop_notifying` over `inotify`. One inotify instance and one watcher
  thread per process; translate events to Kanso node-monitor messages
  (`B_ENTRY_CREATED`, `B_ENTRY_REMOVED`, `B_ENTRY_MOVED` with
  `IN_MOVED_FROM/TO` cookie pairing, `B_STAT_CHANGED`, `B_ATTR_CHANGED` from
  `IN_ATTRIB`). Delivery goes to a `BMessenger`, which needs ports (lane L6). Write the
  watcher and translation now and deliver through a small internal sink
  interface; test translation with a fake sink. Wiring the real BMessenger sink
  happens after L6 phase A lands. Leave a clearly named TODO there and list it.


## Shims you own (docs/plan/SHIM_REGISTER.md)
These are part of L5, not optional cleanup:
- **S-01** `posix/sys/types.h` (shadows `<sys/types.h>`, dev_t/ino_t overlay):
  delete, as described above.
- **S-02** `posix/dirent.h` shadows glibc `<dirent.h>` with Kanso's
  `struct dirent` (`d_dev`, `d_pdev`, `d_pino`). **Live bug**:
  `kits/locale/LocaleRosterData.cpp` calls glibc `readdir()` against the Kanso
  layout. Delete the header and its `flat/dirent.h` link; `_kern_read_dir` and
  `BDirectory::GetNextDirents` return the native glibc `struct dirent`. Callers
  that read `d_dev`/`d_pdev`/`d_pino` (`kits/storage/Directory.cpp`,
  `MergedDirectory.cpp`, `Query.cpp`) take device and parent from the
  directory's `node_ref` instead.
- **S-03** `posix/compat/sys/stat.h` (`struct stat_beos`): delete with the
  `convert_*_stat_beos` callers if they only serve BeOS binaries; otherwise a
  boundary in `fs/compat_types.h`.
- **S-04/S-05** `storage/Statable.h`, `storage/StorageDefs.h`: `st_crtime` →
  `statx`; `O_NOTRAVERSE` (0x2000, which the kernel reads as a different flag)
  → `O_NOFOLLOW` at call sites, delete the define; one definition of the
  remaining Kanso constants, none colliding with glibc names.
- **S-06** `drivers/fs_interface.h`: move the few constants to their users,
  delete the header.
- Platform guards in `kits/storage/CopyEngine.cpp`, `Resources.cpp`,
  `mime/database_support.cpp`: keep one path each.


## Server-side additions (SYSCALL_AUDIT section 3)
- `fs_mount_volume`/`fs_unmount_volume` (launch_daemon, Tracker): the new
  mount API (`fsopen`/`fsconfig`/`fsmount`/`move_mount`) or `mount(2)`;
  privileged, so permission errors map to `B_PERMISSION_DENIED`.

## Acceptance
- Probe: L5 = 0, or only the node-monitor delivery sink left, explained.
- Tests in a temp directory: create/read/write/rename/unlink through the
  `_kern_*` API; `entry_ref` → path round trip, including after the file is moved
  (stale cache path); typed attribute round trip and listing; `fs_stat_dev` on
  the temp dir's mount; inotify translation, including move pairing.
- All kits rebuild with the `dev_t` overlay gone; the `Entry.cpp` warning is gone.
