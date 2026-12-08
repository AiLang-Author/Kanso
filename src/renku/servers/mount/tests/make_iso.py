#!/usr/bin/env python3
"""Minimal ISO9660 the Linux isofs driver can mount. No host mount."""
import struct
import sys

SECTOR = 2048


def be16(n):
    return struct.pack(">H", n)


def le16(n):
    return struct.pack("<H", n)


def both16(n):
    return le16(n) + be16(n)


def both32(n):
    return struct.pack("<I", n) + struct.pack(">I", n)


def pad(text, n):
    raw = text.encode("ascii")
    return raw[:n].ljust(n, b" ")


def dir_record(extent, size, name, directory):
    # name is bytes. Root uses b"\x00" for "." and b"\x01" for "..".
    name_len = len(name)
    rec_len = 33 + name_len
    if rec_len % 2:
        rec_len += 1
    flags = 2 if directory else 0
    rec = bytearray(rec_len)
    rec[0] = rec_len
    rec[1] = 0
    rec[2:6] = struct.pack("<I", extent)
    rec[6:10] = struct.pack(">I", extent)
    rec[10:14] = struct.pack("<I", size)
    rec[14:18] = struct.pack(">I", size)
    # 1900-based year, month, day, hour, minute, second, gmt offset
    rec[18:25] = bytes([126, 1, 1, 0, 0, 0, 0])
    rec[25] = flags
    rec[28:30] = le16(1)
    rec[30:32] = be16(1)
    rec[32] = name_len
    rec[33:33 + name_len] = name
    return bytes(rec)


def path_record(extent, parent, name, big):
    pack = struct.pack
    endian = ">" if big else "<"
    raw_name = name
    if len(raw_name) % 2:
        raw_name += b"\x00"
    return b"".join([
        bytes([len(name), 0]),
        pack(endian + "I", extent),
        pack(endian + "H", parent),
        raw_name,
    ])


def main():
    out = sys.argv[1]
    payload = b"RENKUCD\n"
    # sectors: 0-15 system, 16 PVD, 17 terminator, 18 L path, 19 M path,
    # 20 root dir, 21 file
    root_extent = 20
    file_extent = 21
    volume_sectors = 22
    root = b"".join([
        dir_record(root_extent, SECTOR, b"\x00", True),
        dir_record(root_extent, SECTOR, b"\x01", True),
        dir_record(file_extent, len(payload), b"README.TXT;1", False),
    ])
    if len(root) > SECTOR:
        raise SystemExit("root directory does not fit")
    root = root.ljust(SECTOR, b"\x00")

    pvd = bytearray(SECTOR)
    pvd[0] = 1
    pvd[1:6] = b"CD001"
    pvd[6] = 1
    pvd[8:40] = pad("LINUX", 32)
    pvd[40:72] = pad("RENKUCD", 32)
    pvd[80:88] = both32(volume_sectors)
    pvd[120:124] = both16(1)
    pvd[124:128] = both16(1)
    pvd[128:132] = both16(SECTOR)
    lpath = path_record(root_extent, 1, b"\x00", False)
    mpath = path_record(root_extent, 1, b"\x00", True)
    pvd[132:140] = both32(len(lpath))
    pvd[140:144] = struct.pack("<I", 18)
    pvd[148:152] = struct.pack(">I", 19)
    pvd[156:190] = dir_record(root_extent, SECTOR, b"\x00", True)
    pvd[190:318] = pad("", 128)
    pvd[318:446] = pad("", 128)
    pvd[446:574] = pad("", 128)
    pvd[574:702] = pad("", 128)
    pvd[702:739] = pad("", 37)
    pvd[739:776] = pad("", 37)
    pvd[776:813] = pad("", 37)
    pvd[813:830] = pad("", 17)
    pvd[830:847] = pad("", 17)
    pvd[847:863] = pad("", 16)
    pvd[863:865] = both16(1)
    pvd[881] = 1

    term = bytearray(SECTOR)
    term[0] = 255
    term[1:6] = b"CD001"
    term[6] = 1

    image = bytearray(volume_sectors * SECTOR)
    image[16 * SECTOR:(17 * SECTOR)] = pvd
    image[17 * SECTOR:(18 * SECTOR)] = term
    image[18 * SECTOR:18 * SECTOR + len(lpath)] = lpath
    image[19 * SECTOR:19 * SECTOR + len(mpath)] = mpath
    image[20 * SECTOR:21 * SECTOR] = root
    image[21 * SECTOR:21 * SECTOR + len(payload)] = payload
    with open(out, "wb") as fh:
        fh.write(image)
    print("wrote", out, len(image))


if __name__ == "__main__":
    main()
