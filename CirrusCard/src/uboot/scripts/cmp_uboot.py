"""Compare an original raw u-boot image with a rebuilt u-boot.bin + System.map.

usage: python -I cmp_uboot.py <original.bin> <rebuilt-dir> [base-hex]
Reports overall byte equality and per-function matching:
  same    - bytes identical at the same address
  shifted - identical after masking BL/B offsets and link-range literals, found at another address
  masked  - identical at same address only after masking
  diff    - no (masked) match anywhere in the original
"""
import sys, os, hashlib, struct, re, collections

orig_p, rdir = sys.argv[1], sys.argv[2]
base = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0x80700000
orig = open(orig_p, 'rb').read()
reb = open(os.path.join(rdir, 'u-boot.bin'), 'rb').read()

def sha(b): return hashlib.sha256(b).hexdigest()

print(f"original {orig_p}: {len(orig)} B sha256 {sha(orig)}")
print(f"rebuilt  {rdir}/u-boot.bin: {len(reb)} B sha256 {sha(reb)}")
n = min(len(orig), len(reb))
eq = sum(1 for i in range(n) if orig[i] == reb[i])
print(f"same-offset equal bytes: {eq}/{max(len(orig), len(reb))} ({100.0*eq/max(len(orig), len(reb)):.2f}%)")
diffs = [i for i in range(n) if orig[i] != reb[i]]
if diffs:
    print(f"first differing offset: {diffs[0]:#x}; last: {diffs[-1]:#x}; differing bytes in common span: {len(diffs)}")
    # contiguous diff runs
    runs = []
    s = p = diffs[0]
    for d in diffs[1:]:
        if d > p + 16:
            runs.append((s, p)); s = d
        p = d
    runs.append((s, p))
    print(f"diff runs (gap>16 merged): {len(runs)}")
    for a, b in runs[:40]:
        print(f"   {base+a:#010x}..{base+b:#010x} ({b-a+1} B)")

hi = base + max(len(orig), len(reb)) + 0x100000

def mask(b):
    out = bytearray(b)
    for i in range(0, len(b) - 3, 4):
        w = struct.unpack_from('<I', b, i)[0]
        if (w >> 25) & 7 == 5 and (w >> 28) != 0xF:          # B/BL imm24
            struct.pack_into('<I', out, i, w & 0xFF000000)
        elif base <= w < hi:                                  # link-range literal
            struct.pack_into('<I', out, i, 0xDEADBEEF)
    return bytes(out)

syms = []
for line in open(os.path.join(rdir, 'System.map')):
    m = re.match(r'([0-9a-f]{8}) (\w) (\S+)', line)
    if m:
        syms.append((int(m.group(1), 16), m.group(2), m.group(3)))
syms.sort()
text = [s for s in syms if s[1] in 'tT' and base <= s[0] < base + len(reb)]
morig = mask(orig)
stats = collections.Counter()
rows = []
for i, (a, t, name) in enumerate(text):
    end = text[i+1][0] if i + 1 < len(text) else None
    if end is None:
        nxt = [s[0] for s in syms if s[0] > a]
        end = min(nxt) if nxt else base + len(reb)
    off, size = a - base, end - a
    if size <= 0 or size > 0x10000:
        continue
    rb = reb[off:off+size]
    ob = orig[off:off+size]
    if rb == ob:
        k = 'same'; where = a
    else:
        mrb = mask(rb)
        if mrb == mask(ob):
            k = 'masked'; where = a
        else:
            j = morig.find(mrb) if size >= 16 else -1
            if j >= 0 and j % 4 == 0:
                k = 'shifted'; where = base + j
            else:
                k = 'diff'; where = None
    stats[k] += 1
    stats[k + '_bytes'] += size
    rows.append((k, a, size, name, where))
print("\nper-function (text symbols of rebuilt image):")
for k in ('same', 'masked', 'shifted', 'diff'):
    print(f"  {k:8s} {stats[k]:5d} functions {stats[k+'_bytes']:7d} B")
print("\nfunctions without a (masked) match in the original:")
for k, a, size, name, where in rows:
    if k == 'diff':
        print(f"  {a:#010x} {size:6d} {name}")
shifted = [r for r in rows if r[0] == 'shifted']
if shifted:
    deltas = collections.Counter(r[4] - r[1] for r in shifted)
    print("\nshift deltas (orig - rebuilt) of shifted functions:", ", ".join(f"{d:+#x} x{c}" for d, c in deltas.most_common(10)))
