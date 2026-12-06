#!/bin/sh
# Build the Renku QEMU image with the shared ~/buildroot checkout, out of tree.
#
# usage: scripts/renku-buildroot.sh [make targets...]
#   no args               configure (first time) and build everything
#   renku-rebuild all     rebuild Renku from the checkout and refresh the image
#   menuconfig            change options (then savedefconfig to write them back)
#   savedefconfig         write the config back to config/buildroot/configs/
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

if [ "$#" -eq 0 ]; then
	run
elif [ "$1" = savedefconfig ]; then
	run savedefconfig BR2_DEFCONFIG="$ROOT/config/buildroot/configs/$DEFCONFIG"
else
	run "$@"
fi
