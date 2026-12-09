# Filesystem layout

Renku paths on Linux. `B_SYSTEM_DIRECTORY` (`/usr/lib/renku`) is the system code
root. It is not a parent of `/usr/share/renku` or `/etc/renku`; do not
concatenate those onto it.

`0`, `(dev_t)-1` (the C++ `find_directory` default), and `st_dev` of `/` are
the boot volume. Any other volume returns `B_NOT_SUPPORTED`.
Per-volume Desktop and Trash are not implemented.

`B_BEOS_DIRECTORY` is the same value as `B_SYSTEM_DIRECTORY` (1000). Other
`B_BEOS_*` constants that share a value with a `B_SYSTEM_*` constant use that
system path. The distinct ones are `B_BEOS_SYSTEM_DIRECTORY` (1001) and
`B_BEOS_ETC_DIRECTORY` (1009).

Empty or relative XDG variables fall back to `$HOME/.config`,
`$HOME/.local/share`, `$HOME/.cache`, and `$HOME/.local/state`.

## Standard paths (L4)

### directory_which

| Constant | Path |
| --- | --- |
| `B_DESKTOP_DIRECTORY` | `XDG_DESKTOP_DIR` from `$XDG_CONFIG_HOME/user-dirs.dirs` (`$HOME` expanded), else `$HOME/Desktop` |
| `B_TRASH_DIRECTORY` | `$XDG_DATA_HOME/Trash` (not under `renku/`) |
| `B_SYSTEM_DIRECTORY`, `B_BEOS_SYSTEM_DIRECTORY`, `B_SYSTEM_LIB_DIRECTORY` | `/usr/lib/renku` |
| `B_SYSTEM_ADDONS_DIRECTORY` | `/usr/lib/renku/add-ons` |
| `B_SYSTEM_BOOT_DIRECTORY` | `/usr/lib/renku/boot` |
| `B_SYSTEM_SERVERS_DIRECTORY` | `/usr/lib/renku/servers` |
| `B_SYSTEM_BIN_DIRECTORY` | `/usr/lib/renku/bin` |
| `B_SYSTEM_NONPACKAGED_DIRECTORY` | `/usr/lib/renku/non-packaged` |
| `B_SYSTEM_NONPACKAGED_ADDONS_DIRECTORY` | `/usr/lib/renku/non-packaged/add-ons` |
| `B_SYSTEM_NONPACKAGED_TRANSLATORS_DIRECTORY` | `/usr/lib/renku/non-packaged/add-ons/Translators` |
| `B_SYSTEM_NONPACKAGED_MEDIA_NODES_DIRECTORY` | `/usr/lib/renku/non-packaged/add-ons/media` |
| `B_SYSTEM_NONPACKAGED_BIN_DIRECTORY` | `/usr/lib/renku/non-packaged/bin` |
| `B_SYSTEM_NONPACKAGED_LIB_DIRECTORY` | `/usr/lib/renku/non-packaged/lib` |
| `B_PACKAGE_LINKS_DIRECTORY` | `/usr/lib/renku/package-links` |
| `B_SYSTEM_FONTS_DIRECTORY` | `/usr/share/renku/fonts` |
| `B_SYSTEM_DATA_DIRECTORY` | `/usr/share/renku` |
| `B_SYSTEM_SOUNDS_DIRECTORY` | `/usr/share/renku/sounds` |
| `B_SYSTEM_DOCUMENTATION_DIRECTORY` | `/usr/share/renku/documentation` |
| `B_SYSTEM_APPS_DIRECTORY`, `B_APPS_DIRECTORY`, `B_UTILITIES_DIRECTORY` | `/usr/share/renku/apps` |
| `B_SYSTEM_PREFERENCES_DIRECTORY`, `B_PREFERENCES_DIRECTORY` | `/usr/share/renku/preferences` |
| `B_SYSTEM_DEVELOP_DIRECTORY` | `/usr/share/renku/develop` |
| `B_SYSTEM_HEADERS_DIRECTORY` | `/usr/share/renku/develop/headers` |
| `B_SYSTEM_DESKBAR_DIRECTORY` | `/usr/share/renku/deskbar/menu` |
| `B_SYSTEM_PACKAGES_DIRECTORY` | `/usr/share/renku/packages` |
| `B_SYSTEM_TRANSLATORS_DIRECTORY` | `/usr/share/renku/add-ons/Translators` |
| `B_SYSTEM_MEDIA_NODES_DIRECTORY` | `/usr/share/renku/add-ons/media` |
| `B_SYSTEM_NONPACKAGED_DATA_DIRECTORY` | `/usr/share/renku/non-packaged` |
| `B_SYSTEM_NONPACKAGED_FONTS_DIRECTORY` | `/usr/share/renku/non-packaged/fonts` |
| `B_SYSTEM_NONPACKAGED_SOUNDS_DIRECTORY` | `/usr/share/renku/non-packaged/sounds` |
| `B_SYSTEM_NONPACKAGED_DOCUMENTATION_DIRECTORY` | `/usr/share/renku/non-packaged/documentation` |
| `B_SYSTEM_NONPACKAGED_HEADERS_DIRECTORY` | `/usr/share/renku/non-packaged/develop/headers` |
| `B_SYSTEM_NONPACKAGED_DEVELOP_DIRECTORY` | `/usr/share/renku/non-packaged/develop` |
| `B_BEOS_ETC_DIRECTORY`, `B_SYSTEM_ETC_DIRECTORY`, `B_SYSTEM_SETTINGS_DIRECTORY` | `/etc/renku` |
| `B_SYSTEM_LOG_DIRECTORY` | `/var/log/renku` |
| `B_SYSTEM_SPOOL_DIRECTORY` | `/var/spool/renku` |
| `B_SYSTEM_TEMP_DIRECTORY` | `/tmp` |
| `B_SYSTEM_VAR_DIRECTORY` | `/var/lib/renku` |
| `B_SYSTEM_CACHE_DIRECTORY` | `/var/cache/renku` |
| `B_USER_DIRECTORY` | `$HOME` |
| `B_USER_CONFIG_DIRECTORY`, `B_USER_SETTINGS_DIRECTORY` | `$XDG_CONFIG_HOME/renku` |
| `B_USER_ETC_DIRECTORY` | `$XDG_CONFIG_HOME/renku/etc` |
| `B_USER_DESKBAR_DIRECTORY` | `$XDG_CONFIG_HOME/renku/deskbar/menu` |
| `B_USER_PRINTERS_DIRECTORY` | `$XDG_CONFIG_HOME/renku/printers` |
| `B_USER_BOOT_DIRECTORY` | `$XDG_CONFIG_HOME/renku/boot` |
| `B_USER_CACHE_DIRECTORY` | `$XDG_CACHE_HOME/renku` |
| `B_USER_LOG_DIRECTORY` | `$XDG_STATE_HOME/renku/log` |
| `B_USER_SPOOL_DIRECTORY` | `$XDG_STATE_HOME/renku/spool` |
| `B_USER_VAR_DIRECTORY` | `$XDG_STATE_HOME/renku` |
| `B_USER_DATA_DIRECTORY` | `$XDG_DATA_HOME/renku` |
| `B_USER_ADDONS_DIRECTORY` | `$XDG_DATA_HOME/renku/add-ons` |
| `B_USER_FONTS_DIRECTORY` | `$XDG_DATA_HOME/renku/fonts` |
| `B_USER_LIB_DIRECTORY` | `$XDG_DATA_HOME/renku/lib` |
| `B_USER_SOUNDS_DIRECTORY` | `$XDG_DATA_HOME/renku/sounds` |
| `B_USER_PACKAGES_DIRECTORY` | `$XDG_DATA_HOME/renku/packages` |
| `B_USER_DEVELOP_DIRECTORY` | `$XDG_DATA_HOME/renku/develop` |
| `B_USER_HEADERS_DIRECTORY` | `$XDG_DATA_HOME/renku/develop/headers` |
| `B_USER_DOCUMENTATION_DIRECTORY` | `$XDG_DATA_HOME/renku/documentation` |
| `B_USER_SERVERS_DIRECTORY` | `$XDG_DATA_HOME/renku/servers` |
| `B_USER_APPS_DIRECTORY` | `$XDG_DATA_HOME/renku/apps` |
| `B_USER_BIN_DIRECTORY` | `$XDG_DATA_HOME/renku/bin` |
| `B_USER_PREFERENCES_DIRECTORY` | `$XDG_DATA_HOME/renku/preferences` |
| `B_USER_TRANSLATORS_DIRECTORY` | `$XDG_DATA_HOME/renku/add-ons/Translators` |
| `B_USER_MEDIA_NODES_DIRECTORY` | `$XDG_DATA_HOME/renku/add-ons/media` |
| `B_USER_NONPACKAGED_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged` |
| `B_USER_NONPACKAGED_ADDONS_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/add-ons` |
| `B_USER_NONPACKAGED_TRANSLATORS_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/add-ons/Translators` |
| `B_USER_NONPACKAGED_MEDIA_NODES_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/add-ons/media` |
| `B_USER_NONPACKAGED_BIN_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/bin` |
| `B_USER_NONPACKAGED_DATA_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/data` |
| `B_USER_NONPACKAGED_FONTS_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/fonts` |
| `B_USER_NONPACKAGED_SOUNDS_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/sounds` |
| `B_USER_NONPACKAGED_DOCUMENTATION_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/documentation` |
| `B_USER_NONPACKAGED_LIB_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/lib` |
| `B_USER_NONPACKAGED_HEADERS_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/develop/headers` |
| `B_USER_NONPACKAGED_DEVELOP_DIRECTORY` | `$XDG_DATA_HOME/renku/non-packaged/develop` |

`find_directory` creates with mode `0755` (`mkdir -p`, umask applies) only when
`createIt` is set and the path is not already present. A positive buffer that
cannot hold the path and its NUL returns `B_BUFFER_OVERFLOW` and writes
nothing. A null buffer or length `<= 0` returns `B_BAD_VALUE`. An unknown
constant returns `B_BAD_VALUE` even when the volume is not the boot volume.

### path_base_directory

`find_paths` returns up to four paths, in order: user non-packaged, user,
system non-packaged, system. `B_FIND_PATHS_USER_ONLY` keeps the first pair.
`B_FIND_PATHS_SYSTEM_ONLY` keeps the second. A secondary architecture (any
string other than `x86_64`) replaces `%` below with `/<arch>`. The primary
architecture inserts nothing. `NULL` architecture means primary.

| Base | User non-packaged | User | System non-packaged | System |
| --- | --- | --- | --- | --- |
| installation location | `$XDG_DATA_HOME/renku/non-packaged` | `$XDG_DATA_HOME/renku` | `/usr/lib/renku/non-packaged` | `/usr/lib/renku` |
| add-ons | `…/add-ons%` | `…/add-ons%` | `/usr/lib/renku/non-packaged/add-ons%` | `/usr/lib/renku/add-ons%` |
| apps | `…/apps` | `…/apps` | `/usr/share/renku/non-packaged/apps` | `/usr/share/renku/apps` |
| bin | `…/bin%` | `…/bin%` | `/usr/lib/renku/non-packaged/bin%` | `/usr/lib/renku/bin%` |
| boot | `$XDG_CONFIG_HOME/renku/non-packaged/boot` | `$XDG_CONFIG_HOME/renku/boot` | `/usr/lib/renku/non-packaged/boot` | `/usr/lib/renku/boot` |
| cache | `$XDG_CACHE_HOME/renku/non-packaged` | `$XDG_CACHE_HOME/renku` | `/var/cache/renku/non-packaged` | `/var/cache/renku` |
| data | `…/data` | `$XDG_DATA_HOME/renku` | `/usr/share/renku/non-packaged` | `/usr/share/renku` |
| develop | `…/develop` | `…/develop` | `/usr/share/renku/non-packaged/develop` | `/usr/share/renku/develop` |
| develop lib | `…/develop/lib%` | `…/develop/lib%` | `/usr/share/renku/non-packaged/develop/lib%` | `/usr/share/renku/develop/lib%` |
| documentation | `…/documentation` | `…/documentation` | `/usr/share/renku/non-packaged/documentation` | `/usr/share/renku/documentation` |
| etc | `$XDG_CONFIG_HOME/renku/non-packaged/etc` | `$XDG_CONFIG_HOME/renku/etc` | `/etc/renku/non-packaged` | `/etc/renku` |
| fonts | `…/fonts` | `…/fonts` | `/usr/share/renku/non-packaged/fonts` | `/usr/share/renku/fonts` |
| headers | `…/develop/headers%` | `…/develop/headers%` | `/usr/share/renku/non-packaged/develop/headers%` | `/usr/share/renku/develop/headers%` |
| lib | `…/lib%` | `…/lib%` | `/usr/lib/renku/non-packaged/lib%` | `/usr/lib/renku%` |
| log | `$XDG_STATE_HOME/renku/non-packaged/log` | `$XDG_STATE_HOME/renku/log` | `/var/log/renku/non-packaged` | `/var/log/renku` |
| media nodes | `…/add-ons%/media` | `…/add-ons%/media` | `/usr/lib/renku/non-packaged/add-ons%/media` | `/usr/share/renku/add-ons%/media` |
| packages | `…/packages` | `…/packages` | `/usr/share/renku/non-packaged/packages` | `/usr/share/renku/packages` |
| preferences | `…/preferences` | `…/preferences` | `/usr/share/renku/non-packaged/preferences` | `/usr/share/renku/preferences` |
| servers | `…/servers` | `…/servers` | `/usr/lib/renku/non-packaged/servers` | `/usr/lib/renku/servers` |
| settings | `$XDG_CONFIG_HOME/renku/non-packaged` | `$XDG_CONFIG_HOME/renku` | `/etc/renku/non-packaged` | `/etc/renku` |
| sounds | `…/sounds` | `…/sounds` | `/usr/share/renku/non-packaged/sounds` | `/usr/share/renku/sounds` |
| spool | `$XDG_STATE_HOME/renku/non-packaged/spool` | `$XDG_STATE_HOME/renku/spool` | `/var/spool/renku/non-packaged` | `/var/spool/renku` |
| translators | `…/add-ons%/Translators` | `…/add-ons%/Translators` | `/usr/lib/renku/non-packaged/add-ons%/Translators` | `/usr/share/renku/add-ons%/Translators` |
| var | `$XDG_STATE_HOME/renku/non-packaged` | `$XDG_STATE_HOME/renku` | `/var/lib/renku/non-packaged` | `/var/lib/renku` |

`…` is `$XDG_DATA_HOME/renku/non-packaged` in the user non-packaged column and
`$XDG_DATA_HOME/renku` in the user column. `%` is an empty string for
`x86_64` and `/<arch>` otherwise, so media and translators become
`add-ons/<arch>/media` and `add-ons/<arch>/Translators`.

`find_path` picks one of those four slots by the longest installation prefix
of the image path. Prefixes, non-packaged before packaged:

- user non-packaged: `$XDG_DATA_HOME/renku/non-packaged`, `$XDG_CONFIG_HOME/renku/non-packaged`, `$XDG_CACHE_HOME/renku/non-packaged`, `$XDG_STATE_HOME/renku/non-packaged`
- user: the same homes without `non-packaged`
- system non-packaged: `/usr/lib/renku/non-packaged`, `/usr/share/renku/non-packaged`, `/etc/renku/non-packaged`, `/var/lib/renku/non-packaged`, `/var/cache/renku/non-packaged`, `/var/log/renku/non-packaged`, `/var/spool/renku/non-packaged`
- system: those roots without `non-packaged`

A path matches a prefix only when it is equal to the prefix or continues with
`/`. `B_FIND_PATH_IMAGE_PATH` copies the image path (`find_path` only;
`find_path_for_path` returns `B_BAD_VALUE`). `B_FIND_PATH_PACKAGE_PATH` and a
non-NULL dependency return `B_NOT_SUPPORTED` (no `SYS:PACKAGE` attribute).
`find_paths` of either of those bases returns `B_BAD_VALUE`.

`B_FIND_PATH_CREATE_DIRECTORY` is `mkdir -p` of the full path.
`B_FIND_PATH_CREATE_PARENT_DIRECTORY` is `mkdir -p` of the parent (no slash →
`B_BAD_VALUE`). `B_FIND_PATH_EXISTING_ONLY` skips a path `lstat` cannot see
(`find_path` then returns `B_ENTRY_NOT_FOUND`). The returned `find_paths` block
is one `malloc` (pointers, then strings); free the pointer only. No paths →
`B_ENTRY_NOT_FOUND`.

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

This format is the boot path. The 4 KiB ext4 budget, the 255-byte name,
the missing index, and the copy and symlink holes are written up in
`~/Ailang-OS/docs/aos/VFS.md`, with the UUID filesystem work that
replaces them. This section stays the on-disk contract until that
filesystem is finished.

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
