"""List U_BOOT_CMD entries (name, maxargs, repeatable, cmd, usage) in a raw u-boot image.
usage: python -I cmdtab.py <image> [base-hex]"""
import sys, struct
d = open(sys.argv[1], 'rb').read(); base = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0x80700000
def s(a):
    o = a - base
    if not (0 <= o < len(d)): return None
    e = d.find(b'\0', o)
    t = d[o:e]
    return t.decode('latin1') if t and all(32 <= c < 127 or c in (9, 10) for c in t) else None
best = []
for off in range(0, len(d) - 24, 4):
    run = []
    o = off
    while o + 24 <= len(d):
        n, m, r, c, u, h = struct.unpack_from('<6I', d, o)
        if not (s(n) and 0 < m <= 64 and r in (0, 1) and base <= c < base + len(d) and s(u) is not None): break
        run.append((s(n), m, r, c, s(u)))
        o += 24
    if len(run) > len(best): best = run; start = off
print(f"table at file {start:#x}, {len(best)} entries")
for n, m, r, c, u in best: print(f"  {n:16s} max {m:2d} rep {r} cmd {c:#010x}  {u.strip()[:50]}")
