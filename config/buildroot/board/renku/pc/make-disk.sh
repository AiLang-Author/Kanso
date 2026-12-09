#!/bin/sh
# Build a BIOS disk image the spare PC can boot from a USB stick.
#
# The kernel and the root filesystem stay the QEMU image's files. GRUB
# lives in the MBR gap and reads bzImage off a small FAT partition, so the
# ext4 root is not modified. root= is a partition id, not /dev/sdX, because
# a USB stick is not always sda.
#
# usage: make-disk.sh [images_dir]
#   writes <images_dir>/renku-pc-bios.img
set -eu

IMAGES=${1:-${RENKU_BR_OUT:-$HOME/renku-br}/images}
ROOT=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
KERNEL="$IMAGES/bzImage"
ROOTFS="$IMAGES/rootfs.ext2"
OUT="$IMAGES/renku-pc-bios.img"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

[ -f "$KERNEL" ] && [ -f "$ROOTFS" ] || {
	echo "missing $KERNEL or $ROOTFS" >&2
	exit 1
}

# MBR disk signature. Partition 2 is the root filesystem, so the kernel
# argument is PARTUUID=52454e4b-02.
SIG=52454e4b
FAT_SECTORS=65536          # 32 MiB
FAT_START=2048             # 1 MiB
ROOT_START=$((FAT_START + FAT_SECTORS))

# 8.3 names. GRUB's early config can search for them without a long-name entry.
cat >"$WORK/embedded.cfg" <<EOF
serial --unit=0 --speed=115200
terminal_input serial
terminal_output serial
search --no-floppy --file --set=root /RENKU.TAG
linux /BZIMAGE root=PARTUUID=${SIG}-02 rootwait rw console=tty0 console=ttyS0,115200
boot
EOF

grub-mkimage -O i386-pc -p '(hd0,msdos1)/' -c "$WORK/embedded.cfg" \
	-o "$WORK/core.img" \
	biosdisk part_msdos fat normal linux search search_fs_file serial terminal

dd if=/dev/zero of="$WORK/fat.img" bs=512 count="$FAT_SECTORS" status=none
mkfs.vfat -F 32 -n RENKU "$WORK/fat.img" >/dev/null
echo renku >"$WORK/RENKU.TAG"
mcopy -i "$WORK/fat.img" "$KERNEL" ::/BZIMAGE
mcopy -i "$WORK/fat.img" "$WORK/RENKU.TAG" ::/RENKU.TAG

python3 - "$OUT" "$WORK/core.img" "$WORK/fat.img" "$ROOTFS" \
	"$FAT_START" "$ROOT_START" <<'PY'
import os, sys
out, core, fat, rootfs, fat_start, root_start = sys.argv[1:]
fat_start = int(fat_start)
root_start = int(root_start)
root_bytes = os.path.getsize(rootfs)
if root_bytes % 512:
    raise SystemExit("rootfs is not a multiple of 512")
total = root_start * 512 + root_bytes
fd = os.open(out, os.O_CREAT | os.O_TRUNC | os.O_RDWR, 0o644)
os.ftruncate(fd, total)

boot = open("/usr/lib/grub/i386-pc/boot.img", "rb").read(512)
mbr = bytearray(boot.ljust(512, b"\0")[:512])
# boot.img stores its own sector list in the partition-table area.
# Clear all four entries or GRUB treats the leftover bytes as partitions.
mbr[440:444] = bytes.fromhex("4b4e4552")  # 0x52454e4b little-endian
mbr[446:510] = b"\0" * 64
mbr[510:512] = b"\x55\xaa"

def part(index, start, count, ptype, bootable):
    off = 446 + index * 16
    mbr[off] = 0x80 if bootable else 0
    mbr[off + 4] = ptype
    mbr[off + 8:off + 12] = start.to_bytes(4, "little")
    mbr[off + 12:off + 16] = count.to_bytes(4, "little")

part(0, fat_start, root_start - fat_start, 0x0c, True)
part(1, root_start, root_bytes // 512, 0x83, False)
os.pwrite(fd, mbr, 0)

core_bytes = open(core, "rb").read()
if 512 + len(core_bytes) > fat_start * 512:
    raise SystemExit("grub core.img does not fit before the FAT partition")
os.pwrite(fd, core_bytes, 512)

def copy_at(path, offset):
    src = os.open(path, os.O_RDONLY)
    pos = offset
    while True:
        buf = os.read(src, 1024 * 1024)
        if not buf:
            break
        os.pwrite(fd, buf, pos)
        pos += len(buf)
    os.close(src)

copy_at(fat, fat_start * 512)
copy_at(rootfs, root_start * 512)
os.close(fd)
print(out, total)
PY
ls -lh "$OUT"
