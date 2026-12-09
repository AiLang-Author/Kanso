# Chunk C: Shared / User / Sandbox Folder Layout

**Depends on**: Nothing (can run parallel with A)
**Blocks**: Nothing directly (but Phase 2 security model assumes this structure)
**Scope**: `Schema.ailang`, `FileTree.ailang`

---

## Problem

The `files` tree currently has a flat skeleton: `/`, `/home`, `/home/bob`, `/system`, `/system/bin`, `/data`, `/tmp`. This is a single-user layout with no concept of shared space, per-user private folders, or sandbox shared/private boundaries.

The security model (Phase 2) needs a folder structure that maps cleanly to access control rules: admin sees everything, users see their own folder plus shared, sandboxed processes see only their scratch and a window into shared.

## Folder structure

```
/                               root (exists, id=1)
├── shared/                     everyone can read/write (Phase 2 adds per-subfolder ACLs)
│   ├── Downloads/
│   ├── Documents/
│   ├── Videos/
│   ├── Music/
│   └── Pictures/
├── users/
│   ├── john/                   private — only john and admin
│   │   ├── Documents/
│   │   ├── Downloads/
│   │   ├── Desktop/
│   │   └── Projects/
│   └── jim/                    private — only jim and admin
│       ├── Documents/
│       ├── Downloads/
│       ├── Desktop/
│       └── Projects/
├── sandboxes/                  quarantine roots (exists, seeded by Schema today)
│   ├── chrome/
│   │   ├── private/            program cache, profile — wiped on uninstall
│   │   └── shared/             controlled view of /shared/ (Phase 2: capability-gated)
│   └── grok/
│       ├── private/
│       └── shared/
├── system/                     (exists)
│   └── bin/                    (exists)
├── data/                       (exists) — blobs live under /data/blobs/
└── tmp/                        (exists)
```

## Changes to Schema.ailang

### New seed directories

Add to `Schema_SeedData`:

```sql
-- /shared and its standard subdirectories
INSERT INTO files (parent_id, name, type) SELECT 1, 'shared', 'dir'
    WHERE NOT EXISTS (SELECT 1 FROM files WHERE parent_id=1 AND name='shared');

-- Then for each: Downloads, Documents, Videos, Music, Pictures
-- Parent is the shared dir's id
INSERT INTO files (parent_id, name, type)
    SELECT f.id, 'Downloads', 'dir' FROM files f
    WHERE f.name='shared' AND f.parent_id=1
    AND NOT EXISTS (SELECT 1 FROM files WHERE parent_id=f.id AND name='Downloads');
-- ... repeat for Documents, Videos, Music, Pictures

-- /users (container for per-user home dirs)
INSERT INTO files (parent_id, name, type) SELECT 1, 'users', 'dir'
    WHERE NOT EXISTS (SELECT 1 FROM files WHERE parent_id=1 AND name='users');
```

### Remove /home/bob

The old `/home/bob` is a relic of the single-user layout. Replace it:

- `/home` stays (or is removed — it's unused by any code except the seed)
- `/home/bob` is not seeded. The user's home is `/users/bob/`
- If `/home` has no other purpose, remove it from the seed. `SANDBOX_JAIL.md` says "Linux `/home/bob` stays an empty traditional dir for DropPriv uid lookup" — that's the host filesystem, not the VFS tree. The VFS tree is a separate namespace.

Decision: **keep `/home` in the VFS seed** but do not create `/home/bob`. It's a compatibility courtesy. The real user home is `/users/{name}/`.

### Sandbox subdirectories

Today's sandbox seed creates `/data/sandboxes/chrome` and `/data/sandboxes/grok` on the **host filesystem** (via Init.ailang mkdirs). The VFS `sandboxes` table has `root_path` pointing to those host paths.

For the VFS folder layout, also create sandbox entries in the `files` tree so that the VFS has a complete namespace. The VFS sandbox folders are **metadata only** — the actual quarantine bytes live on the host filesystem under `/data/sandboxes/`. The VFS entry records that the sandbox exists and provides the `private/` and `shared/` structure for capability checks in Phase 2.

```sql
-- /sandboxes in the VFS tree (not the same as the host /data/sandboxes/)
INSERT INTO files (parent_id, name, type) SELECT 1, 'sandboxes', 'dir'
    WHERE NOT EXISTS (SELECT 1 FROM files WHERE parent_id=1 AND name='sandboxes');
```

Sandbox subdirectories are created by `Schema_CreateSandbox`, not hardcoded in the seed.

## New functions

### Schema_CreateUser

```
Schema_CreateUser(conn, username)
```

Creates a user's home directory tree in the VFS:

1. Resolve `/users/` to get the parent id
2. `FileTree_CreateDir(conn, users_id, username)` → user home id
3. Create standard subdirectories: `Documents`, `Downloads`, `Desktop`, `Projects`
4. Optionally link the user to `users.home_dir_id` (the `users` table has this column, currently unused)

Returns the user's home directory id, or 0 on error.

Called when a new user account is created. The seed data calls it for the default user (`user`).

### Schema_CreateSandbox

```
Schema_CreateSandbox(conn, sandbox_id, package)
```

Creates a sandbox's VFS entry:

1. Resolve `/sandboxes/` to get the parent id
2. `FileTree_CreateDir(conn, sandboxes_id, sandbox_id)` → sandbox root id
3. Create `private/` and `shared/` subdirectories

Also inserts/updates the `sandboxes` table row (as today). Returns 0 on success.

Called by Schema_SeedData for chrome and grok, and later by the package installer for new foreign ELF packages.

## Seed data changes summary

| Old seed | New seed |
|----------|----------|
| `/` (id=1) | `/` (id=1) — unchanged |
| `/home` | `/home` — kept, no `/home/bob` |
| `/system`, `/system/bin` | unchanged |
| `/data` | unchanged |
| `/tmp` | unchanged |
| — | `/shared/` with `Downloads`, `Documents`, `Videos`, `Music`, `Pictures` |
| — | `/users/` |
| — | `/users/user/` with `Documents`, `Downloads`, `Desktop`, `Projects` (via Schema_CreateUser) |
| — | `/sandboxes/` |
| — | `/sandboxes/chrome/` with `private/`, `shared/` (via Schema_CreateSandbox) |
| — | `/sandboxes/grok/` with `private/`, `shared/` (via Schema_CreateSandbox) |

## Why this structure

- **`/shared/`** is the communal space. If john saves a file to `/shared/Documents/`, jim can open it. Chrome (sandboxed) can be granted read access to `/shared/Downloads/` so a downloaded file is visible to the user.
- **`/users/{name}/`** is private. John cannot see jim's files. Admin can see both. This maps directly to RLS policies in Phase 2: `WHERE owner_role = current_user OR is_admin`.
- **`/sandboxes/{id}/private/`** is program scratch that the user never browses. Chrome's cache, grok's auth token. Wiped on uninstall.
- **`/sandboxes/{id}/shared/`** is the capability-gated window. In Phase 2, a capability row says "sandbox chrome can read /shared/Downloads/" and the VFS enforces it. For now (Phase 1), the directory exists but no enforcement is in place.

## Test

Extend `TestSchema.ailang`:

1. Run `Schema_Bootstrap`
2. Verify `/shared/` and all five subdirectories exist via `FileTree_Resolve`
3. Verify `/users/` exists
4. Call `Schema_CreateUser(conn, "testuser")`
5. Verify `/users/testuser/Documents/` etc. exist
6. Call `Schema_CreateSandbox(conn, "testbox", "testpkg")`
7. Verify `/sandboxes/testbox/private/` and `/sandboxes/testbox/shared/` exist
8. Verify `sandboxes` table row was created

## Acceptance criteria

1. `Schema_Bootstrap` creates `/shared/` with five standard subdirectories
2. `Schema_Bootstrap` creates `/users/` and `/sandboxes/`
3. `Schema_CreateUser` creates a full user home directory tree
4. `Schema_CreateSandbox` creates a sandbox VFS entry with `private/` and `shared/`
5. The default user's home is created by the seed
6. The chrome and grok sandboxes are created by the seed (via `Schema_CreateSandbox`)
7. No existing functionality is broken — services, settings, themes, login all still work
8. Tests pass
