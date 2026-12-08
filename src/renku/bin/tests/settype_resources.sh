#!/bin/bash
# settype writes BEOS:TYPE; listres and xres read a built resource section.
set -euo pipefail
BIN=${1:?bin dir}
d=$(mktemp -d /home/bob/renku-bin-type-XXXXXX)
trap 'rm -rf "$d"' EXIT
f=$d/note
echo note >"$f"
"$BIN/settype" -t text/plain "$f"
"$BIN/catattr" BEOS:TYPE "$f" | grep -q 'text/plain'

res=$BIN/hey
test -x "$res"
"$BIN/listres" "$res" | grep -q '^File:'
"$BIN/xres" -l "$res" >/dev/null

cp "$res" "$d/hey-copy"
# Variety letter is optional; once given, the internal number is required.
"$BIN/setversion" "$d/hey-copy" -app 1 2 3 f 1
