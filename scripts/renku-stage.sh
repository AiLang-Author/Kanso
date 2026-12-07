#!/bin/sh
# Copy a Renku build tree's guest files into a staging root, laid out as in the
# image. Paths are relative to the build dir, and they are the same for
# buildroot's in-source build ($(@D)) and for renku-dev.sh's build-guest/.
#
# usage: renku-stage.sh BUILD_DIR DEST_DIR [--tests]
#
# Keep in step with RENKU_INSTALL_TARGET_CMDS in
# config/buildroot/package/renku/renku.mk (which should call this script).
set -e

BUILD=$1
DEST=$2
TESTS=0
[ "$3" = "--tests" ] && TESTS=1
[ -d "$BUILD" ] && [ -n "$DEST" ] || {
	echo "usage: $0 BUILD_DIR DEST_DIR [--tests]" >&2
	exit 2
}

put() {  # put SRC DEST_PATH: install only if SRC exists, keep going otherwise
	[ -f "$1" ] || return 0
	install -D -m 0755 "$1" "$DEST$2"
}

put "$BUILD/src/renku/libs/librenku/librenku.so" /usr/lib/librenku.so

# Shared kits (libbe.so, ...) and the programs Schema.ailang starts from /usr/bin.
for t in "$BUILD"/renku-lib/*.so; do put "$t" "/usr/lib/${t##*/}"; done
for t in "$BUILD"/renku-bin/*; do put "$t" "/usr/bin/${t##*/}"; done

for t in renku-fbtest renku-evtest renku-hwdemo; do
	put "$BUILD/src/renku/tools/$t" "/usr/bin/$t"
done

# The system MIME types, compiled; Init builds the database from them at boot.
if [ -d "$BUILD/mime_db-rsrc" ]; then
	mkdir -p "$DEST/usr/share/renku"
	rm -rf "$DEST/usr/share/renku/mime_db-src"
	cp -r "$BUILD/mime_db-rsrc" "$DEST/usr/share/renku/mime_db-src"
	put "$(dirname "$0")/renku-mimedb.sh" /usr/lib/renku/renku-mimedb
fi

put "$BUILD/renku-init" /sbin/init
put "$BUILD/renku-svc" /usr/sbin/renku-svc

if [ "$TESTS" -eq 1 ]; then
	for t in \
		src/renku/libs/librenku/librenku_tests \
		src/renku/libs/hw/renku_hw_tests \
		src/renku/libs/tests/errors_test \
		src/renku/libs/tests/types_test \
		src/renku/libs/librenku/l6_transport_helper \
		src/renku/libs/librenku/l4_test_addon.so; do
		put "$BUILD/$t" "/usr/lib/renku/tests/${t##*/}"
	done
fi
