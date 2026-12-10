#!/bin/sh
# Run the AILang compiler with Renku's library overrides.
#
# usage: ailangc.sh <ailang.x> <compiler args...>
#
# Builds a private Librarys tree: symlinks to the compiler's own Librarys,
# with each file in ailang-lib/ replacing the upstream one. Today that is
# Library.Hash, which uses the SSE4.2 crc32 instruction upstream. Renku's
# PID 1 stays at SSE2: the Phenom II also has SSE3 and SSE4a, and the
# compiler's default -march is native CPUID. Import.* stays cwd-relative,
# so callers still cd into src/renku/init.
set -eu
COMPILER=$1
shift
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
UPSTREAM=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/Librarys
LIB=$(mktemp -d "${TMPDIR:-/tmp}/renku-ailang-lib.XXXXXX")
trap 'rm -rf "$LIB"' EXIT INT TERM
cp -rs "$UPSTREAM/." "$LIB/"
for f in "$HERE"/ailang-lib/*.ailang; do
	rm -f "$LIB/${f##*/}"
	cp "$f" "$LIB/${f##*/}"
done
march=
for arg in "$@"; do
	case $arg in
	-march=*) march=set ;;
	esac
done
if [ -z "$march" ]; then
	set -- -march=sse2 "$@"
fi
AILANG_LIB_PATH=$LIB "$COMPILER" "$@"
