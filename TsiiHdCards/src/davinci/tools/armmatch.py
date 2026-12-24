#!/usr/bin/env python3
"""Transfer function names between ARM ELF executables built from the same sources.

Reference binaries keep a .symtab (captest, pciutil on the encoder ramdisk); the shipped
apps are stripped.  Every function is reduced to a position-independent signature:
each 32-bit word is kept, except that B/BL offsets are masked and any word that points
into the image (literal-pool address constants) is masked.  Identical signatures are
taken as the same function (only unique matches are reported; the symbol size is the compared length).  Target boundaries come
from the IDA export JSON (decomp_native/davinci-arm/<side>/<name>.json).

usage: armmatch.py <out.json> <target.elf> <target_ida.json> <ref.elf>...
"""
import json, struct, sys


def load_elf(path):
    d = open(path, "rb").read()
    e_phoff, e_shoff = struct.unpack_from("<II", d, 28)
    e_phentsize, e_phnum, e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHHHH", d, 42)
    segs = []
    for i in range(e_phnum):
        p_type, p_off, p_vaddr, _, p_filesz, _, _, _ = struct.unpack_from("<8I", d, e_phoff + i * 32)
        if p_type == 1:
            segs.append((p_vaddr, p_off, p_filesz))
    syms = []
    try:
        shdrs = [struct.unpack_from("<10I", d, e_shoff + i * 40) for i in range(e_shnum)]
        for sh in shdrs:
            if sh[1] == 2:  # SHT_SYMTAB
                strtab = shdrs[sh[6]]
                for j in range(sh[5] // 16):
                    nm, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, sh[4] + j * 16)
                    if info & 0xF == 2 and shndx and size:
                        s = d[strtab[4] + nm: d.index(b"\0", strtab[4] + nm)].decode()
                        syms.append((s, val & ~1, size))
    except (struct.error, IndexError, ValueError):
        pass
    lo = min(s[0] for s in segs)
    hi = max(s[0] + s[2] for s in segs)
    return d, segs, syms, lo, hi


def read(elf, va, n):
    d, segs = elf[0], elf[1]
    for v, o, sz in segs:
        if v <= va < v + sz:
            return d[o + va - v: o + va - v + n]
    return b""


def words(elf, start, size):
    lo, hi = elf[3], elf[4]
    b = read(elf, start, size)
    out = []
    for i in range(0, len(b) - 3, 4):
        w = struct.unpack_from("<I", b, i)[0]
        if (w >> 25) & 7 == 5 and (w >> 28) != 0xF:   # B/BL
            w &= 0xFF000000
        elif lo <= w < hi + 0x10000:                    # address constant
            w = 0xADD0ADD0
        out.append(w)
    return tuple(out)


def main():
    out, tgt, tjson = sys.argv[1:4]
    refs = sys.argv[4:]
    T = load_elf(tgt)
    tf = [f for f in json.load(open(tjson))["functions"] if not f["thunk"]]
    # reference function = (name, normalised words over its symbol size); a target function
    # matches when the words at its IDA start equal the reference words (IDA ends functions
    # before the literal pool, so the symbol size is the authoritative length).
    index = {}
    for r in refs:
        R = load_elf(r)
        for nm, va, size in R[2]:
            w = words(R, va, size)
            if len(w) >= 3:
                index.setdefault(w[:3], []).append((nm, w))
    res, n = [], 0
    for f in tf:
        head = words(T, f["start"], 12)
        names = set()
        for nm, w in index.get(head, ()):
            if words(T, f["start"], 4 * len(w)) == w:
                names.add(nm)
        names = sorted(names)
        if len(names) == 1:
            n += 1
        res.append({"start": f["start"], "end": f["end"], "ida_name": f["name"],
                    "match": names[0] if len(names) == 1 else None, "candidates": names if len(names) > 1 else []})
    json.dump(res, open(out, "w"), indent=0)
    print(f"{tgt}: {n} of {len(tf)} functions named from {len(refs)} reference(s)")


if __name__ == "__main__":
    main()
