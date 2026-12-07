# Filesystem layout

## Paths

The on-disk path mapping (boot volume, packagefs, settings, and the
`/boot` tree) is lane L4's section. Do not replace that table if it
lands on rebase; add it above this note and leave the attributes
section below as written.

## Attributes (xattr)

Haiku typed attributes are stored as Linux extended attributes. This is
the build-libroot format from `fs_attr_xattr.h` and `fs_attr_untyped.cpp`
(the non-hex name mangling).

- Namespace: every attribute is one xattr whose name starts with
  `user.haiku.` (11 bytes). Names outside that prefix are ignored when
  listing.
- Name mangling, after the prefix: `/` becomes the two characters `%\\`
  and `%` becomes `%%`. This is not percent-hex encoding. A name that
  does not demangle, or demangles to empty, is skipped.
- The xattr name, including the prefix, must fit in 255 bytes
  (`XATTR_NAME_MAX`). Longer names fail with `ENAMETOOLONG` /
  `B_NAME_TOO_LONG`.
- Value layout, native endian: a `uint32` type code, then the payload
  bytes. `fs_read_attr` returns only the payload and ignores the type
  argument. `fs_stat_attr` reports the payload size and the stored type.
- A write at offset 0 replaces the whole value. A write at `pos > 0`
  read-modifies-writes: bytes outside the written range are kept, the
  file grows with zeros, and the type is updated.
- Payload cap in librenku is `kMaxAttributeLength` (10240 * 4). A stored
  value larger than the header plus that cap is `E2BIG`. The filesystem's
  own xattr limit is smaller on many volumes (ext4 is often 4 KiB) and
  that error is propagated unchanged. Sidecar files for oversized
  attributes (FS-002) are not implemented.
- A missing attribute is `errno == ENOENT` (`ENODATA` / `ENOATTR` are
  mapped to `ENOENT`). `fs_read_attr` / `fs_write_attr` / `fs_stat_attr` /
  `fs_remove_attr` return `-1` and set `errno`. The `_kern_*` attribute
  calls return a negative `status_t` (`B_FROM_POSIX_ERROR`).
- Symlinks do not accept user xattrs. The name `BEOS:TYPE` is the only
  one treated as success on a symlink; every other name fails.
- `_kern_rename_attr` copies the raw xattr then removes the source. It
  is not atomic. Renaming a name onto itself is `B_OK`.

## Creation time

`_kern_read_stat` fills `st_crtime` (`struct stat.__glibc_reserved[0]`,
see `Statable.h`) from `statx(STATX_BTIME)`. If the filesystem does not
report birth time, that field falls back to `st_mtime`. Setting creation
time or ctime through `_kern_write_stat` returns `B_NOT_SUPPORTED` after
the other requested fields have been applied.

## Path cache

`(dev, inode) → path` is a process-local cache of at most 4096 entries,
LRU, guarded by a mutex. A hit is used only when `lstat` still reports
that device and inode. A stale path is re-resolved by scanning the
parent directory (`getdents64` + `fstatat(AT_SYMLINK_NOFOLLOW)`). If the
parent cannot be scanned, or no child matches, the call returns
`B_ENTRY_NOT_FOUND`. The cache never returns a path whose stat does not
match. It does not walk the whole filesystem. `resolve_entry` joins a
resolved directory path with the leaf and does not stat the leaf.

## B_REF_TYPE wire format

In memory, `dev_t` and `ino_t` are the native Linux types (8 bytes on
x86-64). On the wire (`B_REF_TYPE`, flattened `entry_ref` / `node_ref`)
the device is a 4-byte `int32` and the inode or directory is an 8-byte
`int64` (12 bytes before the name). The sentinel device `(dev_t)-1`
flattens as `int32` -1. A device that does not fit in `uint32` fails
flattening with `B_BAD_VALUE`. Conversion lives in `fs/compat_types.h`.
