"""Word-level alignment of two raw images (difflib on 32-bit words): how many words of the original
are reproduced verbatim / after masking B/BL offsets and link-range literals.
usage: python -I wordalign.py <original.bin> <rebuilt.bin> [base-hex]"""
import sys, struct, difflib
o = open(sys.argv[1], 'rb').read(); r = open(sys.argv[2], 'rb').read()
base = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x80700000
def words(b): return list(struct.unpack('<%dI' % (len(b) // 4), b[:len(b) // 4 * 4]))
def mask(ws):
    out = []
    for w in ws:
        if (w >> 25) & 7 == 5 and (w >> 28) != 0xF: out.append(w & 0xFF000000)
        elif base <= w < base + 0x200000: out.append(0xDEADBEEF)
        else: out.append(w)
    return out
ow, rw = words(o), words(r)
for name, a, b in (('exact', ow, rw), ('masked', mask(ow), mask(rw))):
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    m = sum(bl.size for bl in sm.get_matching_blocks())
    print(f"{name:6s}: {m}/{len(a)} original words matched in order ({100.0 * m / len(a):.2f}%)")
    if name == 'masked':
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag != 'equal':
                print(f"   {tag:7s} orig {base + 4*i1:#010x}..{base + 4*i2:#010x} ({4*(i2-i1)} B)  rebuilt {base + 4*j1:#010x}..{base + 4*j2:#010x} ({4*(j2-j1)} B)")
