# Chunk A: PG_QueryParams — Parameterized Queries

**Depends on**: Nothing
**Blocks**: B (file_attributes), and transitively D, E
**Scope**: `src/kanso/vfs/Library.PostgreSQL_Complete.ailang`
**Test**: `src/kanso/vfs/TestPGParams.ailang` (new)

---

## Problem

`PG_Query` sends SQL as a text string via the Simple Query protocol. FileTree builds queries by concatenating values into the SQL text (`FT_BufStr`). This has two problems:

1. **SQL injection**: a filename with a single quote changes the statement. `FileTree_Resolve` pastes path components directly. `FileTree_CreateFile` pastes blob UUIDs. The attribute CRUD in Chunk B would paste attribute names and values. None of these are safe with user-controlled input.
2. **No BYTEA support**: the Simple Query protocol returns all values as text. The file_attributes table stores `BYTEA` values. Reading and writing binary attribute payloads requires the Extended Query protocol, which sends parameter values as binary and can return columns as binary.

## Solution

Add `PG_QueryParams` to the PostgreSQL wire protocol library. This uses PostgreSQL's **Extended Query protocol** (Parse → Bind → Describe → Execute → Sync) instead of the Simple Query protocol (Query → ReadyForQuery).

The Extended Query protocol sends parameter values separately from the SQL text. The server substitutes `$1`, `$2`, etc. No escaping. No injection. Binary values (BYTEA) are sent as raw bytes in the Bind message.

## What to implement

### New functions

```
PG_QueryParams(conn, sql, nparams, param_values, param_lengths, param_formats)
```

- `conn`: PG connection (Address, same as `PG_Query`)
- `sql`: SQL text with `$1`, `$2`, ... placeholders (Address)
- `nparams`: number of parameters (Integer)
- `param_values`: array of parameter value pointers (Address to array)
- `param_lengths`: array of parameter lengths (Address to array) — required for binary params, ignored for text
- `param_formats`: array of format codes (Address to array) — 0 = text, 1 = binary. NULL = all text
- Returns: XArray of HashMaps (same as `PG_Query`), or 0 on error

### Wire protocol messages to send

**Parse** (message type `P` / 80):
```
Byte1('P')
Int32   Length
String  Statement name (empty string = unnamed)
String  SQL query with $1, $2, ...
Int16   Number of parameter type OIDs
Int32[] Parameter type OIDs (0 = let server infer)
```

**Bind** (message type `B` / 66):
```
Byte1('B')
Int32   Length
String  Destination portal name (empty = unnamed)
String  Source statement name (empty = unnamed)
Int16   Number of parameter format codes
Int16[] Format codes (0=text, 1=binary)
Int16   Number of parameters
For each parameter:
  Int32   Value length (-1 = NULL)
  Byte[]  Value data
Int16   Number of result format codes
Int16[] Result format codes (0=text for all)
```

**Describe** (message type `D` / 68):
```
Byte1('D')
Int32   Length
Byte1   'P' for portal
String  Portal name (empty = unnamed)
```

**Execute** (message type `E` / 69):
```
Byte1('E')
Int32   Length
String  Portal name (empty = unnamed)
Int32   Max rows (0 = unlimited)
```

**Sync** (message type `S` / 83):
```
Byte1('S')
Int32   4
```

### Wire protocol messages to receive

The response loop is similar to `PG_ReadQueryResponse` but expects:
- `ParseComplete` (type `1` / 49) — already defined as `MSG_PARSE_COMPLETE`
- `BindComplete` (type `2` / 50) — already defined as `MSG_BIND_COMPLETE`
- `RowDescription` (type `T` / 84) — same as Simple Query
- `DataRow` (type `D` / 68) — same as Simple Query
- `CommandComplete` (type `C` / 67) — same as Simple Query
- `ReadyForQuery` (type `Z` / 90) — same as Simple Query
- `ErrorResponse` (type `E` / 69) — same as Simple Query

The existing `PG_ParseRowDesc` and `PG_ParseDataRow` can be reused. The new part is sending the Parse/Bind/Describe/Execute/Sync sequence and handling ParseComplete/BindComplete before the data rows.

### Close statement (optional, good hygiene)

**Close** (message type `C` / 67):
```
Byte1('C')
Int32   Length
Byte1   'S' for statement
String  Statement name (empty = unnamed)
```

For unnamed statements this is not strictly required (the next Parse replaces it), but named statements should be closed.

### Helper: PG_QueryParamsText

Convenience wrapper for the common case of all-text parameters:

```
PG_QueryParamsText(conn, sql, nparams, param_values)
```

Calls `PG_QueryParams` with all format codes set to 0 (text) and lengths derived from `StringLength`. This is the drop-in replacement for `FT_BufExec` patterns.

### Helper: PG_Escape (removed)

No escape function. Parameterized queries make escaping unnecessary. Do not add one.

## How FileTree changes

After `PG_QueryParams` exists, convert FileTree functions from string concatenation to parameterized queries. Example:

**Before** (`FileTree_Resolve` inner loop):
```
FT_BufInit()
FT_BufStr("SELECT id FROM files WHERE parent_id=")
FT_BufInt(current_id)
FT_BufStr(" AND name='")
FT_BufStr(comp_buf)
FT_BufStr("'")
r = FT_BufExec(conn)
```

**After**:
```
params = Array.Create(2)
Array.Push(params, NumberToString(current_id))
Array.Push(params, comp_buf)
r = PG_QueryParamsText(conn, "SELECT id FROM files WHERE parent_id=$1 AND name=$2", 2, params)
Array.Destroy(params)
```

The `FT_Buf*` functions remain available for queries that genuinely have no parameters (DDL, schema bootstrap). They are not removed.

## BYTEA handling

For Chunk B (file_attributes), the attribute `value` column is BYTEA. Writing:

```
// Binary parameter: format=1, length=payload_size, value=payload_ptr
PG_QueryParams(conn, "INSERT INTO file_attributes (file_id, name, type_code, value) VALUES ($1, $2, $3, $4)",
    4, values, lengths, formats)
// where formats[3] = 1 (binary), lengths[3] = payload_size
```

Reading: for now, return BYTEA as hex-encoded text (PG's default text representation `\xDEAD...`). A binary result format can be added later if the hex decode overhead matters. The decode is straightforward (each pair of hex digits → one byte).

## Acceptance criteria

1. `PG_QueryParams` sends Parse/Bind/Describe/Execute/Sync and reads the full response
2. `PG_QueryParamsText` works as a convenience wrapper
3. Text parameters substitute correctly for `$1`, `$2`, etc.
4. Binary parameters (BYTEA) are sent correctly in the Bind message
5. A filename containing a single quote does not break the query
6. A BYTEA value round-trips correctly (write binary, read hex, decode, compare)
7. Error responses are handled (bad SQL, type mismatch) without crashing or desync
8. `TestPGParams.ailang` exercises all of the above

## Estimated size

~200–300 lines of AILang for the core functions. ~100 lines for the test. The wire protocol encoding is mechanical — the SCRAM-SHA-256 implementation in the same library is more complex than this.

## Benefit to other projects

Every AILang project that uses PG gets safe parameterized queries and BYTEA support. This is not VFS-specific infrastructure.
