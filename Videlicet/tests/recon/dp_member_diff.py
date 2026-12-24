"""Member-level diff of same-named DataPool *.dp files in two directories (read-only).

usage: python dp_member_diff.py <unit viz dir> <other dp dir> <name> [<name> ...]
A .dp member line looks like `string locId;  // source`; prints members declared only
by the unit's file, only by the other file, and members whose source comment differs.
"""
import os
import re
import sys

a, b = sys.argv[1], sys.argv[2]


def members(path):
    out = {}
    for line in open(path, "rb").read().decode("latin1").splitlines():
        m = re.match(r"\s*(\w+)\s+(\w+)\s*;\s*(?://\s*(.*))?$", line)
        if m:
            out[m.group(2)] = (m.group(1), (m.group(3) or "").strip())
    return out


for n in sys.argv[3:]:
    ma, mb = members(os.path.join(a, n)), members(os.path.join(b, n))
    changed = sorted(k for k in set(ma) & set(mb) if ma[k] != mb[k])
    print(f"{n}: unit {len(ma)} other {len(mb)}")
    print("   only unit :", sorted(set(ma) - set(mb)))
    print("   only other:", sorted(set(mb) - set(ma)))
    print("   changed   :", changed)
