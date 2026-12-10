#!/bin/sh
# The applied series is the UI shim. The Haiku OS workarounds stay on disk
# and are not applied.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
fail() { echo "FAIL: $*" >&2; exit 1; }

grep -q '0001-haiku-widget.patch' "$ROOT/patches/series"
grep -q '0002-linux-toolkit.patch' "$ROOT/patches/series"
test -f "$ROOT/patches/0001-haiku-widget.patch"
test -f "$ROOT/patches/0002-linux-toolkit.patch"
test -f "$ROOT/patches/dropped/haiku-posix-workarounds.patch"
grep -q 'widget/haiku/nsWindow.cpp' "$ROOT/patches/0001-haiku-widget.patch"
grep -q 'cairo-haiku' "$ROOT/patches/0002-linux-toolkit.patch"
grep -q 'libroot.so' "$ROOT/patches/dropped/haiku-posix-workarounds.patch"

if grep -q 'set_define("XP_HAIKU"' "$ROOT/patches/0001-haiku-widget.patch" \
	"$ROOT/patches/0002-linux-toolkit.patch"; then
	fail "applied series defines XP_HAIKU"
fi
if grep -q '"-lroot"' "$ROOT/patches/0001-haiku-widget.patch"; then
	fail "widget still links libroot"
fi
if grep -q 'cubeb_haiku' "$ROOT/patches/0001-haiku-widget.patch"; then
	fail "haiku audio backend is in the applied series"
fi
grep -q '0003-haiku-exthandler.patch' "$ROOT/patches/series"
test -f "$ROOT/patches/0003-haiku-exthandler.patch"
grep -q 'nsMIMEInfoHaiku' "$ROOT/patches/0003-haiku-exthandler.patch"
grep -q 'osdir = "haiku"' "$ROOT/patches/0003-haiku-exthandler.patch"
grep -q 'be_roster->Launch' "$ROOT/patches/0003-haiku-exthandler.patch"
grep -q '^-if CONFIG\["MOZ_WIDGET_TOOLKIT"\] in ("gtk", "haiku"):' \
	"$ROOT/patches/0003-haiku-exthandler.patch"
grep -q '^+if CONFIG\["MOZ_WIDGET_TOOLKIT"\] == "gtk":' \
	"$ROOT/patches/0003-haiku-exthandler.patch"
if grep -q 'XP_HAIKU' "$ROOT/patches/0003-haiku-exthandler.patch"; then
	fail "haiku exthandler defines XP_HAIKU"
fi
if grep -q '^+.*"unix/nsGNOMERegistry.cpp"' \
	"$ROOT/patches/0003-haiku-exthandler.patch"; then
	fail "exthandler patch adds the GNOME registry"
fi
grep -q 'ensure_browser' "$ROOT/../../../../scripts/kanso-bootattrs.sh"
grep -q 'application/x-vnd.Kanso-Iceweasel' \
	"$ROOT/../../../../scripts/kanso-bootattrs.sh"
echo PASS
