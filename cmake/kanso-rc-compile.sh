#!/bin/sh
# Preprocess concatenated .rdef files, then compile them with kanso-rc.
# Arguments: cc rc output -I... -- rdef...
# The dev image has no bash. Paths here do not contain spaces.
set -eu
cc=$1
rc=$2
out=$3
shift 3
includes=""
while [ $# -gt 0 ] && [ "$1" != "--" ]; do
	includes="$includes $1"
	shift
done
if [ $# -eq 0 ] || [ "$1" != "--" ]; then
	echo "kanso-rc-compile: missing --" >&2
	exit 2
fi
shift
if [ $# -eq 0 ]; then
	echo "kanso-rc-compile: no rdef files" >&2
	exit 2
fi
# gcc accepts -Idir. kanso-rc only accepts -I and the directory as two
# arguments, and import paths are resolved against those directories.
# Stdin has no source directory of its own.
rc_includes=""
for inc in $includes; do
	case "$inc" in
		-I*)
			rc_includes="$rc_includes -I ${inc#-I}"
			;;
	esac
done
pre=$(mktemp)
filt=$(mktemp)
trap 'rm -f "$pre" "$filt"' EXIT INT TERM
# shellcheck disable=SC2086
cat "$@" | "$cc" -E -P -DKANSO_TARGET_PLATFORM_KANSO $includes - > "$pre"
status=$?
if [ "$status" -ne 0 ]; then
	exit "$status"
fi
grep -E -v '^#' "$pre" > "$filt" || true
# shellcheck disable=SC2086
"$rc" --auto-names $rc_includes -o "$out" - < "$filt"
