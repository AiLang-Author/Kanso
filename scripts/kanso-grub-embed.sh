#!/bin/sh
# Patch GRUB i386-pc boot.img and core.img for a known BIOS-boot LBA.
#
# core.img is stored at LBA (2048, the 1 MiB BIOS boot partition). boot.img
# learns that LBA at offset 0x5c. Both patches sit below byte 440, so the
# protective MBR stays. No block device is opened.
#
# usage: kanso-grub-embed.sh BOOTIMG COREIMG LBA
# LC_ALL=C: host gawk prints byte 255 as the UTF-8 pair c3 bf, which
# overwrites the boot-drive byte and the cli that follows it.
export LC_ALL=C
set -eu

boot=$1
core=$2
lba=$3

if [ "$lba" -lt 34 ]; then
	echo "kanso-grub-embed: LBA $lba sits inside the GPT header" >&2
	exit 1
fi

# Pad core.img to a whole number of sectors, then write the blocklist.
# struct grub_pc_bios_boot_blocklist { uint64 start; uint16 len; uint16 segment }
# First entry is at byte 500, the terminator at byte 488.
size=$(wc -c <"$core")
nsec=$(((size + 511) / 512))
if [ "$nsec" -lt 2 ]; then
	echo "kanso-grub-embed: core.img must cover at least two sectors" >&2
	exit 1
fi
if [ $((nsec - 1)) -gt 65535 ]; then
	echo "kanso-grub-embed: core.img is too large for one blocklist entry" >&2
	exit 1
fi
pad=$((nsec * 512 - size))
if [ "$pad" -gt 0 ]; then
	dd if=/dev/zero bs=1 count="$pad" status=none >>"$core"
fi

# segment0 = 0x800 + (512 >> 4) = 0x820
awk -v lba="$lba" -v nsec="$nsec" -v core="$core" 'BEGIN {
	start = lba + 1
	len = nsec - 1
	seg = 2080
	cmd = "dd of=\"" core "\" bs=1 seek=488 conv=notrunc status=none"
	printf "%c%c%c%c%c%c%c%c%c%c%c%c", 0,0,0,0,0,0,0,0,0,0,0,0 | cmd
	close(cmd)
	cmd = "dd of=\"" core "\" bs=1 seek=500 conv=notrunc status=none"
	for (i = 0; i < 8; i++) {
		printf "%c", (start % 256) | cmd
		start = int(start / 256)
	}
	printf "%c%c", (len % 256), int(len / 256) | cmd
	printf "%c%c", (seg % 256), int(seg / 256) | cmd
	close(cmd)
}'

boot_size=$(wc -c <"$boot")
if [ "$boot_size" -ne 512 ]; then
	echo "kanso-grub-embed: boot.img must be 512 bytes, got $boot_size" >&2
	exit 1
fi

awk -v lba="$lba" -v boot="$boot" 'BEGIN {
	v = lba
	cmd = "dd of=\"" boot "\" bs=1 seek=92 conv=notrunc status=none"
	for (i = 0; i < 8; i++) {
		printf "%c", (v % 256) | cmd
		v = int(v / 256)
	}
	close(cmd)
	cmd = "dd of=\"" boot "\" bs=1 seek=100 conv=notrunc status=none"
	printf "%c", 255 | cmd
	close(cmd)
}'
