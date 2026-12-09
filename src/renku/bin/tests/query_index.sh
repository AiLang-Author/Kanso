#!/bin/bash
# Queries walk the volume (or RENKU_QUERY_SCAN_ROOT). Creating, listing,
# and removing indexes stays unsupported. reindex still rewrites the attribute.
set -euo pipefail
BIN=${1:?bin dir}
d=$(mktemp -d /home/bob/renku-bin-query-XXXXXX)
trap 'rm -rf "$d"' EXIT
name=BIN-query-unique-$$
file=$d/$name
echo data >"$file"
"$BIN/addattr" -t string BIN:round hello "$file"

qout=$d/query.out
qerr=$d/query.err
# The scan is a walk of the volume. Keep this host test inside $d.
RENKU_QUERY_SCAN_ROOT=$d "$BIN/query" "name=$name" >"$qout" 2>"$qerr"
if grep -q 'not query-enabled' "$qerr"; then
	echo "volume should accept queries" >&2
	cat "$qerr" >&2
	exit 1
fi
grep -q "$name" "$qout"

mkerr=$d/mkindex.err
"$BIN/mkindex" -t string BIN:round >"$d/mkindex.out" 2>"$mkerr"
grep -q -i 'not supported' "$mkerr"

if "$BIN/lsindex" >"$d/lsindex.out" 2>"$d/lsindex.err"; then
	echo "lsindex succeeded; index directories are not implemented" >&2
	exit 1
fi
grep -q "can't open index dir" "$d/lsindex.err"

if "$BIN/rmindex" BIN:round >"$d/rmindex.out" 2>"$d/rmindex.err"; then
	echo "rmindex succeeded" >&2
	exit 1
fi
grep -q -i 'not supported' "$d/rmindex.err"

"$BIN/reindex" BIN:round "$file"
"$BIN/catattr" BIN:round "$file" | grep -q hello
