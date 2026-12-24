"""compare_enums.py -- compare every GEnumValue table registered with
g_enum_register_static() in the original and in a rebuild.

Both executables address the type name and the value table with immediate
operands just before the call, so the tables are found in the objdump
listing and read from the PE image.  Output: one line per type name.

usage: python -I compare_enums.py ORIG.exe ORIG.dis NEW.exe NEW.dis
"""
import re, struct, sys, pefile


def tables(exe, dis):
    pe = pefile.PE(exe, fast_load=True)
    b = pe.OPTIONAL_HEADER.ImageBase

    def s(a):
        try:
            return pe.get_data(a - b, 120).split(b'\0')[0].decode('latin-1')
        except Exception:
            return None
    lines = open(dis, encoding='utf-8', errors='replace').read().splitlines()
    out = {}
    for i, ln in enumerate(lines):
        if '<_g_enum_register_static>' not in ln or 'call' not in ln:
            continue
        imm = []
        for prev in lines[max(0, i - 8):i]:
            imm += [int(x, 16) for x in re.findall(r'\$0x([0-9a-f]{6})\b', prev)]
        name = tbl = None
        for a in imm:
            t = s(a)
            if t and re.match(r'^[A-Z][A-Za-z0-9_]+$', t):
                name = t
            else:
                tbl = a
        if not name or not tbl:
            continue
        rows, x = [], tbl
        while True:
            v, n, k = struct.unpack('<iII', pe.get_data(x - b, 12))
            x += 12
            if n == 0:
                break
            rows.append((v, s(n), s(k)))
        out[name] = rows
    return out


o = tables(sys.argv[1], sys.argv[2])
n = tables(sys.argv[3], sys.argv[4])
same = 0
for k in sorted(set(o) | set(n)):
    if o.get(k) == n.get(k):
        same += 1
        print('same     %s (%d values)' % (k, len(o[k])))
    else:
        print('DIFFERS  %s\n   orig %s\n   new  %s' % (k, o.get(k), n.get(k)))
print('%d of %d enum types identical' % (same, len(set(o) | set(n))))
