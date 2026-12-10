# Filesystem layout

Kanso paths on Linux. `B_SYSTEM_DIRECTORY` (`/usr/lib/kanso`) is the system code
root. It is not a parent of `/usr/share/kanso` or `/etc/kanso`; do not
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
| `B_TRASH_DIRECTORY` | `$XDG_DATA_HOME/Trash` (not under `kanso/`) |
| `B_SYSTEM_DIRECTORY`, `B_BEOS_SYSTEM_DIRECTORY`, `B_SYSTEM_LIB_DIRECTORY` | `/usr/lib/kanso` |
| `B_SYSTEM_ADDONS_DIRECTORY` | `/usr/lib/kanso/add-ons` |
| `B_SYSTEM_BOOT_DIRECTORY` | `/usr/lib/kanso/boot` |
| `B_SYSTEM_SERVERS_DIRECTORY` | `/usr/lib/kanso/servers` |
| `B_SYSTEM_BIN_DIRECTORY` | `/usr/lib/kanso/bin` |
| `B_SYSTEM_NONPACKAGED_DIRECTORY` | `/usr/lib/kanso/non-packaged` |
| `B_SYSTEM_NONPACKAGED_ADDONS_DIRECTORY` | `/usr/lib/kanso/non-packaged/add-ons` |
| `B_SYSTEM_NONPACKAGED_TRANSLATORS_DIRECTORY` | `/usr/lib/kanso/non-packaged/add-ons/Translators` |
| `B_SYSTEM_NONPACKAGED_MEDIA_NODES_DIRECTORY` | `/usr/lib/kanso/non-packaged/add-ons/media` |
| `B_SYSTEM_NONPACKAGED_BIN_DIRECTORY` | `/usr/lib/kanso/non-packaged/bin` |
| `B_SYSTEM_NONPACKAGED_LIB_DIRECTORY` | `/usr/lib/kanso/non-packaged/lib` |
| `B_PACKAGE_LINKS_DIRECTORY` | `/usr/lib/kanso/package-links` |
| `B_SYSTEM_FONTS_DIRECTORY` | `/usr/share/kanso/fonts` |
| `B_SYSTEM_DATA_DIRECTORY` | `/usr/share/kanso` |
| `B_SYSTEM_SOUNDS_DIRECTORY` | `/usr/share/kanso/sounds` |
| `B_SYSTEM_DOCUMENTATION_DIRECTORY` | `/usr/share/kanso/documentation` |
| `B_SYSTEM_APPS_DIRECTORY`, `B_APPS_DIRECTORY`, `B_UTILITIES_DIRECTORY` | `/usr/share/kanso/apps` |
| `B_SYSTEM_PREFERENCES_DIRECTORY`, `B_PREFERENCES_DIRECTORY` | `/usr/share/kanso/preferences` |
| `B_SYSTEM_DEVELOP_DIRECTORY` | `/usr/share/kanso/develop` |
| `B_SYSTEM_HEADERS_DIRECTORY` | `/usr/share/kanso/develop/headers` |
| `B_SYSTEM_DESKBAR_DIRECTORY` | `/usr/share/kanso/deskbar/menu` |
| `B_SYSTEM_PACKAGES_DIRECTORY` | `/usr/share/kanso/packages` |
| `B_SYSTEM_TRANSLATORS_DIRECTORY` | `/usr/share/kanso/add-ons/Translators` |
| `B_SYSTEM_MEDIA_NODES_DIRECTORY` | `/usr/share/kanso/add-ons/media` |
| `B_SYSTEM_NONPACKAGED_DATA_DIRECTORY` | `/usr/share/kanso/non-packaged` |
| `B_SYSTEM_NONPACKAGED_FONTS_DIRECTORY` | `/usr/share/kanso/non-packaged/fonts` |
| `B_SYSTEM_NONPACKAGED_SOUNDS_DIRECTORY` | `/usr/share/kanso/non-packaged/sounds` |
| `B_SYSTEM_NONPACKAGED_DOCUMENTATION_DIRECTORY` | `/usr/share/kanso/non-packaged/documentation` |
| `B_SYSTEM_NONPACKAGED_HEADERS_DIRECTORY` | `/usr/share/kanso/non-packaged/develop/headers` |
| `B_SYSTEM_NONPACKAGED_DEVELOP_DIRECTORY` | `/usr/share/kanso/non-packaged/develop` |
| `B_BEOS_ETC_DIRECTORY`, `B_SYSTEM_ETC_DIRECTORY`, `B_SYSTEM_SETTINGS_DIRECTORY` | `/etc/kanso` |
| `B_SYSTEM_LOG_DIRECTORY` | `/var/log/kanso` |
| `B_SYSTEM_SPOOL_DIRECTORY` | `/var/spool/kanso` |
| `B_SYSTEM_TEMP_DIRECTORY` | `/tmp` |
| `B_SYSTEM_VAR_DIRECTORY` | `/var/lib/kanso` |
| `B_SYSTEM_CACHE_DIRECTORY` | `/var/cache/kanso` |
| `B_USER_DIRECTORY` | `$HOME` |
| `B_USER_CONFIG_DIRECTORY`, `B_USER_SETTINGS_DIRECTORY` | `$XDG_CONFIG_HOME/kanso` |
| `B_USER_ETC_DIRECTORY` | `$XDG_CONFIG_HOME/kanso/etc` |
| `B_USER_DESKBAR_DIRECTORY` | `$XDG_CONFIG_HOME/kanso/deskbar/menu` |
| `B_USER_PRINTERS_DIRECTORY` | `$XDG_CONFIG_HOME/kanso/printers` |
| `B_USER_BOOT_DIRECTORY` | `$XDG_CONFIG_HOME/kanso/boot` |
| `B_USER_CACHE_DIRECTORY` | `$XDG_CACHE_HOME/kanso` |
| `B_USER_LOG_DIRECTORY` | `$XDG_STATE_HOME/kanso/log` |
| `B_USER_SPOOL_DIRECTORY` | `$XDG_STATE_HOME/kanso/spool` |
| `B_USER_VAR_DIRECTORY` | `$XDG_STATE_HOME/kanso` |
| `B_USER_DATA_DIRECTORY` | `$XDG_DATA_HOME/kanso` |
| `B_USER_ADDONS_DIRECTORY` | `$XDG_DATA_HOME/kanso/add-ons` |
| `B_USER_FONTS_DIRECTORY` | `$XDG_DATA_HOME/kanso/fonts` |
| `B_USER_LIB_DIRECTORY` | `$XDG_DATA_HOME/kanso/lib` |
| `B_USER_SOUNDS_DIRECTORY` | `$XDG_DATA_HOME/kanso/sounds` |
| `B_USER_PACKAGES_DIRECTORY` | `$XDG_DATA_HOME/kanso/packages` |
| `B_USER_DEVELOP_DIRECTORY` | `$XDG_DATA_HOME/kanso/develop` |
| `B_USER_HEADERS_DIRECTORY` | `$XDG_DATA_HOME/kanso/develop/headers` |
| `B_USER_DOCUMENTATION_DIRECTORY` | `$XDG_DATA_HOME/kanso/documentation` |
| `B_USER_SERVERS_DIRECTORY` | `$XDG_DATA_HOME/kanso/servers` |
| `B_USER_APPS_DIRECTORY` | `$XDG_DATA_HOME/kanso/apps` |
| `B_USER_BIN_DIRECTORY` | `$XDG_DATA_HOME/kanso/bin` |
| `B_USER_PREFERENCES_DIRECTORY` | `$XDG_DATA_HOME/kanso/preferences` |
| `B_USER_TRANSLATORS_DIRECTORY` | `$XDG_DATA_HOME/kanso/add-ons/Translators` |
| `B_USER_MEDIA_NODES_DIRECTORY` | `$XDG_DATA_HOME/kanso/add-ons/media` |
| `B_USER_NONPACKAGED_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged` |
| `B_USER_NONPACKAGED_ADDONS_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/add-ons` |
| `B_USER_NONPACKAGED_TRANSLATORS_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/add-ons/Translators` |
| `B_USER_NONPACKAGED_MEDIA_NODES_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/add-ons/media` |
| `B_USER_NONPACKAGED_BIN_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/bin` |
| `B_USER_NONPACKAGED_DATA_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/data` |
| `B_USER_NONPACKAGED_FONTS_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/fonts` |
| `B_USER_NONPACKAGED_SOUNDS_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/sounds` |
| `B_USER_NONPACKAGED_DOCUMENTATION_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/documentation` |
| `B_USER_NONPACKAGED_LIB_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/lib` |
| `B_USER_NONPACKAGED_HEADERS_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/develop/headers` |
| `B_USER_NONPACKAGED_DEVELOP_DIRECTORY` | `$XDG_DATA_HOME/kanso/non-packaged/develop` |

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
| installation location | `$XDG_DATA_HOME/kanso/non-packaged` | `$XDG_DATA_HOME/kanso` | `/usr/lib/kanso/non-packaged` | `/usr/lib/kanso` |
| add-ons | `…/add-ons%` | `…/add-ons%` | `/usr/lib/kanso/non-packaged/add-ons%` | `/usr/lib/kanso/add-ons%` |
| apps | `…/apps` | `…/apps` | `/usr/share/kanso/non-packaged/apps` | `/usr/share/kanso/apps` |
| bin | `…/bin%` | `…/bin%` | `/usr/lib/kanso/non-packaged/bin%` | `/usr/lib/kanso/bin%` |
| boot | `$XDG_CONFIG_HOME/kanso/non-packaged/boot` | `$XDG_CONFIG_HOME/kanso/boot` | `/usr/lib/kanso/non-packaged/boot` | `/usr/lib/kanso/boot` |
| cache | `$XDG_CACHE_HOME/kanso/non-packaged` | `$XDG_CACHE_HOME/kanso` | `/var/cache/kanso/non-packaged` | `/var/cache/kanso` |
| data | `…/data` | `$XDG_DATA_HOME/kanso` | `/usr/share/kanso/non-packaged` | `/usr/share/kanso` |
| develop | `…/develop` | `…/develop` | `/usr/share/kanso/non-packaged/develop` | `/usr/share/kanso/develop` |
| develop lib | `…/develop/lib%` | `…/develop/lib%` | `/usr/share/kanso/non-packaged/develop/lib%` | `/usr/share/kanso/develop/lib%` |
| documentation | `…/documentation` | `…/documentation` | `/usr/share/kanso/non-packaged/documentation` | `/usr/share/kanso/documentation` |
| etc | `$XDG_CONFIG_HOME/kanso/non-packaged/etc` | `$XDG_CONFIG_HOME/kanso/etc` | `/etc/kanso/non-packaged` | `/etc/kanso` |
| fonts | `…/fonts` | `…/fonts` | `/usr/share/kanso/non-packaged/fonts` | `/usr/share/kanso/fonts` |
| headers | `…/develop/headers%` | `…/develop/headers%` | `/usr/share/kanso/non-packaged/develop/headers%` | `/usr/share/kanso/develop/headers%` |
| lib | `…/lib%` | `…/lib%` | `/usr/lib/kanso/non-packaged/lib%` | `/usr/lib/kanso%` |
| log | `$XDG_STATE_HOME/kanso/non-packaged/log` | `$XDG_STATE_HOME/kanso/log` | `/var/log/kanso/non-packaged` | `/var/log/kanso` |
| media nodes | `…/add-ons%/media` | `…/add-ons%/media` | `/usr/lib/kanso/non-packaged/add-ons%/media` | `/usr/share/kanso/add-ons%/media` |
| packages | `…/packages` | `…/packages` | `/usr/share/kanso/non-packaged/packages` | `/usr/share/kanso/packages` |
| preferences | `…/preferences` | `…/preferences` | `/usr/share/kanso/non-packaged/preferences` | `/usr/share/kanso/preferences` |
| servers | `…/servers` | `…/servers` | `/usr/lib/kanso/non-packaged/servers` | `/usr/lib/kanso/servers` |
| settings | `$XDG_CONFIG_HOME/kanso/non-packaged` | `$XDG_CONFIG_HOME/kanso` | `/etc/kanso/non-packaged` | `/etc/kanso` |
| sounds | `…/sounds` | `…/sounds` | `/usr/share/kanso/non-packaged/sounds` | `/usr/share/kanso/sounds` |
| spool | `$XDG_STATE_HOME/kanso/non-packaged/spool` | `$XDG_STATE_HOME/kanso/spool` | `/var/spool/kanso/non-packaged` | `/var/spool/kanso` |
| translators | `…/add-ons%/Translators` | `…/add-ons%/Translators` | `/usr/lib/kanso/non-packaged/add-ons%/Translators` | `/usr/share/kanso/add-ons%/Translators` |
| var | `$XDG_STATE_HOME/kanso/non-packaged` | `$XDG_STATE_HOME/kanso` | `/var/lib/kanso/non-packaged` | `/var/lib/kanso` |

`…` is `$XDG_DATA_HOME/kanso/non-packaged` in the user non-packaged column and
`$XDG_DATA_HOME/kanso` in the user column. `%` is an empty string for
`x86_64` and `/<arch>` otherwise, so media and translators become
`add-ons/<arch>/media` and `add-ons/<arch>/Translators`.

`find_path` picks one of those four slots by the longest installation prefix
of the image path. Prefixes, non-packaged before packaged:

- user non-packaged: `$XDG_DATA_HOME/kanso/non-packaged`, `$XDG_CONFIG_HOME/kanso/non-packaged`, `$XDG_CACHE_HOME/kanso/non-packaged`, `$XDG_STATE_HOME/kanso/non-packaged`
- user: the same homes without `non-packaged`
- system non-packaged: `/usr/lib/kanso/non-packaged`, `/usr/share/kanso/non-packaged`, `/etc/kanso/non-packaged`, `/var/lib/kanso/non-packaged`, `/var/cache/kanso/non-packaged`, `/var/log/kanso/non-packaged`, `/var/spool/kanso/non-packaged`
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

Kanso typed attributes are stored as Linux extended attributes. This is
the build-libroot format from `fs_attr_xattr.h` and `fs_attr_untyped.cpp`
(the non-hex name mangling).

- Namespace: every attribute is one xattr whose name starts with
  `user.kanso.` (11 bytes). Names outside that prefix are ignored when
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
- Payload cap in libkanso is `kMaxAttributeLength` (10240 * 4). A stored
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
