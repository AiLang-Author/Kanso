# VFS Implementation Plan — Master Overview

**Created**: 2026-12-09
**Related**: `VFS-SHORTCOMINGS.md` (this directory), `~/Ailang-OS/docs/aos/SANDBOX_JAIL.md`, `~/Ailang-OS/docs/aos/phase1-rls-pgcrypto-login.md`
**Source**: `src/kanso/vfs/` — FileTree.ailang, UUIDStore.ailang, Schema.ailang, Library.PostgreSQL_Complete.ailang
**Canonical PG library**: changes to `src/kanso/vfs/Library.PostgreSQL_Complete.ailang` propagate back to `~/Ailang-Self-Hosting-/Librarys/`

---

## Goal

Finish the UUID filesystem so it replaces the broken xattr boot path for file metadata. Deliver a working multi-user VFS with shared folders, private folders, and sandboxed foreign ELF access. No FUSE. No new kernel config. The interface is the AILang FileTree API, published via LinkagePool for C callers. libkanso (Kanso) integrates at the BFile/BNode/BQuery level by talking to PG directly — that is a Kanso-side task, not part of this plan.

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

Phase 1 and the AILang half of Phase 2 are in `src/kanso/vfs` and wired from Init. Schema installs pgcrypto, the boot roles, row security, capabilities, and the visibility rules. Init bootstraps that schema and reconnects as `display_server` with `SET ROLE ailang_system_role`. The service daemon does the same `SET ROLE`. The design writeups are still `phase1-rls-pgcrypto-login.md` and `phase2-luks-secure-boot.md`. Encryption stays deferred. The libkanso Postgres file backend and the pivot_root jail are C++ and are not in this tree.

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
- **xattr boot path** — stays in place until Phase 1 is complete and tested. Apps being ported continue to use xattrs until the VFS backend is wired into libkanso
- **Sandbox jail** — v0 (convention, not confinement) stays. v1 (mount namespace) and v2 (the now-removed FUSE projection) are deferred to Phase 2
- **Kernel config** — no rebuild needed. `CONFIG_FUSE_FS`, `CONFIG_USER_NS`, `CONFIG_OVERLAY_FS` stay unset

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
