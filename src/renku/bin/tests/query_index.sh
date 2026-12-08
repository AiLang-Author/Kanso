#!/bin/bash
# Indexes and queries are not implemented (FS-007). The tools must say so.
# reindex still rewrites the attribute it was asked to refresh.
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
"$BIN/query" "name=$name" >"$qout" 2>"$qerr"
grep -q 'not query-enabled' "$qerr"
if grep -q "$name" "$qout"; then
	echo "query listed $name on a volume that is not query-enabled" >&2
	exit 1
fi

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
