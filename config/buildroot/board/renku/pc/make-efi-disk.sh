#!/bin/sh
# Build a UEFI disk image the spare PC can boot from a USB stick.
#
# GRUB and bzImage live on a FAT EFI system partition. The ext4 root is the
# QEMU image's rootfs, unmodified. root= is the GPT partition GUID, not
# /dev/sdX, because a USB stick is not always sda. Secure Boot must be off.
#
# usage: make-efi-disk.sh [images_dir]
#   writes <images_dir>/renku-pc-efi.img
set -eu

IMAGES=${1:-${RENKU_BR_OUT:-$HOME/renku-br}/images}
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
KERNEL="$IMAGES/bzImage"
ROOTFS="$IMAGES/rootfs.ext2"
EFI_SRC="$IMAGES/efi-part/EFI"
OUT="$IMAGES/renku-pc-efi.img"
GRUB_MKIMAGE=${GRUB_MKIMAGE:-$HOME/renku-br/host/bin/grub-mkimage}
GRUB_MODDIR=${GRUB_MODDIR:-$HOME/renku-br/build/grub2-2.12/build-x86_64-efi/grub-core}
GENIMAGE=${GENIMAGE:-$HOME/renku-br/host/bin/genimage}
# GPT unique GUID of the root partition. Matches the linux line below.
PARTUUID=52454e4b-0000-4000-8000-000000000002

[ -f "$KERNEL" ] && [ -f "$ROOTFS" ] && [ -d "$EFI_SRC" ] || {
	echo "missing $KERNEL, $ROOTFS, or $EFI_SRC" >&2
	exit 1
}
[ -x "$GRUB_MKIMAGE" ] && [ -d "$GRUB_MODDIR" ] && [ -x "$GENIMAGE" ] || {
	echo "missing grub-mkimage, its x86_64-efi modules, or genimage" >&2
	exit 1
}

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# serial is not in Buildroot's default EFI module list. Add it so a
# headless boot can be watched; the console terminal stays available.
"$GRUB_MKIMAGE" \
	-d "$GRUB_MODDIR" \
	-O x86_64-efi \
	-o "$WORK/bootx64.efi" \
	-p /EFI/BOOT \
	boot linux ext2 fat squash4 part_msdos part_gpt normal efi_gop serial terminal

mkdir -p "$WORK/efi-part/EFI/BOOT"
cp "$WORK/bootx64.efi" "$WORK/efi-part/EFI/BOOT/bootx64.efi"
cat >"$WORK/efi-part/EFI/BOOT/grub.cfg" <<EOF
set default="0"
set timeout="2"
if serial --unit=0 --speed=115200; then
	terminal_input --append serial
	terminal_output --append serial
fi
menuentry "Renku" {
	linux /bzImage root=PARTUUID=${PARTUUID} rootwait rw console=tty0 console=ttyS0,115200
}
EOF

cat >"$WORK/genimage.cfg" <<EOF
image efi-part.vfat {
	vfat {
		file EFI {
			image = "efi-part/EFI"
		}
		file bzImage {
			image = "bzImage"
		}
	}
	size = 32M
}

image renku-pc-efi.img {
	hdimage {
		partition-table-type = "gpt"
	}

	partition boot {
		image = "efi-part.vfat"
		partition-type-uuid = U
		offset = 1M
		bootable = true
	}

	partition root {
		partition-type-uuid = 44479540-f297-41b2-9af7-d131d5f0458a
		partition-uuid = ${PARTUUID}
		image = "rootfs.ext2"
	}
}
EOF

# genimage reads bzImage and rootfs.ext2 from the images directory, and the
# ESP tree from this work directory. A symlink input tree keeps it from
# copying the 2G rootfs twice before assembly.
INPUT="$WORK/input"
mkdir -p "$INPUT" "$WORK/empty" "$WORK/tmp"
ln -s "$KERNEL" "$INPUT/bzImage"
ln -s "$ROOTFS" "$INPUT/rootfs.ext2"
ln -s "$WORK/efi-part" "$INPUT/efi-part"

rm -f "$OUT" "$IMAGES/efi-part.vfat"
"$GENIMAGE" \
	--rootpath "$WORK/empty" \
	--tmppath "$WORK/tmp" \
	--inputpath "$INPUT" \
	--outputpath "$IMAGES" \
	--config "$WORK/genimage.cfg"
rm -f "$IMAGES/efi-part.vfat"
ls -lh "$OUT"
