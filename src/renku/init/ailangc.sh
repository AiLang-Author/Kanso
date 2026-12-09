#!/bin/sh
# Run the AILang compiler with Renku's library overrides.
#
# usage: ailangc.sh <ailang.x> <compiler args...>
#
# Builds a private Librarys tree: symlinks to the compiler's own Librarys,
# with each file in ailang-lib/ replacing the upstream one. Today that is
# Library.Hash, which uses the SSE4.2 crc32 instruction upstream; Renku's
# PID 1 has to run on x86-64 CPUs without SSE4.2 (AMD Phenom II).
# Import.* stays cwd-relative, so callers still cd into src/renku/init.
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
AILANG_LIB_PATH=$LIB "$COMPILER" "$@"
