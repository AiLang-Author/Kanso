# Chunk D: Attribute Indexes + Query Engine

**Depends on**: B (file_attributes)
**Blocks**: Nothing (but Phase 2 librenku integration uses this)
**Scope**: `Schema.ailang`, `FileTree.ailang` (new query functions), `TestFileTreeQuery.ailang` (new)

---

## Problem

Haiku apps call `fs_create_index` to index an attribute name on a volume, then `fs_open_query` to find files matching a predicate on those attributes. On the xattr boot path, there is no index — `query_scan.cpp` walks the entire directory tree reading xattrs. This is O(files × attributes) per query. Mail does this on startup.

The VFS has the data in PostgreSQL. SQL indexes are fast. The missing piece is: (1) a way to record which attribute names are indexed, (2) the actual PG indexes on `file_attributes`, and (3) a query function that runs SQL instead of walking the tree.

## Schema

### attribute_indexes table

```sql
CREATE TABLE IF NOT EXISTS attribute_indexes (
    name       TEXT PRIMARY KEY,
    type_code  INTEGER NOT NULL,
    created_at BIGINT DEFAULT 0
);
```

One row per indexed attribute name. This is the equivalent of BFS's index directory. `fs_create_index("BEOS:TYPE", B_STRING_TYPE)` becomes an INSERT into this table plus a `CREATE INDEX` on `file_attributes`.

### Dynamic PG indexes

When `fs_create_index` is called, create a PG index:

```sql
CREATE INDEX IF NOT EXISTS idx_fileattr_val_<safe_name>
    ON file_attributes (name, value)
    WHERE name = '<attr_name>';
```

This is a **partial index** — it only covers rows where `name` matches. PG's query planner uses it automatically when the query includes `WHERE name = '<attr_name>'`. The index name is derived from the attribute name with non-alphanumeric characters replaced by underscores.

For the common Haiku attributes:

| Attribute | Index name |
|-----------|-----------|
| `BEOS:TYPE` | `idx_fileattr_val_beos_type` |
| `MAIL:status` | `idx_fileattr_val_mail_status` |
| `META:email` | `idx_fileattr_val_meta_email` |
| `BEOS:APP_SIG` | `idx_fileattr_val_beos_app_sig` |

The DDL is generated dynamically. This is the one place where string concatenation into DDL is acceptable (index names are derived from attribute names we control, and the attribute name in the WHERE clause uses a parameterized comparison — the DDL itself is not parameterizable in PG).

## New FileTree functions

### FileTree_CreateIndex

```
FileTree_CreateIndex(conn, attr_name, type_code)
```

1. `INSERT INTO attribute_indexes (name, type_code, created_at) VALUES ($1, $2, <now>) ON CONFLICT DO NOTHING`
2. Build a safe index name from `attr_name` (replace non-alphanumeric with `_`, lowercase)
3. Execute `CREATE INDEX IF NOT EXISTS idx_fileattr_val_<safe> ON file_attributes (name, value) WHERE name = '<attr_name>'`
4. Returns 0 on success, -1 on error

### FileTree_RemoveIndex

```
FileTree_RemoveIndex(conn, attr_name)
```

1. `DELETE FROM attribute_indexes WHERE name=$1`
2. `DROP INDEX IF EXISTS idx_fileattr_val_<safe>`
3. Returns 0 on success

### FileTree_StatIndex

```
FileTree_StatIndex(conn, attr_name)
```

1. `SELECT type_code, created_at FROM attribute_indexes WHERE name=$1`
2. Returns the type code, or -1 if no index exists

### FileTree_Query

```
FileTree_Query(conn, predicate_sql, parent_id)
```

The core query function. Takes a SQL WHERE clause fragment that queries `file_attributes`, scoped to files under `parent_id` (the volume root or a subtree).

**Haiku query predicates** like `BEOS:TYPE == "text/plain"` are translated to SQL by the caller (librenku's `_kern_open_query` or a FileTree helper):

```sql
SELECT DISTINCT f.id, f.name, f.parent_id, f.type, f.blob_uuid, f.blob_size
FROM files f
JOIN file_attributes fa ON fa.file_id = f.id
WHERE fa.name = $1 AND fa.value = $2
  AND f.parent_id IN (
    WITH RECURSIVE tree AS (
      SELECT id FROM files WHERE id = $3
      UNION ALL
      SELECT c.id FROM files c JOIN tree t ON c.parent_id = t.id
    )
    SELECT id FROM tree
  )
```

For simple equality queries (the vast majority), this is a single indexed lookup. The recursive CTE scopes the search to a subtree. For the common case of querying the whole volume, `parent_id` is the root (id=1) and the CTE walks everything — but the index on `(name, value)` means PG finds the matching attributes first and then checks the parent constraint, not the other way around.

**Parameterized**: the attribute name and value are `$1` and `$2`. No string concatenation of user values into the predicate.

Returns a PG result set of matching files. Caller iterates with `Array.Size` / `Array.Get` / `Hash.Get`.

### FileTree_QueryPredicate (helper)

```
FileTree_QueryPredicate(conn, attr_name, op, value, value_len, parent_id)
```

Higher-level wrapper. `op` is one of: `=`, `!=`, `<`, `>`, `<=`, `>=`, `LIKE`. Builds the appropriate SQL and calls `FileTree_Query`.

For `LIKE` (substring search), the index may not help. PG can use a `text_pattern_ops` index for prefix searches. For now, the partial index on `(name, value)` helps with the name filter, and the LIKE runs against the filtered set. Good enough.

## Live queries: LISTEN/NOTIFY

Haiku's live queries push updates when a matching file's attributes change. The VFS uses PG's LISTEN/NOTIFY.

### Trigger

```sql
CREATE OR REPLACE FUNCTION notify_attr_change() RETURNS TRIGGER AS $$
BEGIN
    PERFORM pg_notify('file_attr_changed',
        json_build_object(
            'file_id', COALESCE(NEW.file_id, OLD.file_id),
            'name', COALESCE(NEW.name, OLD.name),
            'op', TG_OP
        )::text
    );
    RETURN COALESCE(NEW, OLD);
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_attr_change
    AFTER INSERT OR UPDATE OR DELETE ON file_attributes
    FOR EACH ROW EXECUTE FUNCTION notify_attr_change();
```

### Listener

A FileTree function (or a dedicated listener) calls `LISTEN file_attr_changed` on its PG connection. When a notification arrives, it re-evaluates the live query predicate against the changed file and delivers a query update to the subscriber.

This is the mechanism. The subscriber API (how Mail or Tracker registers a live query and receives updates) depends on the IPC model. For now, the trigger and the LISTEN are the foundation. The delivery mechanism is wired when the app integration happens (Phase 2 / librenku).

### Why LISTEN/NOTIFY and not polling

- The trigger fires on every attribute change. No scan.
- NOTIFY is asynchronous and cheap — PG sends the payload as a side-channel message on the connection.
- The listener receives notifications in-band with its next PG interaction (or via `PG_Recv` if polling the socket).
- This matches Haiku's model: BFS pushes query updates, apps don't poll.
- The xattr boot path's `query_scan.cpp` has no live updates at all. This is strictly better.

## Default indexes

`Schema_Bootstrap` (or a boot-time function) creates indexes for the standard Haiku attributes:

```
FileTree_CreateIndex(conn, "BEOS:TYPE", B_MIME_STRING_TYPE)
FileTree_CreateIndex(conn, "BEOS:APP_SIG", B_MIME_STRING_TYPE)
FileTree_CreateIndex(conn, "MAIL:status", B_STRING_TYPE)
FileTree_CreateIndex(conn, "MAIL:from", B_STRING_TYPE)
FileTree_CreateIndex(conn, "MAIL:subject", B_STRING_TYPE)
FileTree_CreateIndex(conn, "META:email", B_STRING_TYPE)
```

These are the attributes Mail and Tracker query. Having them indexed at boot means the first query is fast.

## Test

`TestFileTreeQuery.ailang`:

1. Create several files with various attributes (`BEOS:TYPE`, `MAIL:status`, etc.)
2. `FileTree_CreateIndex` for `BEOS:TYPE`
3. `FileTree_Query` for `BEOS:TYPE = "text/plain"` — verify correct files returned
4. `FileTree_Query` for `BEOS:TYPE = "application/pdf"` — verify different set
5. `FileTree_QueryPredicate` with LIKE — verify substring match
6. `FileTree_StatIndex` — verify index exists
7. `FileTree_RemoveIndex` — verify it's gone
8. Set an attribute, verify LISTEN/NOTIFY fires (may need a second PG connection as listener)
9. Query a subtree (parent_id != root) — verify scoping works

## Acceptance criteria

1. `attribute_indexes` table exists after bootstrap
2. `FileTree_CreateIndex` creates both the catalog row and the PG index
3. `FileTree_Query` returns correct files for equality predicates
4. Queries use the PG index (verify with `EXPLAIN` in test if practical)
5. `LISTEN file_attr_changed` receives notifications on attribute changes
6. Default indexes for common Haiku attributes are created at boot
7. `FileTree_RemoveIndex` drops both the catalog row and the PG index
8. Tests pass
