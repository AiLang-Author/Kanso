#!/bin/sh
# Copy CONFIG_EXTRA_FIRMWARE blobs into the kernel tree before the kernel
# build links them in. The list is the one line in the kernel .config, so
# a name G28 appends is copied without a second script.
# usage: copy-extra-firmware.sh KERNEL_SRC TARGET_DIR
set -eu

KERNEL=$1
TARGET=$2
cfg=$KERNEL/.config
[ -f "$cfg" ] || {
	echo "copy-extra-firmware: no $cfg" >&2
	exit 1
}

line=$(sed -n 's/^CONFIG_EXTRA_FIRMWARE="\(.*\)"/\1/p' "$cfg")
[ -n "$line" ] || exit 0

# shellcheck disable=SC2086
set -- $line
for rel in "$@"; do
	src=$TARGET/lib/firmware/$rel
	dst=$KERNEL/firmware/$rel
	if [ ! -f "$src" ]; then
		echo "copy-extra-firmware: missing $src" >&2
		exit 1
	fi
	mkdir -p "$(dirname "$dst")"
	# WHENCE names are symlinks (intel/ice/ddp/ice.pkg -> ice-1.3.35.0.pkg).
	# The kernel embeds the bytes under the name the driver requests.
	cp -L "$src" "$dst"
done
