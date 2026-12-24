"""Dump user-module global data from PDB S_*DATA32 records with values. usage: dumpdata.py <dll> <symbols.txt> <user-substring>"""
import re, sys, pefile, struct
dll, symtxt, userpat = sys.argv[1:4]
pe = pefile.PE(dll); base = pe.OPTIONAL_HEADER.ImageBase
secs = {i + 1: s for i, s in enumerate(pe.sections)}
def rd(va, n):
    try: return pe.get_data(va - base, n)
    except Exception: return b''
def cstr(va, wide=False):
    out = b''
    step = 2 if wide else 1
    for i in range(0, 512, step):
        c = rd(va + i, step)
        if not c or c == b'\0' * step: break
        out += c
    return out.decode('utf-16-le' if wide else 'latin-1', 'replace')
cur = None; name = None
for line in open(symtxt, encoding='utf-8', errors='replace'):
    m = re.match(r'\s*Mod (\d+) \| `(.*)`', line)
    if m: cur = m.group(2) if userpat.lower() in m.group(2).lower() else None; continue
    m = re.match(r'\s*\d+ \| S_[GL]DATA32 \[size = \d+\] `(.*)`', line)
    if m and cur: name = m.group(1); continue
    m = re.match(r'\s*type = (.*), addr = (\d+):(\d+)', line)
    if m and cur and name is not None:
        va = base + secs[int(m.group(2))].VirtualAddress + int(m.group(3)); ty = m.group(1)
        raw = rd(va, 16); val = ''
        if '*' in ty and len(raw) >= 4:
            p = struct.unpack('<I', raw[:4])[0]
            if p: val = repr(cstr(p, 'wchar' in ty))
        elif 'char' in ty or 'wchar' in ty:
            val = repr(cstr(va, 'wchar' in ty))
        print(f'{va:#010x} {cur.split(chr(92))[-1]:22s} {name:28s} {ty:45s} {raw[:8].hex()} {val}')
        name = None
