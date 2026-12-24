"""For each function IDA found in the ORIGINAL image, look for a (masked) byte match in the rebuilt image.

usage: python -I cmp_reverse.py <original.bin> <ida.json> <rebuilt-dir> [base-hex]
Lists original functions with no counterpart (candidate TWC additions / changed code), with
the rebuilt symbol that sits at the closest shifted address for orientation.
"""
import sys, os, json, struct, re, bisect

orig_p, ida_p, rdir = sys.argv[1:4]
base = int(sys.argv[4], 16) if len(sys.argv) > 4 else 0x80700000
orig = open(orig_p, 'rb').read()
reb = open(os.path.join(rdir, 'u-boot.bin'), 'rb').read()
hi = base + 0x200000

def mask(b):
    out = bytearray(b)
    for i in range(0, len(b) - 3, 4):
        w = struct.unpack_from('<I', b, i)[0]
        if (w >> 25) & 7 == 5 and (w >> 28) != 0xF:
            struct.pack_into('<I', out, i, w & 0xFF000000)
        elif base <= w < hi:
            struct.pack_into('<I', out, i, 0xDEADBEEF)
    return bytes(out)

mreb = mask(reb)
syms = []
for line in open(os.path.join(rdir, 'System.map')):
    m = re.match(r'([0-9a-f]{8}) (\w) (\S+)', line)
    if m and m.group(2) in 'tT':
        syms.append((int(m.group(1), 16), m.group(3)))
syms.sort()
saddr = [s[0] for s in syms]

def symat(a):
    i = bisect.bisect_right(saddr, a) - 1
    return f"{syms[i][1]}+{a - syms[i][0]:#x}" if i >= 0 else "?"

funcs = json.load(open(ida_p))['functions']
miss = 0; missb = 0; hit = 0; hitb = 0
lines = []
for f in sorted(funcs, key=lambda f: f['start']):
    a, e = f['start'], f['end']
    b = orig[a - base:e - base]
    if len(b) < 12:
        continue
    j = mreb.find(mask(b))
    if j >= 0:
        hit += 1; hitb += len(b)
    else:
        miss += 1; missb += len(b)
        lines.append(f"  {a:#010x} {len(b):6d}  {f['name']:<16s} strings={[s[:40] for s in f['strings']][:3]}")
print(f"original functions (>=12 B) with masked match in rebuilt: {hit} ({hitb} B); without: {miss} ({missb} B)")
print("\n".join(lines))
