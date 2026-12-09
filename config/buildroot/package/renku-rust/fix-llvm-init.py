#!/usr/bin/env python3
"""Point Rust's BOLTed libLLVM DT_INIT at a ret.

llvm-bolt rewrites this shared object so the bytes the loader maps at
the DT_INIT virtual address are not the _init symbol the section
headers describe. glibc calls that address exactly (l_addr + d_ptr).
On the 1.74.1 tarball the mapped bytes begin `and $0x18, %al` and the
next instruction faults, so rustc dies in DT_INIT before main. The
real constructors are in DT_INIT_ARRAY. The legacy _init is only a
gmon hook.

If the mapped byte is already ret, leave the file alone. If it is the
real `sub $8, %rsp` prologue, the segment and the symbol agree. Any
other byte means the segment and the symbol disagree: retarget DT_INIT
at a ret that already sits in an executable PT_LOAD. Do not store 0.
The loader would call the load base.
"""
import os
import struct
import sys

PT_LOAD = 1
PT_DYNAMIC = 2
PF_X = 1
DT_NULL = 0
DT_INIT = 12
PROLOGUE = b"\x48\x83\xec\x08"
RET_PAD = b"\xc3\xcc\xcc\xcc"


def phdrs(data):
    if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
        raise ValueError("not a little-endian ELF64")
    e_phoff = struct.unpack_from("<Q", data, 32)[0]
    e_phentsize, e_phnum = struct.unpack_from("<HH", data, 54)
    out = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags, p_offset, p_vaddr, _pp, p_filesz, _pm, _pa = struct.unpack_from(
            "<IIQQQQQQ", data, off
        )
        out.append((p_type, p_flags, p_offset, p_vaddr, p_filesz))
    return out


def va_to_off(phdr, va):
    for p_type, _flags, p_offset, p_vaddr, p_filesz in phdr:
        if p_type == PT_LOAD and p_vaddr <= va < p_vaddr + p_filesz:
            return p_offset + (va - p_vaddr)
    return None


def dt_init_field(data, phdr):
    for p_type, _flags, p_offset, _pv, p_filesz in phdr:
        if p_type != PT_DYNAMIC:
            continue
        pos = p_offset
        end = p_offset + p_filesz
        while pos + 16 <= end:
            tag, val = struct.unpack_from("<qQ", data, pos)
            if tag == DT_INIT:
                return pos + 8, val
            if tag == DT_NULL:
                break
            pos += 16
    return None, None


def find_ret(data, phdr):
    exec_loads = [
        (p_offset, p_vaddr, p_filesz)
        for p_type, p_flags, p_offset, p_vaddr, p_filesz in phdr
        if p_type == PT_LOAD and (p_flags & PF_X)
    ]
    for p_offset, p_vaddr, p_filesz in exec_loads:
        blob = data[p_offset : p_offset + p_filesz]
        at = blob.find(RET_PAD)
        if at >= 0:
            return p_vaddr + at
    for p_offset, p_vaddr, p_filesz in exec_loads:
        blob = data[p_offset : p_offset + p_filesz]
        at = blob.find(b"\xc3")
        if at >= 0:
            return p_vaddr + at
    return None


def patch(path):
    with open(path, "r+b") as f:
        data = f.read()
        phdr = phdrs(data)
        field, init = dt_init_field(data, phdr)
        if field is None:
            print(f"no DT_INIT {path}")
            return 0
        off = va_to_off(phdr, init)
        if off is None:
            print(f"DT_INIT {init:#x} is not in a LOAD {path}")
            return 1
        cur = data[off : off + 4]
        if cur.startswith(b"\xc3"):
            print(f"already ret at {init:#x} {path}")
            return 0
        if cur.startswith(PROLOGUE):
            print(f"prologue intact at {init:#x} {path}")
            return 0
        ret_at = find_ret(data, phdr)
        if ret_at is None:
            print(f"no ret in an executable LOAD {path}")
            return 1
        ret_off = va_to_off(phdr, ret_at)
        if ret_off is None or data[ret_off] != 0xC3:
            print(f"ret candidate {ret_at:#x} is not mapped {path}")
            return 1
        f.seek(field)
        f.write(struct.pack("<Q", ret_at))
        f.flush()
        f.seek(field)
        got = struct.unpack("<Q", f.read(8))[0]
        if got != ret_at:
            print(f"write failed at {field:#x} {path}")
            return 1
        print(
            f"retargeted DT_INIT {init:#x} ({cur.hex()}) -> {ret_at:#x} "
            f"field {field:#x} {path}"
        )
        return 0


def main(argv):
    roots = argv[1:] or ["/usr/lib"]
    status = 0
    seen = set()
    for root in roots:
        paths = []
        if os.path.isfile(root):
            paths.append(root)
        else:
            for dirpath, _dirs, files in os.walk(root):
                for name in files:
                    if name.startswith("libLLVM-") and "rust" in name and name.endswith(".so"):
                        paths.append(os.path.join(dirpath, name))
        for path in paths:
            st = os.stat(path)
            key = (st.st_dev, st.st_ino)
            if key in seen:
                continue
            seen.add(key)
            status = max(status, patch(path))
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv))
