#!/usr/bin/env python3
"""Patch GRUB i386-pc boot.img and core.img for a known BIOS-boot LBA.

core.img is stored at --lba (2048, the 1 MiB BIOS boot partition). boot.img
learns that LBA at offset 0x5c. Both patches sit below byte 440, so genimage
can keep the protective MBR. No block device is opened.
"""

import argparse
import struct
import sys

SECTOR = 512
KERNEL_SECTOR_OFF = 0x5C
BOOT_DRIVE_OFF = 0x64
# struct grub_pc_bios_boot_blocklist { uint64 start; uint16 len; uint16 segment }
BLOCK = struct.Struct("<QHH")
FIRST_ENTRY = SECTOR - BLOCK.size  # 500
TERMINATOR = FIRST_ENTRY - BLOCK.size  # 488
# GRUB_BOOT_I386_PC_KERNEL_SEG (0x800) + one sector, in paragraphs.
SEGMENT0 = 0x800 + (SECTOR >> 4)


def patch(boot_path, core_path, first_lba):
    with open(core_path, "rb") as fh:
        core = bytearray(fh.read())
    if len(core) < SECTOR:
        sys.exit("core.img is smaller than one sector")
    nsec = (len(core) + SECTOR - 1) // SECTOR
    if len(core) != nsec * SECTOR:
        core.extend(b"\x00" * (nsec * SECTOR - len(core)))
    if nsec < 2:
        sys.exit("core.img must cover at least two sectors")
    if nsec - 1 > 0xFFFF:
        sys.exit("core.img is too large for one blocklist entry")
    core[TERMINATOR:TERMINATOR + BLOCK.size] = BLOCK.pack(0, 0, 0)
    core[FIRST_ENTRY:FIRST_ENTRY + BLOCK.size] = BLOCK.pack(
        first_lba + 1, nsec - 1, SEGMENT0)
    with open(core_path, "wb") as fh:
        fh.write(core)

    with open(boot_path, "rb") as fh:
        boot = bytearray(fh.read())
    if len(boot) != SECTOR:
        sys.exit("boot.img must be 512 bytes, got %d" % len(boot))
    struct.pack_into("<Q", boot, KERNEL_SECTOR_OFF, first_lba)
    boot[BOOT_DRIVE_OFF] = 0xFF
    with open(boot_path, "wb") as fh:
        fh.write(boot)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("boot")
    parser.add_argument("core")
    parser.add_argument("--lba", type=int, default=2048)
    args = parser.parse_args()
    if args.lba < 34:
        sys.exit("LBA %d sits inside the GPT header" % args.lba)
    patch(args.boot, args.core, args.lba)


if __name__ == "__main__":
    main()
