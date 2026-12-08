#!/bin/bash
# Preprocess concatenated .rdef files, then compile them with renku-rc.
# Arguments: cc rc output -I... -- rdef...
set -eu
set -o pipefail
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
	echo "renku-rc-compile: missing --" >&2
	exit 2
fi
shift
if [ $# -eq 0 ]; then
	echo "renku-rc-compile: no rdef files" >&2
	exit 2
fi
# gcc accepts -Idir. renku-rc only accepts -I and the directory as two
# arguments, and import paths are resolved against those directories.
# Stdin has no source directory of its own.
rc_includes=()
for inc in $includes; do
	case "$inc" in
		-I*)
			rc_includes+=(-I "${inc#-I}")
			;;
	esac
done
# shellcheck disable=SC2086
cat "$@" | "$cc" -E -P -DHAIKU_TARGET_PLATFORM_HAIKU $includes - \
	| grep -E -v '^#' | "$rc" --auto-names "${rc_includes[@]}" -o "$out" -
