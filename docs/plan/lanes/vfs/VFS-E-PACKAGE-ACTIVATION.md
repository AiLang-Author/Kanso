# Chunk E: Package Activation — Atomic Install/Remove

**Depends on**: B (file_attributes)
**Blocks**: Nothing directly
**Scope**: `Schema.ailang`, `FileTree.ailang` (new package functions), `TestPackageActivation.ailang` (new)

---

## Problem

Haiku's packagefs makes a package's files appear atomically when the package is activated. The files are inside the hpkg, and packagefs mounts them into the visible tree. Deactivation removes them atomically. A failed install leaves no half-visible files.

Today, `packages` is a one-row catalog (`name`, `version`, `binary_path`, `installed`, `depends_on`). It records that a package exists. It does not record what files the package provides, and there is no atomic visibility boundary.

The VFS needs: (1) a record of which files belong to a package, and (2) a PG transaction that makes all of them visible at once.

## Design

### hpkg stays the download format

The `.hpkg` file is what gets downloaded and what libsolv reasons about. libsolv (`src/kits/package/solver/libsolv` in the Haiku tree) stays the solver. It decides which packages to install/remove. The VFS does not become a solver.

### Activation is a PG transaction

When libsolv says "activate package X":

1. Read the hpkg's file list (hpkg is a compressed archive with a TOC — this is existing code in the Haiku package kit)
2. In a single PG transaction:
   - Insert rows into `files` for each file/directory the package provides
   - Insert rows into `file_attributes` for each file's attributes (icons, MIME types, etc.)
   - Insert rows into `package_files` mapping package → file ids
   - Update `packages.installed = true`
3. COMMIT makes everything visible at once

If any step fails, ROLLBACK leaves no half-installed state.

### Deactivation is the reverse

1. In a single PG transaction:
   - Delete rows from `files` where the file belongs to this package (CASCADE removes attributes)
   - Delete rows from `package_files`
   - Update `packages.installed = false`
2. COMMIT removes everything at once

### Package payloads stay real files

The hpkg payload (the actual binary, shared libraries, data files) lives on the host filesystem. These are not `files` rows with blobs in `/data/blobs/`. They are real files the kernel can `mmap`.

The VFS entry is **metadata**: the name, the directory tree position, the attributes (icons, MIME type, app signature). The binary content lives at `packages.binary_path` on the host filesystem, inside the package's installed location (e.g., `/usr/lib/renku/apps/StyledEdit` or `/system/bin/Terminal`).

This is the doc/payload split from the VFS shortcomings document: user documents are rows and blobs. Package payloads and program-private caches stay real files.

## Schema

### package_files table

```sql
CREATE TABLE IF NOT EXISTS package_files (
    package_name TEXT NOT NULL REFERENCES packages(name) ON DELETE CASCADE,
    file_id      BIGINT NOT NULL REFERENCES files(id) ON DELETE CASCADE,
    file_path    TEXT NOT NULL,
    PRIMARY KEY (package_name, file_id)
);

CREATE INDEX IF NOT EXISTS idx_pkgfiles_pkg ON package_files(package_name);
CREATE INDEX IF NOT EXISTS idx_pkgfiles_file ON package_files(file_id);
```

- `package_name`: which package owns this file
- `file_id`: the `files.id` row
- `file_path`: the path within the package's namespace (e.g., `/system/bin/StyledEdit`). Stored for debugging and for reconstructing the tree if needed. The authoritative location is the `files` tree.
- `ON DELETE CASCADE` on both foreign keys: deleting a package's catalog row cleans up `package_files`, and deleting a file row cleans up its package mapping.

### packages table additions

Add columns to `packages` (via `ALTER TABLE ADD COLUMN IF NOT EXISTS` in `Schema_Bootstrap`):

```sql
ALTER TABLE packages ADD COLUMN IF NOT EXISTS hpkg_path TEXT;
ALTER TABLE packages ADD COLUMN IF NOT EXISTS file_count INTEGER DEFAULT 0;
ALTER TABLE packages ADD COLUMN IF NOT EXISTS activated_at BIGINT DEFAULT 0;
```

- `hpkg_path`: where the downloaded hpkg file lives on the host filesystem
- `file_count`: how many files the package provides (for display/progress)
- `activated_at`: timestamp of last activation

## New functions

### FileTree_BeginTransaction / FileTree_Commit / FileTree_Rollback

PG transaction control. These send `BEGIN`, `COMMIT`, `ROLLBACK` via `PG_Query`.

```
FileTree_BeginTransaction(conn)   → PG_Query(conn, "BEGIN")
FileTree_Commit(conn)             → PG_Query(conn, "COMMIT")
FileTree_Rollback(conn)           → PG_Query(conn, "ROLLBACK")
```

These are general-purpose and useful beyond package activation.

### FileTree_ActivatePackage

```
FileTree_ActivatePackage(conn, package_name, file_entries, entry_count)
```

- `file_entries`: array of (path, type, attr_name, attr_type_code, attr_value, attr_len) tuples describing the package's file tree
- Wraps everything in a BEGIN/COMMIT:
  1. Walk the file entries
  2. For each directory: `FileTree_CreateDir` or resolve if it exists
  3. For each file: create the `files` row (no blob — these are metadata entries pointing to host files)
  4. For each attribute: `FileTree_SetAttr`
  5. For each file: `INSERT INTO package_files`
  6. `UPDATE packages SET installed=true, file_count=$2, activated_at=$3 WHERE name=$1`
  7. COMMIT
- On any error: ROLLBACK, return -1

### FileTree_DeactivatePackage

```
FileTree_DeactivatePackage(conn, package_name)
```

1. BEGIN
2. `SELECT file_id FROM package_files WHERE package_name=$1`
3. For each file_id: `FileTree_Delete(conn, file_id)` (CASCADE removes attributes and package_files rows)
4. `UPDATE packages SET installed=false WHERE name=$1`
5. COMMIT
- On error: ROLLBACK, return -1

### FileTree_PackageFiles

```
FileTree_PackageFiles(conn, package_name)
```

List all files belonging to a package:

```sql
SELECT pf.file_id, pf.file_path, f.name, f.type
FROM package_files pf
JOIN files f ON f.id = pf.file_id
WHERE pf.package_name = $1
ORDER BY pf.file_path
```

Returns a PG result set.

## hpkg → file_entries conversion

This is **not** implemented in this chunk. The hpkg reader is existing Haiku code (C++ in `src/kits/package/hpkg/`). Converting its output to the `file_entries` format that `FileTree_ActivatePackage` consumes is a Renku-side integration task. For testing, `TestPackageActivation.ailang` constructs file_entries manually.

What matters here is that the VFS side (the PG transaction, the files rows, the package_files mapping) works correctly.

## Relationship to existing packages table

The existing `packages` seed data (services table, applets, etc.) is not changed. The `installed` column already exists. The new columns are additive. Existing seeded packages (chrome, grok, etc.) keep their rows. They were not activated through this mechanism (they're foreign ELFs with host-side binaries), and their `package_files` set is empty. That's fine — `package_files` only tracks files the VFS manages.

## Test

`TestPackageActivation.ailang`:

1. Create a mock package entry in `packages`
2. Build a manual file_entries array: 2 directories, 3 files, each with a `BEOS:TYPE` attribute
3. `FileTree_ActivatePackage` — verify all files, attributes, and package_files rows exist
4. Verify `packages.installed = true` and `file_count = 5`
5. `FileTree_PackageFiles` — verify the list matches
6. `FileTree_DeactivatePackage` — verify all files, attributes, and package_files rows are gone
7. Verify `packages.installed = false`
8. Test failure mid-activation (e.g., duplicate file name): verify ROLLBACK leaves no partial state
9. Activate, then activate again (idempotent or error — decide and test)

## Acceptance criteria

1. `package_files` table exists after bootstrap
2. `FileTree_ActivatePackage` inserts all files, attributes, and mappings in one transaction
3. `FileTree_DeactivatePackage` removes everything in one transaction
4. A failed activation leaves no partial state (ROLLBACK)
5. Transaction functions (BEGIN/COMMIT/ROLLBACK) work for general use
6. `FileTree_PackageFiles` returns the correct file list
7. CASCADE deletes work (deleting a file removes its package_files row; deleting a package removes its package_files rows)
8. Tests pass

## Not in scope

- Reading hpkg files (Renku/C++ side)
- libsolv integration (Renku/C++ side)
- Downloading packages (network layer)
- Package signing/verification (Phase 2 security)
