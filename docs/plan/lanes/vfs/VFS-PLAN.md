# VFS Implementation Plan — Master Overview

**Created**: 2026-12-09
**Related**: `VFS-SHORTCOMINGS.md` (this directory), `~/Ailang-OS/docs/aos/SANDBOX_JAIL.md`, `~/Ailang-OS/docs/aos/phase1-rls-pgcrypto-login.md`
**Source**: `src/kanso/vfs/` — FileTree.ailang, UUIDStore.ailang, Schema.ailang, Library.PostgreSQL_Complete.ailang
**Canonical PG library**: changes to `src/kanso/vfs/Library.PostgreSQL_Complete.ailang` propagate back to `~/Ailang-Self-Hosting-/Librarys/`

---

## Goal

Finish the UUID filesystem so it replaces the broken xattr boot path for file metadata. Deliver a working multi-user VFS with shared folders, private folders, and sandboxed foreign ELF access. No FUSE. The interface is the AILang FileTree API, published via LinkagePool for C callers. libkanso routes BFile, BNode, BDirectory, and BQuery for a VFS file through that pool. Host files stay on xattrs. The only kernel fragment is `CONFIG_OVERLAY_FS`, and v1 does not mount an overlay.

## Architecture (no FUSE)

FUSE was in the original VFS doc because static binaries call `open()`. But:

- Auckland/AILang apps call FileTree (PG + blobs) directly. No kernel mount.
- Ported Kanso apps call BFile/BNode/BQuery through libkanso. libkanso is the interception point — it can route to PG instead of syscalls. No kernel mount.
- Foreign ELFs (Chrome, grok) are sandboxed at `/data/sandboxes/`. They never see user documents. No kernel mount.

No caller in this architecture requires a kernel-mounted filesystem to access user documents. FUSE is omitted. If a caller appears that needs it, FUSE can be added later without changing the schema or the API.

## Three phases

| Phase | Scope | Blocked by |
|-------|-------|-----------|
| **1 — Paths work** | Shared/user/sandbox folders, file attributes, attribute queries, package activation | Nothing |
| **2 — Security model** | Admin/user/sandbox roles, capabilities table, session principal, RLS | Phase 1 |
| **3 — Encryption** | Blob encryption, per-user keys, login handoff as key source | Phase 2, still deferred |

Phase 1, the AILang half of Phase 2, the libkanso file backend, and the sandbox jail are in this tree. Schema installs pgcrypto, the boot roles, row security, capabilities, and the visibility rules. Init bootstraps that schema, writes `/run/kanso/sandboxes.tab`, and reconnects as `display_server` with `SET ROLE ailang_system_role`. The service daemon does the same `SET ROLE`. libkanso keeps xattrs for host files and calls the FileTree linkage pool for a VFS file. `load_image` jails a binary listed in that catalog with a mount namespace and `pivot_root`. v1 does not mount an overlay. `linux-sandbox.fragment` turns `CONFIG_OVERLAY_FS` on for a later writable layer. `CONFIG_USER_NS` and `CONFIG_FUSE_FS` stay off. The design writeups are still `phase1-rls-pgcrypto-login.md` and `phase2-luks-secure-boot.md`. Encryption stays deferred.

## Phase 1 chunks

| Chunk | Doc | Depends on | Delivers |
|-------|-----|-----------|----------|
| **A** | `VFS-A-PG-PARAMS.md` | Nothing | `PG_QueryParams` — parameterized queries in the PG wire protocol library. BYTEA bind support. Fixes SQL injection in FileTree. Benefits all AILang projects that use PG. |
| **B** | `VFS-B-FILE-ATTRIBUTES.md` | A | `file_attributes` table. `FileTree_SetAttr`, `FileTree_GetAttr`, `FileTree_ListAttrs`, `FileTree_RemoveAttr`. No size cap — PG TOAST handles it. |
| **C** | `VFS-C-FOLDER-LAYOUT.md` | Nothing (parallel with A) | `/shared/`, `/users/{name}/`, `/sandboxes/{id}/` in the `files` tree. `Schema_CreateUser`, `Schema_CreateSandbox`. Seed data for the standard shared folders. |
| **D** | `VFS-D-INDEXES-QUERIES.md` | B | `attribute_indexes` table. `fs_create_index` as DDL. Query engine: SQL against `file_attributes` with real indexes. LISTEN/NOTIFY triggers for live query updates. |
| **E** | `VFS-E-PACKAGE-ACTIVATION.md` | B | `package_files` table. Atomic install/remove as PG transactions. hpkg stays the download format. libsolv stays the solver. |

## Parallel lanes

```
Time →

A: PG_QueryParams ─────────┐
                            ├──→ B: file_attributes ──→ D: indexes + queries
C: folder layout ───────────┘                      └──→ E: package activation
```

A and C can start immediately in parallel. B needs A (parameterized queries). D and E need B (attribute table). D and E can run in parallel with each other.

## What stays unchanged

- **KansoPorts plan** (`G34-PORTS-kansoports-hpkg-vfs.md`) — not amended here
- **xattr boot path** — stays for host files. A VFS file goes through the FileTree linkage pool
- **Sandbox jail** — v1 is the mount namespace in `load_image`. It does not mount an overlay. A per-sandbox uid and a postgres connection passed in from the launcher are not in this tree. FUSE stays out
- **Kernel config** — `linux-sandbox.fragment` sets `CONFIG_OVERLAY_FS` for a later writable layer. `CONFIG_USER_NS` and `CONFIG_FUSE_FS` stay off. v1 does not need a new kernel. The image kernel built on 2026-12-10 does not have overlay until the next image build

## Security model preview (Phase 2)

When Phase 1 is done, the folder structure and attributes work but have no access control. Phase 2 adds:

- **Admin (sudo)**: sees everything — god mode
- **Users**: see their own `/users/{name}/` plus `/shared/`. Cannot see other users' private folders
- **Sandboxed processes**: see only `/sandboxes/{id}/private/` plus controlled read/write to `/shared/` (or a subset). Anything that touches the internet is untrusted — sandbox it and give it the smallest folder possible
- **Capabilities table**: `(session, object, verb)` as designed in `SANDBOX_JAIL.md`
- **RLS**: the policies from `phase1-rls-pgcrypto-login.md`, applied to `files` and `file_attributes`

## Encryption preview (Phase 3)

When Phase 2 is done, the security model enforces who sees what. Phase 3 encrypts the data at rest:

- Blob encryption with per-user keys
- The login handoff from `phase1-rls-pgcrypto-login.md` becomes the key source
- LUKS partition from `phase2-luks-secure-boot.md`
- TPM and hardware key (Gowin FPGA) from the unlock order

## Implementation language

AILang. The compiler runs on Linux. FileTree.ailang and Schema.ailang are the starting point. If C callers need FileTree functions, publish symbols via LinkagePool — this is proven and works. The PG library addition (Chunk A) benefits all AILang projects.

## Test strategy

Each chunk has a `Test*.ailang` file. `TestFileTree.ailang` already exists. Each new chunk extends it or adds a new test file. The test connects to PG, exercises the new functions, and verifies the results. No external test framework — the pattern is the same as `TestFileTree`, `TestSchema`, `TestLogin`, `TestInit`.

## Dispatch order

Review each chunk doc. Dispatch in order: A first (or A+C in parallel), then B, then D+E in parallel. Each chunk is a reviewable, testable unit that can be pushed to the machine and tested in QEMU before the next chunk starts.
