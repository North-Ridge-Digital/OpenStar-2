import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import render_types as rt  # noqa: E402
import i2jpaths  # noqa: E402

t = json.load(open(os.path.join(i2jpaths.meta_dir(), 'dwarf_types.json')))
m = json.load(open(os.path.join(i2jpaths.meta_dir(), 'cu_manifest.json')))
ty = rt.Types(t, m)

target = 0x1bce5b
for it in t['structs']:
    if it['die_off'] == target or (it.get('name') in (None, 'I2jHealthMonSample')
                                   and it['die_off'] == target):
        print('FOUND in structs:', {k: v for k, v in it.items() if k != 'members'})
        print('members:', [(mm.get('name'), mm.get('type_ref')) for mm in (it.get('members') or [])][:8])
missing = True
for group in ('structs', 'derived_types', 'typedefs'):
    for it in t[group]:
        if it['die_off'] == target:
            print('group', group, '->', it.get('kind'), it.get('name'))
            missing = False
if missing:
    print('DIE 0x1bce5b NOT IN ANY GROUP')

# who references it
for td in t['typedefs']:
    if td.get('name') == 'I2jHealthMonSample':
        print('typedef:', td)
