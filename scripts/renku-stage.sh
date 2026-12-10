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
for t in "$BUILD"/renku-bin/*; do
	name=${t##*/}
	# Host-only replicant probe. Not a product app.
	[ "$name" = "repl_probe" ] && continue
	put "$t" "/usr/bin/$name"
done
# spam_filter and Mail launch spamdbm through
# find_directory(B_SYSTEM_BIN_DIRECTORY), which is /usr/lib/renku/bin.
if [ -f "$DEST/usr/bin/spamdbm" ]; then
	mkdir -p "$DEST/usr/lib/renku/bin"
	ln -sfn /usr/bin/spamdbm "$DEST/usr/lib/renku/bin/spamdbm"
fi

# App modules named by each thin executable's DT_NEEDED and RUNPATH.
# repl_probe.so is the host test module and is not installed.
if [ -d "$BUILD/lib/renku/apps" ]; then
	for t in "$BUILD"/lib/renku/apps/*.so; do
		[ -f "$t" ] || continue
		name=${t##*/}
		[ "$name" = "repl_probe.so" ] && continue
		put "$t" "/usr/lib/renku/apps/$name"
	done
fi

# Translators. No .so suffix. The roster appends "Translators" to
# find_directory(B_SYSTEM_ADDONS_DIRECTORY), which is /usr/lib/renku/add-ons.
if [ -d "$BUILD/renku-addons/Translators" ]; then
	for t in "$BUILD"/renku-addons/Translators/*; do
		[ -f "$t" ] || continue
		put "$t" "/usr/lib/renku/add-ons/Translators/${t##*/}"
	done
fi

# Media plugins. Helpers are not plugins: AddOnManager scans every file
# in the plugin directory for instantiate_plugin.
if [ -d "$BUILD/renku-addons/media/plugins" ]; then
	for t in "$BUILD"/renku-addons/media/plugins/*.so; do
		[ -f "$t" ] || continue
		put "$t" "/usr/lib/renku/add-ons/media/plugins/${t##*/}"
	done
fi
if [ -d "$BUILD/renku-addons/media/helpers" ]; then
	for t in "$BUILD"/renku-addons/media/helpers/*.so; do
		[ -f "$t" ] || continue
		put "$t" "/usr/lib/renku/${t##*/}"
	done
fi
# Input-server add-ons. No suffix. AddOnManager scans
# find_directory(B_SYSTEM_ADDONS_DIRECTORY)/input_server/<kind>
# and classifies each file by that path.
if [ -d "$BUILD/renku-addons/input_server" ]; then
	find "$BUILD/renku-addons/input_server" -type f | while read -r t; do
		rel=${t#"$BUILD/renku-addons/input_server/"}
		put "$t" "/usr/lib/renku/add-ons/input_server/$rel"
	done
fi

# Mail protocol and filter add-ons. No suffix. The daemon looks these up
# under find_directory(B_SYSTEM_ADDONS_DIRECTORY)/mail_daemon/<kind>/.
if [ -d "$BUILD/renku-addons/mail_daemon" ]; then
	find "$BUILD/renku-addons/mail_daemon" -type f | while read -r t; do
		rel=${t#"$BUILD/renku-addons/mail_daemon/"}
		put "$t" "/usr/lib/renku/add-ons/mail_daemon/$rel"
	done
fi

for t in renku-fbtest renku-evtest renku-hwdemo; do
	put "$BUILD/src/renku/tools/$t" "/usr/bin/$t"
done
put "$BUILD/src/renku/tools/renku-coldplug" /usr/lib/renku/renku-coldplug
put "$BUILD/src/renku/kits/media/media_tone" /usr/bin/media_tone

# Iceweasel ESR (G33). The engine is built outside cmake, into
# ICEWEASEL_DIST or ~/renku-wt/BROWSER-obj/obj/dist. The Deskbar program
# is the launcher /usr/bin/Iceweasel, staged with the other apps.
IW=${ICEWEASEL_DIST:-$HOME/renku-wt/BROWSER-obj/obj/dist}
if [ -x "$IW/bin/iceweasel" ]; then
	mkdir -p "$DEST/usr/lib/iceweasel"
	# dist/bin is a development tree. application.ini, dependentlibs.list,
	# and the chrome and JS files are symlinks into the objdir and the
	# Gecko source. Copy the targets. A preserved symlink does not exist
	# on the image, and XPCOM exits before it opens libxul.
	cp -aL "$IW/bin/." "$DEST/usr/lib/iceweasel/"
fi
# policies.json is what Firefox reads at startup, next to the engine.
# Install it on every restage, including one that leaves the engine in
# place. Skipping it kept the previous file, so the next image update
# put the 10 second script watchdog back and playback stopped again.
DATA_IW=$(cd "$(dirname "$0")/../src/renku/apps/iceweasel" && pwd)
if [ -d "$DEST/usr/lib/iceweasel" ] && [ -f "$DATA_IW/distribution/policies.json" ]; then
	mkdir -p "$DEST/usr/lib/iceweasel/distribution"
	install -m 0644 "$DATA_IW/distribution/policies.json" \
		"$DEST/usr/lib/iceweasel/distribution/policies.json"
fi
DEPS_LIB=${ICEWEASEL_DEPS:-$HOME/renku-wt/BROWSER-obj/deps/lib}
if [ -d "$DEPS_LIB" ]; then
	for name in libfontconfig libffi libpcre2-8 \
		libglib-2.0 libgobject-2.0 libgmodule-2.0 libgio-2.0
	do
		for so in "$DEPS_LIB"/${name}.so*; do
			[ -e "$so" ] || continue
			put "$so" "/usr/lib/${so##*/}"
		done
	done
fi

# Deskbar menu. Links are generated from the binaries just staged.
DATA=$(cd "$(dirname "$0")/../src/renku/data" && pwd)
if [ -f "$DATA/deskbar/menu_entries" ]; then
	install -D -m 0644 "$DATA/deskbar/menu_entries" \
		"$DEST/usr/share/renku/deskbar/menu_entries"
fi
if [ -f "$DATA/deskbar/categories" ]; then
	"$(dirname "$0")/renku-deskbar-links.sh" "$DEST" \
		"$DATA/deskbar/categories"
fi

# MIME types and directory attributes. xattrs are applied at boot.
need_bootattrs=0
if [ -d "$BUILD/mime_db-rsrc" ]; then
	mkdir -p "$DEST/usr/share/renku"
	rm -rf "$DEST/usr/share/renku/mime_db-src"
	cp -a "$BUILD/mime_db-rsrc" "$DEST/usr/share/renku/mime_db-src"
	need_bootattrs=1
fi
if [ -d "$BUILD/directory_attrs-rsrc" ]; then
	mkdir -p "$DEST/usr/share/renku"
	rm -rf "$DEST/usr/share/renku/directory_attrs-src"
	cp -a "$BUILD/directory_attrs-rsrc" "$DEST/usr/share/renku/directory_attrs-src"
	need_bootattrs=1
fi
if [ "$need_bootattrs" -eq 1 ]; then
	put "$(dirname "$0")/renku-bootattrs.sh" /usr/lib/renku/renku-bootattrs
fi

# Haiku's first_login scripts, run once per user by the first_login service.
put "$(dirname "$0")/renku-first-login.sh" /usr/lib/renku/renku-first-login
for f in "$(dirname "$0")"/../src/renku/data/first_login/*.sh; do
	put "$f" "/usr/lib/renku/first_login/${f##*/}"
done

put "$BUILD/renku-init" /sbin/init
put "$BUILD/renku-svc" /usr/sbin/renku-svc

# USB bring-up and the hand installer. These are scripts, not build products.
STAGE_BIN=$(cd "$(dirname "$0")" && pwd)
for s in renku-boot.sh renku-first-nic.sh renku-showip.sh renku-growroot.sh renku-hwreport.sh renku-grub-embed.sh; do
	install -D -m 0755 "$STAGE_BIN/$s" "$DEST/usr/lib/renku/$s"
done
install -D -m 0755 "$STAGE_BIN/renku-install.sh" "$DEST/usr/sbin/renku-install"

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
