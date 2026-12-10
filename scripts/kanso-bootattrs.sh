#!/bin/sh
# Build the system MIME database and the Deskbar directory attributes
# in the guest (installed as /usr/lib/kanso/kanso-bootattrs). AOS Init
# runs it before kanso-svc.
#
# Both are xattrs. xattrs do not survive the staging copy, buildroot's
# rsync, or the dev loop's tar, so the build ships compiled resources
# and this script writes the attributes:
#   1. resattr each /usr/share/kanso/mime_db-src/<super>.rsrc onto the
#      directory <super>, and each <super>/<sub>.rsrc onto the file
#      <super>/<sub> (Kanso's src/data/mime_db/Jamfile does the same).
#   2. mimeset --mimedb over /usr/bin: copies each app's resources to
#      attributes, then enters the app signatures.
#   3. resattr the directory-attrs resources onto the Deskbar menu
#      directories, the apps and preferences directories, and
#      BEOS:TYPE on menu_entries.
# It rebuilds only when those sources or /usr/bin changed since the
# last run. An unchanged boot returns before doing any work.
#
# usage: kanso-bootattrs [--force]
set -eu

SRC=/usr/share/kanso/mime_db-src
DB=/usr/share/kanso/mime_db
ATTR=/usr/share/kanso/directory_attrs-src
DESK=/usr/share/kanso/deskbar
MENU=$DESK/menu
STAMP=$DB/.kanso-built
BROWSER_SIG=application/x-vnd.Kanso-Iceweasel
# Shipped placeholders. They name apps this image does not install, so
# they are not a FileTypes choice. Any other signature is kept.
# Haiku-WebPositive is the name from before the Kanso rename.
PLACEHOLDERS="application/x-vnd.Haiku-WebPositive application/x-vnd.Kanso-WebPositive application/x-vnd.beunited.pe"

# text/html is the file text/html. URL types are stored lowercased.
BROWSER_TYPES="
application/x-vnd.be.url.http
application/x-vnd.be.url.https
text/html
text/xml
application/xhtml+xml
"

pref_sig() {
	# catattr fails when the attribute is absent. set -e must not abort.
	out=""
	out=$(/usr/bin/catattr -d META:PREF_APP "$1" 2>/dev/null) || return 0
	printf '%s' "$out" | tr -d '\000\n'
}

is_placeholder() {
	for p in $PLACEHOLDERS; do
		[ "$1" = "$p" ] && return 0
	done
	return 1
}

# Write Iceweasel only where the preferred app is empty or a placeholder.
# A signature FileTypes wrote later stays.
ensure_browser() {
	root=$1
	[ -d "$root" ] || return 0
	for t in $BROWSER_TYPES; do
		node=$root/$t
		[ -e "$node" ] || continue
		sig=$(pref_sig "$node")
		if [ -n "$sig" ] && ! is_placeholder "$sig"; then
			continue
		fi
		/usr/bin/addattr -c MSIG META:PREF_APP "$BROWSER_SIG" "$node"
	done
}

# A rebuild replaces the database. Carry a preferred app forward first,
# then ensure_browser replaces only the placeholders.
copy_pref() {
	old=$1
	new=$2
	[ -e "$old" ] && [ -e "$new" ] || return 0
	sig=$(pref_sig "$old")
	[ -n "$sig" ] || return 0
	/usr/bin/addattr -c MSIG META:PREF_APP "$sig" "$new"
}

[ -d "$SRC" ] || [ -d "$ATTR" ] || exit 0

if [ "${1:-}" != "--force" ] && [ -f "$STAMP" ]; then
	set --
	[ -d "$SRC" ] && set -- "$@" "$SRC"
	[ -d /usr/bin ] && set -- "$@" /usr/bin
	[ -d "$ATTR" ] && set -- "$@" "$ATTR"
	[ -e "$DESK" ] && set -- "$@" "$DESK"
	if [ $# -gt 0 ] && [ -z "$(find "$@" -newer "$STAMP" | head -n 1)" ]; then
		ensure_browser "$DB"
		exit 0
	fi
fi

if [ -d "$SRC" ]; then
	NEW=$DB.new
	rm -rf "$NEW"
	mkdir -p "$NEW"
	for super in "$SRC"/*.rsrc; do
		[ -f "$super" ] || continue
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
	if [ -d /usr/bin ]; then
		mimeset --mimedb "$NEW" --all -f /usr/bin
	fi
	if [ -d "$DB" ]; then
		for t in $BROWSER_TYPES; do
			copy_pref "$DB/$t" "$NEW/$t"
		done
	fi
	ensure_browser "$NEW"
	rm -rf "$DB.old"
	[ -d "$DB" ] && mv "$DB" "$DB.old"
	mv "$NEW" "$DB"
	rm -rf "$DB.old"
else
	mkdir -p "$DB"
fi

mkdir -p "$MENU/Applications" "$MENU/Desktop applets" \
	"$MENU/Preferences" "$MENU/Demos" \
	/usr/share/kanso/apps /usr/share/kanso/preferences

apply() {
	[ -f "$1" ] || return 0
	[ -e "$2" ] || return 0
	resattr -O -o "$2" "$1"
}

if [ -d "$ATTR" ]; then
	apply "$ATTR/deskbar-applications.rsrc" "$MENU/Applications"
	apply "$ATTR/deskbar-applets.rsrc" "$MENU/Desktop applets"
	apply "$ATTR/deskbar-preferences.rsrc" "$MENU/Preferences"
	apply "$ATTR/deskbar-demos.rsrc" "$MENU/Demos"
	apply "$ATTR/system-apps.rsrc" /usr/share/kanso/apps
	apply "$ATTR/system-preferences.rsrc" /usr/share/kanso/preferences
	apply "$ATTR/menu_entries.rsrc" "$DESK/menu_entries"
fi

touch "$STAMP"
echo "kanso-bootattrs: $(find "$DB" | wc -l) mime entries"
