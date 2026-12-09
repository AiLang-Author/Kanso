#!/bin/bash
# Host checks for the desktop tools that do not open app_server.
set -euo pipefail
BIN=${1:?bin dir}

"$BIN/finddir" -l | grep -q B_TRASH_DIRECTORY
"$BIN/findpaths" -l | grep -q B_FIND_PATH_BIN_DIRECTORY

fp_out=$("/usr/bin/mktemp")
fp_err=$("/usr/bin/mktemp")
trap 'rm -f "$fp_out" "$fp_err"' EXIT
set +e
"$BIN/findpaths" B_FIND_PATH_BIN_DIRECTORY >"$fp_out" 2>"$fp_err"
fp_status=$?
set -e
if [ "$fp_status" -eq 0 ]; then
	grep -q / "$fp_out"
else
	test -s "$fp_err"
fi

rerr=$(mktemp)
set +e
"$BIN/findpaths" -r 'cmd:false' B_FIND_PATH_BIN_DIRECTORY >"$fp_out" 2>"$rerr"
rstatus=$?
set -e
test "$rstatus" -eq 1
grep -q -i 'not supported' "$rerr"
rm -f "$rerr"

attr=$("$BIN/isvolume" -attribute)
case "$attr" in
	yes|no) ;;
	*) echo "isvolume -attribute printed '$attr'" >&2; exit 1 ;;
esac
test "$("$BIN/isvolume" -query)" = yes
set +e
part=$("$BIN/isvolume" -readonly-partion 2>&1)
pstatus=$?
set -e
test "$pstatus" -eq 1
printf '%s\n' "$part" | grep -q -i 'not supported'

"$BIN/modifiers" -list >/dev/null

base=$(mktemp -d /home/bob/renku-bin-desk-XXXXXX)
trap 'rm -rf "$base"; rm -f "$fp_out" "$fp_err"' EXIT
rootdev=$(stat -c %d /)
basedev=$(stat -c %d "$base")
echo note >"$base/note"
if [ "$rootdev" = "$basedev" ]; then
	export XDG_DATA_HOME=$base/data
	mkdir -p "$XDG_DATA_HOME/Trash"
	"$BIN/trash" "$base/note"
	test ! -e "$base/note"
	"$BIN/trash" --list | grep -q note
	"$BIN/trash" --restore "$XDG_DATA_HOME/Trash/note"
	test -f "$base/note"
	grep -q note "$base/note"
else
	set +e
	"$BIN/trash" "$base/note" >"$base/trash.out" 2>"$base/trash.err"
	tstatus=$?
	set -e
	test "$tstatus" -ne 0
	test -f "$base/note"
fi
