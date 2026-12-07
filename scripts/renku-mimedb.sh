#!/bin/sh
# Build the system MIME database in the guest (installed as
# /usr/lib/renku/renku-mimedb; AOS Init runs it before renku-svc).
#
# The database is xattrs on files and directories. xattrs don't survive the
# staging copy, buildroot's rsync, or the dev loop's tar, so the build ships
# Haiku's compiled type definitions and this script writes the attributes:
#   1. resattr each /usr/share/renku/mime_db-src/<super>.rsrc onto the
#      directory <super>, and each <super>/<sub>.rsrc onto the file
#      <super>/<sub> (Haiku's src/data/mime_db/Jamfile does the same).
#   2. mimeset --mimedb over /usr/bin: copies each app's resources to
#      attributes (signature, icons), then enters the app signatures with their
#      icons and supported types (Haiku runs mimeset when it installs a package).
# It rebuilds only when the sources or /usr/bin changed since the last build,
# into a fresh directory that is renamed into place.
#
# usage: renku-mimedb [--force]
set -e

SRC=/usr/share/renku/mime_db-src
DB=/usr/share/renku/mime_db
STAMP=$DB/.renku-built

[ -d "$SRC" ] || { echo "renku-mimedb: no $SRC" >&2; exit 0; }
if [ "$1" != "--force" ] && [ -f "$STAMP" ] &&
	[ -z "$(find "$SRC" /usr/bin -newer "$STAMP" | head -n 1)" ]; then
	exit 0
fi

NEW=$DB.new
rm -rf "$NEW"
mkdir -p "$NEW"
for super in "$SRC"/*.rsrc; do
	name=${super##*/}
	name=${name%.rsrc}
	mkdir -p "$NEW/$name"
	resattr -O -o "$NEW/$name" "$super"
	[ -d "$SRC/$name" ] || continue
	for sub in "$SRC/$name"/*.rsrc; do
		[ -f "$sub" ] || continue
		t=${sub##*/}
		resattr -O -o "$NEW/$name/${t%.rsrc}" "$sub"
	done
done
mimeset --mimedb "$NEW" --all -f /usr/bin
touch "$NEW/.renku-built"

rm -rf "$DB.old"
[ -d "$DB" ] && mv "$DB" "$DB.old"
mv "$NEW" "$DB"
rm -rf "$DB.old"
echo "renku-mimedb: $(find "$DB" | wc -l) entries"
