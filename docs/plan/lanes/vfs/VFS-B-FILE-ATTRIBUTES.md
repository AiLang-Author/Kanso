# Chunk B: file_attributes Table + FileTree Attribute CRUD

**Depends on**: A (PG_QueryParams)
**Blocks**: D (indexes + queries), E (package activation)
**Scope**: `Schema.ailang`, `FileTree.ailang`, `TestFileTree.ailang`

---

## Problem

Kanso apps (Mail, Tracker, MIME database, Deskbar) store typed attributes on files and query them. The xattr boot path caps at ~4KB per file, 255-byte names, no index, no query, no copy survival, no symlink support. The `files.metadata` text column is unused and cannot hold typed, indexed, per-name attributes.

## Solution

A dedicated `file_attributes` table in PostgreSQL. One row per attribute per file. No size cap — PG TOAST handles large values transparently. Attribute CRUD functions in FileTree.ailang use `PG_QueryParams` from Chunk A.

## Schema

Add to `Schema_Bootstrap` in `Schema.ailang`:

```sql
CREATE TABLE IF NOT EXISTS file_attributes (
    file_id    BIGINT NOT NULL REFERENCES files(id) ON DELETE CASCADE,
    name       TEXT NOT NULL,
    type_code  INTEGER NOT NULL,
    value      BYTEA NOT NULL,
    PRIMARY KEY (file_id, name)
);

CREATE INDEX IF NOT EXISTS idx_fileattr_name ON file_attributes(name);
```

**Column rationale**:

- `file_id BIGINT` — matches `files.id`. `ON DELETE CASCADE` means deleting a file cleans up its attributes automatically. No orphans.
- `name TEXT` — the Kanso attribute name (`BEOS:TYPE`, `MAIL:status`, `META:email`, etc.). No `user.kanso.` prefix — that's a boot-path encoding artifact. No 255-byte cap. Names are what the Kanso API uses.
- `type_code INTEGER` — the `uint32` Kanso type code (`B_STRING_TYPE`, `B_INT32_TYPE`, `B_MIME_STRING_TYPE`, etc.). Stored as a PG integer (signed 32-bit), which covers the full uint32 range when treated as bits. This is the same type code the xattr header stores.
- `value BYTEA` — the raw payload bytes. No size cap in the schema. PG TOAST compresses and stores out-of-line automatically for values over ~2KB. A Mail `MAIL:rawbody` attribute or a large icon attribute just works. The xattr 4KB wall is gone.

**What about the `files.metadata` column?**

It stays. It is not removed (that would be a gratuitous schema migration). It is not repurposed. It was never written by any code and it remains unused. The `file_attributes` table is the attribute store.

## New FileTree functions

All use `PG_QueryParams` / `PG_QueryParamsText` from Chunk A. No string concatenation for values.

### FileTree_SetAttr

```
FileTree_SetAttr(conn, file_id, name, type_code, value, value_len)
```

- Upserts one attribute. If the name already exists on this file, the type code and value are replaced.
- SQL: `INSERT INTO file_attributes (file_id, name, type_code, value) VALUES ($1, $2, $3, $4) ON CONFLICT (file_id, name) DO UPDATE SET type_code = $3, value = $4`
- `$4` is a binary parameter (format=1) carrying the raw payload bytes.
- Returns 0 on success, -1 on error.

### FileTree_GetAttr

```
FileTree_GetAttr(conn, file_id, name, buf, max, type_out)
```

- Reads one attribute's value into `buf` (up to `max` bytes). Writes the type code to the address `type_out`.
- SQL: `SELECT type_code, value FROM file_attributes WHERE file_id=$1 AND name=$2`
- The value comes back as hex-encoded text (`\xDEADBEEF...`) from PG's default BYTEA text representation. Decode in the caller: each pair of hex digits after the `\x` prefix → one byte. This is simple and avoids needing binary result columns in the initial implementation.
- Returns the number of payload bytes written to `buf`, or -1 if the attribute does not exist.

### FileTree_StatAttr

```
FileTree_StatAttr(conn, file_id, name, type_out, size_out)
```

- Gets the type code and payload size of one attribute without reading the value.
- SQL: `SELECT type_code, octet_length(value) AS vsize FROM file_attributes WHERE file_id=$1 AND name=$2`
- `octet_length` on BYTEA returns the byte count. No need to fetch and decode the value.
- Writes type code to `type_out`, size to `size_out`.
- Returns 0 on success, -1 if not found.

### FileTree_ListAttrs

```
FileTree_ListAttrs(conn, file_id)
```

- Returns all attribute names for a file.
- SQL: `SELECT name, type_code, octet_length(value) AS vsize FROM file_attributes WHERE file_id=$1 ORDER BY name`
- Returns PG result set (XArray of HashMaps). Caller iterates and frees with `PG_DestroyResult`.

### FileTree_RemoveAttr

```
FileTree_RemoveAttr(conn, file_id, name)
```

- Deletes one attribute.
- SQL: `DELETE FROM file_attributes WHERE file_id=$1 AND name=$2`
- Returns 0 on success (including "attribute did not exist"), -1 on PG error.

### FileTree_CopyAttrs

```
FileTree_CopyAttrs(conn, src_file_id, dst_file_id)
```

- Copies all attributes from one file to another. This is what `cp` should do, and what the xattr boot path cannot.
- SQL: `INSERT INTO file_attributes (file_id, name, type_code, value) SELECT $2, name, type_code, value FROM file_attributes WHERE file_id=$1 ON CONFLICT (file_id, name) DO UPDATE SET type_code = EXCLUDED.type_code, value = EXCLUDED.value`
- One statement, server-side. No round-trip per attribute.
- Returns 0 on success, -1 on error.

## BYTEA hex decode helper

The PG library returns BYTEA columns as text in `\x` hex format. Add a helper to FileTree (or as a general utility):

```
FT_HexDecode(hex_str, out_buf, max)
```

- Input: `hex_str` pointing to `\xDEAD...` (the PG text representation)
- Skips the leading `\x` (2 bytes)
- Decodes pairs of hex digits into bytes in `out_buf`
- Returns number of bytes decoded, up to `max`

This is ~30 lines of AILang. Each hex digit maps to 0–15 via a lookup or arithmetic.

## Conversion of existing FileTree functions

After Chunk A and B are done, convert the existing FileTree functions to use `PG_QueryParamsText`:

| Function | Current (concat) | New (params) |
|----------|-----------------|--------------|
| `FileTree_Resolve` | `AND name='` + component | `AND name=$2` |
| `FileTree_ListDir` | `WHERE parent_id=` + id | `WHERE parent_id=$1` |
| `FileTree_CreateDir` | `VALUES (` + parent_id + `, '` + name | `VALUES ($1, $2, 'dir')` |
| `FileTree_CreateFile` | Paste parent_id, name, uuid, size | `VALUES ($1, $2, 'file', $3, $4)` |
| `FileTree_ReadFile` | `WHERE id=` + file_id | `WHERE id=$1` |
| `FileTree_GetInfo` | `WHERE id=` + file_id | `WHERE id=$1` |
| `FileTree_Delete` | `WHERE id=` + file_id | `WHERE id=$1` |
| `FileTree_Move` | Paste new_parent, new_name, file_id | `SET parent_id=$1, name=$2 WHERE id=$3` |
| `FileTree_UpdateFile` | Paste size, file_id | `SET blob_size=$1 WHERE id=$2` |

The `FT_Buf*` helpers remain for DDL and schema bootstrap (no user input in those queries).

## Test additions

Extend `TestFileTree.ailang` (or create `TestFileAttributes.ailang`):

1. Create a file via FileTree
2. `SetAttr` with a string attribute (`BEOS:TYPE` = `"text/plain"`, type `B_MIME_STRING_TYPE`)
3. `GetAttr` and verify round-trip
4. `SetAttr` with a binary attribute (raw bytes, type `B_RAW_TYPE`)
5. `GetAttr` binary and verify round-trip
6. `StatAttr` and verify type code + size
7. `ListAttrs` and verify both attributes appear
8. `RemoveAttr` and verify it's gone
9. `CopyAttrs` to a second file, verify both attributes copied
10. Delete the source file, verify CASCADE removed its attributes
11. Set an attribute with a name containing a single quote — must not break
12. Set a large attribute (>4KB) — must succeed where xattr would fail

## Acceptance criteria

1. `file_attributes` table is created by `Schema_Bootstrap`
2. All six FileTree attribute functions work correctly
3. BYTEA values round-trip (write binary, read hex, decode, compare)
4. `ON DELETE CASCADE` cleans up attributes when a file is deleted
5. `CopyAttrs` works in one SQL statement
6. Attributes larger than 4KB work (the xattr wall is gone)
7. Attribute names with special characters (quotes, slashes, unicode) work via parameterized queries
8. All existing FileTree functions are converted to `PG_QueryParamsText`
9. Tests pass
