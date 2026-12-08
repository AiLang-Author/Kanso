#!/bin/bash
# addattr -> catattr -> listattr -> copyattr -> mvattr -> rmattr
set -euo pipefail
BIN=${1:?bin dir}
d=$(mktemp -d /home/bob/renku-bin-attr-XXXXXX)
trap 'rm -rf "$d"' EXIT
src=$d/src
dst=$d/dst
: >"$src"
: >"$dst"

"$BIN/addattr" -t string BIN:round hello "$src"
"$BIN/catattr" BIN:round "$src" | grep -q hello
"$BIN/listattr" "$src" | grep -q 'BIN:round'
"$BIN/copyattr" -n BIN:round "$src" "$dst"
"$BIN/catattr" BIN:round "$dst" | grep -q hello
"$BIN/mvattr" BIN:round BIN:moved "$src"
"$BIN/catattr" BIN:moved "$src" | grep -q hello
if "$BIN/catattr" BIN:round "$src" >/dev/null 2>&1; then
	echo "BIN:round still present after mvattr" >&2
	exit 1
fi
"$BIN/rmattr" BIN:moved "$src"
if "$BIN/listattr" "$src" | grep -q 'BIN:moved'; then
	echo "BIN:moved survived rmattr" >&2
	exit 1
fi
