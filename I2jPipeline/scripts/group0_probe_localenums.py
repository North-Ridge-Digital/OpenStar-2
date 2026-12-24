import json
import os
import sys
from collections import Counter

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import render_types as rt  # noqa: E402
import i2jpaths  # noqa: E402

t = json.load(open(os.path.join(i2jpaths.meta_dir(), 'dwarf_types.json')))
m = json.load(open(os.path.join(i2jpaths.meta_dir(), 'cu_manifest.json')))
ty = rt.Types(t, m)
BS = chr(92)
local_enums = {}
for e in t['enums']:
    df = (e.get('decl_file') or '').replace(BS, '/')
    if df.endswith('.c'):
        local_enums[e['die_off']] = e
print('enums declared in .c files:', len(local_enums))

refs = {}


def note(ref, cu, who):
    it = ty.resolve(ref, cu)
    if it is not None and it['die_off'] in local_enums:
        refs.setdefault(it['die_off'], []).append(who)


for td in t['typedefs']:
    note(td.get('type_ref'), td.get('cu'), 'typedef:%s' % td.get('name'))
for s in t['subprograms']:
    note(s.get('type_ref'), s.get('cu'), 'ret:%s' % s.get('name'))
    for p in s.get('params') or []:
        note(p.get('type_ref'), p.get('cu') or s.get('cu'),
             'param:%s(%s)' % (s.get('name'), p.get('name')))
for st in t['structs']:
    for m2 in st.get('members') or []:
        note(m2.get('type_ref'), m2.get('cu') or st.get('cu'),
             'member:%s.%s' % (st.get('name'), m2.get('name')))

print('local enums referenced elsewhere:', len(refs))
for k, v in list(refs.items())[:25]:
    e = local_enums[k]
    print('  ', e.get('name'), '|', e.get('decl_file'), '|', v[:4])

c = Counter()
owners = {}
for e in local_enums.values():
    for v in e.get('values') or []:
        c[v['name']] += 1
        owners.setdefault(v['name'], set()).add(e.get('decl_file'))
print('clashing enumerator names:', sum(1 for k, n in c.items() if n > 1))
for k, n in sorted(c.items()):
    if n > 1:
        print('  clash:', k, 'x%d' % n, sorted(x.split('/')[-1] for x in owners[k])[:6])
