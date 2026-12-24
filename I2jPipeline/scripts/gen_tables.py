import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vendor'))
from elftools.dwarf.enums import ENUM_DW_TAG as DW_TAG, ENUM_DW_AT as DW_AT


def fmt(d, prefix):
    inv = {}
    for k, v in d.items():
        if not isinstance(v, int):
            continue
        name = k[len(prefix):].lower() if k.startswith(prefix) else k.lower()
        inv.setdefault(v, name)
    items = sorted(inv.items())
    lines = []
    for i in range(0, len(items), 3):
        chunk = ', '.join('0x%04x: "%s"' % (v, n) for v, n in items[i:i + 3])
        lines.append('    ' + chunk + ',')
    return '\n'.join(lines)


print('=== DW_TAG ===')
print(fmt(DW_TAG, 'DW_TAG_'))
print('=== DW_AT ===')
print(fmt(DW_AT, 'DW_AT_'))
