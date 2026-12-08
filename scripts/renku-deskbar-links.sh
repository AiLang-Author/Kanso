#!/bin/sh
# Fill /usr/share/renku/{apps,preferences,demos} and the Deskbar menu
# from the binaries staged in DEST/usr/bin.
#
# Canonical links are relative, so they resolve inside a staging root
# and on the guest:
#   apps/Name        -> ../../../bin/<binary>
#   menu/.../Name    -> ../../../apps/Name   (or preferences/, demos/)
# /usr/share/renku/apps is three levels above /usr/bin.
# /usr/share/renku/deskbar/menu/<submenu> is three levels above
# /usr/share/renku. Haiku's menu is one level deeper.
#
# usage: renku-deskbar-links.sh DEST CATEGORIES
set -eu

DEST=${1:?}
CATEGORIES=${2:?}
BIN=$DEST/usr/bin
SHARE=$DEST/usr/share/renku
APPS=$SHARE/apps
PREFS=$SHARE/preferences
DEMOS=$SHARE/demos
MENU=$SHARE/deskbar/menu

mkdir -p "$APPS" "$PREFS" "$DEMOS" \
	"$MENU/Applications" "$MENU/Desktop applets" \
	"$MENU/Preferences" "$MENU/Demos"

# The links are generated. Drop the previous run's, so a program that
# left the menu (or the image) leaves no stale entry.
find "$APPS" "$PREFS" "$DEMOS" "$MENU/Applications" "$MENU/Desktop applets" \
	"$MENU/Preferences" "$MENU/Demos" -mindepth 1 -maxdepth 1 -type l -delete

map=$(mktemp)
trap 'rm -f "$map"' EXIT
awk '
	/^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
	{
		cat = $1
		bin = $2
		name = $3
		if (name == "")
			name = bin
		print bin "|" cat "|" name
	}
' "$CATEGORIES" >"$map"

lookup() {
	awk -F '|' -v b="$1" '
		$1 == b { print $2 "|" $3; found = 1; exit }
		END { if (!found) exit 1 }
	' "$map"
}

link_one() {
	# $1 directory of the canonical link, $2 menu directory,
	# $3 canonical relative prefix (apps, preferences, demos),
	# $4 binary name, $5 menu name
	ln -sfn "../../../bin/$4" "$1/$5"
	ln -sfn "../../../$3/$5" "$2/$5"
}

for path in "$BIN"/*; do
	[ -e "$path" ] || continue
	[ -f "$path" ] || [ -L "$path" ] || continue
	bin=${path##*/}
	case "$bin" in
		renku-*) continue ;;
	esac
	if line=$(lookup "$bin"); then
		cat=${line%%|*}
		menu=${line#*|}
	elif ! grep -qaF .haiku.rsrc "$path"; then
		# No Haiku resources (no app signature, no icon): a
		# command-line tool from buildroot or a CLI port.
		continue
	else
		echo "renku-deskbar: $bin is not in the deskbar category file; adding it to Applications" >&2
		cat=applications
		menu=$bin
	fi
	case "$cat" in
		skip) continue ;;
		applications)
			link_one "$APPS" "$MENU/Applications" apps "$bin" "$menu" ;;
		applets)
			link_one "$APPS" "$MENU/Desktop applets" apps "$bin" "$menu" ;;
		preferences)
			link_one "$PREFS" "$MENU/Preferences" preferences "$bin" "$menu" ;;
		demos)
			link_one "$DEMOS" "$MENU/Demos" demos "$bin" "$menu" ;;
		*)
			echo "renku-deskbar: unknown category '$cat' for $bin" >&2
			exit 1 ;;
	esac
done
