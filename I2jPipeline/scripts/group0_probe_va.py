"""Read string/data bytes at VAs referenced as unk_XXXXXX in the decompilation."""
import sys
import os

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dwarf_parse as dp  # noqa: E402
import i2jpaths  # noqa: E402

# usage: group0_probe_va.py [--build hd|jr] [--binary <exe>] <va> ...


def read_va(pe, va, n=64):
    rva = va - pe.imagebase
    for name, (raw_off, rawsz, vaddr, vsz) in pe.sections.items():
        if vaddr <= rva < vaddr + max(vsz, rawsz):
            off = raw_off + (rva - vaddr)
            return pe.data[off:off + n]
    return None


def main():
    ns, vas = i2jpaths.common_args(description=__doc__, binary=True)
    pe = dp.PE(i2jpaths.binary_path(ns.binary, ns.build))
    for a in vas:
        va = int(a, 16)
        b = read_va(pe, va)
        if b is None:
            print(hex(va), "-> no section")
            continue
        s = b.split(b"\0")[0]
        try:
            txt = s.decode("cp1252")
        except Exception:
            txt = repr(s)
        print("0x%x -> %r  (raw bytes %s)" % (va, txt, b[:24].hex()))


if __name__ == "__main__":
    main()
