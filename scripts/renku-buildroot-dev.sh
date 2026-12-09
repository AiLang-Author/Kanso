#!/bin/sh
# Build the Renku development image. Separate output directory from the
# lean image at ~/renku-br. Never writes the shared defconfig.
#
# usage: scripts/renku-buildroot-dev.sh [make targets...]
#   no args                 configure (first time) and build everything
#   renku-gcc-rebuild all   rebuild one package and refresh the image
# Env:
#   BUILDROOT_DIR       default ~/buildroot
#   RENKU_BR_DEV        default ~/renku-br-dev
#   RENKU_DEV_RECONFIG=1  merge the fragment again
# savedefconfig is refused: it would overwrite the lean defconfig.
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
BR=${BUILDROOT_DIR:-$HOME/buildroot}
OUT=${RENKU_BR_DEV:-$HOME/renku-br-dev}
DEFCONFIG=renku_qemu_x86_64_defconfig
FRAGMENT=$ROOT/config/buildroot/configs/renku_dev.fragment

# The host has CMake 4.x, which rejects packages declaring a minimum below 3.5.
export CMAKE_POLICY_VERSION_MINIMUM=3.5

if [ "${1:-}" = savedefconfig ]; then
	echo "refusing savedefconfig; it would overwrite the lean defconfig" >&2
	exit 1
fi

run() {
	make -C "$BR" BR2_EXTERNAL="$ROOT/config/buildroot" O="$OUT" "$@"
}

mkdir -p "$OUT"
if [ ! -f "$OUT/.config" ] || [ "${RENKU_DEV_RECONFIG:-0}" = 1 ]; then
	run "$DEFCONFIG"
	"$BR/support/kconfig/merge_config.sh" -m -O "$OUT" \
		"$OUT/.config" "$FRAGMENT"
	run olddefconfig
fi

if [ "$#" -eq 0 ]; then
	run
else
	run "$@"
fi
