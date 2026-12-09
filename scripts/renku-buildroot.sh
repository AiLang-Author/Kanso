#!/bin/sh
# Build the Renku QEMU image with the shared ~/buildroot checkout, out of tree.
#
# usage: scripts/renku-buildroot.sh [make targets...]
#   no args               configure (first time) and build everything
#   usb                   merge the defconfig into the existing out .config,
#                         rebuild GRUB, and build images/renku-usb.img
#   renku-rebuild all     rebuild Renku from the checkout and refresh the image
#   menuconfig            change options (then savedefconfig to write them back)
#   savedefconfig         write the config back to config/buildroot/configs/
# RENKU_OVERRIDE_SRCDIR, when set, is written to the out local.mk so the
# image builds that checkout. The script does not otherwise touch local.mk.
# Env: BUILDROOT_DIR (default ~/buildroot), RENKU_BR_OUT (default ~/renku-br)
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BR=${BUILDROOT_DIR:-$HOME/buildroot}
OUT=${RENKU_BR_OUT:-$HOME/renku-br}
DEFCONFIG=renku_qemu_x86_64_defconfig

# The host has CMake 4.x, which rejects packages declaring a minimum below 3.5
# (e.g. host-hiredis, pulled in by ccache). Buildroot 2024.02 predates that.
export CMAKE_POLICY_VERSION_MINIMUM=3.5

run() {
	make -C "$BR" BR2_EXTERNAL="$ROOT/config/buildroot" O="$OUT" "$@"
}

if [ ! -f "$OUT/.config" ]; then
	run "$DEFCONFIG"
fi

if [ -n "${RENKU_OVERRIDE_SRCDIR:-}" ]; then
	printf 'RENKU_OVERRIDE_SRCDIR = %s\n' "$RENKU_OVERRIDE_SRCDIR" >"$OUT/local.mk"
fi

if [ "${1:-}" = usb ]; then
	# Merge onto the existing out .config. Do not run the defconfig target:
	# that would drop options that are only in the out tree.
	CONFIG_=BR2_ KCONFIG_CONFIG="$OUT/.config" \
		"$BR/support/kconfig/merge_config.sh" -m -O "$OUT" \
		"$OUT/.config" "$ROOT/config/buildroot/configs/$DEFCONFIG"
	run olddefconfig
	# i386-pc is a second configure directory. grub2-rebuild does not
	# create it. util-linux selects sfdisk at configure time.
	# renku-reconfigure drops the rsync stamp, so the worktree sources
	# (new boot script, framebuffer picker) replace the Dec 7 tree.
	run grub2-reconfigure
	run util-linux-reconfigure
	run renku-reconfigure
	run
	exit 0
fi

if [ "$#" -eq 0 ]; then
	run
elif [ "$1" = savedefconfig ]; then
	run savedefconfig BR2_DEFCONFIG="$ROOT/config/buildroot/configs/$DEFCONFIG"
else
	run "$@"
fi
