"""compare_data.py -- find statics that are initialised in the original
I2JPipeline.exe but zero/absent in a rebuild.

Original side: DWARF variables with a static address (dwarf_globals.json)
that lie in .data/.rdata, sized up to the next known object.  Rebuild side:
`nm -n -S` of the rebuilt exe.  A variable is flagged when the original bytes
are not all zero and every same-named rebuild symbol lies in .bss (or there is
none: ABSENT, usually a constant folded away or a renamed static).  The
reverse case is flagged as INIT: the original keeps the variable in .bss
(zero) but every same-named rebuild symbol is in .data.  Names are matched on
the part before GCC's ".NNNN" suffix.

usage: python -I compare_data.py ORIG.exe dwarf_globals.json NEW.exe NEW.nm
"""
import json, sys, re, collections, pefile

def secs(pe):
    b = pe.OPTIONAL_HEADER.ImageBase
    return {s.Name.rstrip(b'\0').decode(): (b + s.VirtualAddress, b + s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData), s) for s in pe.sections}

def where(sx, a):
    for n, (lo, hi, _) in sx.items():
        if lo <= a < hi:
            return n
    return None

def main(orig, gj, new, nmf):
    po = pefile.PE(orig, fast_load=True); so = secs(po); bo = po.OPTIONAL_HEADER.ImageBase
    pn = pefile.PE(new, fast_load=True); sn = secs(pn)
    g = [v for v in json.load(open(gj)) if v.get('addr')]
    addrs = sorted(set(v['addr'] for v in g))
    nxt = {a: (addrs[i + 1] if i + 1 < len(addrs) else a + 4) for i, a in enumerate(addrs)}
    newsyms = collections.defaultdict(list)
    for ln in open(nmf):
        p = ln.split()
        if len(p) < 3 or p[-2].lower() not in 'dbr':
            continue
        nm = p[-1][1:] if p[-1].startswith('_') else p[-1]; nm = nm.split('.')[0]
        newsyms[nm].append((int(p[0], 16), p[-2]))
        base = re.sub(r'_\d+$', '', nm)
        if base != nm:
            newsyms[base].append((int(p[0], 16), p[-2]))
    seen = set(); rows = []
    for v in g:
        a = v['addr']; s = where(so, a)
        if s == '.bss' and (v['name'], a) not in seen:
            seen.add((v['name'], a))
            cands = newsyms.get(v['name'], [])
            if cands and all(where(sn, x) == '.data' for x, _ in cands):
                rows.append(('INIT', v['cu'] or '?', v['decl_line'] or 0, v['name'], a, 0))
            continue
        if s not in ('.data', '.rdata') or (v['name'], a) in seen:
            continue
        seen.add((v['name'], a))
        size = min(nxt[a] - a, 4096)
        try:
            data = po.get_data(a - bo, size)
        except Exception:
            continue
        if not any(data):
            continue
        cands = newsyms.get(v['name'], [])
        nsec = sorted(set(where(sn, x) for x, _ in cands))
        if not cands:
            state = 'ABSENT'
        elif all(x == '.bss' for x in nsec):
            state = 'BSS'
        else:
            continue
        rows.append((state, v['cu'] or '?', v['decl_line'] or 0, v['name'], a, size))
    for r in sorted(rows):
        print('%-6s %-45s :%-5s %-36s 0x%06x %d' % r)
    print('flagged:', len(rows), file=sys.stderr)

if __name__ == '__main__':
    main(*sys.argv[1:5])
