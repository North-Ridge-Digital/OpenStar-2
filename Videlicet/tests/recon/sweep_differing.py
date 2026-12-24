"""Print the scenes whose PNG differs between two sweep folders, semicolon separated.

usage: python sweep_differing.py <new-dir> <base-dir>
"""
import hashlib
import os
import sys


def sha(path):
    return hashlib.sha1(open(path, 'rb').read()).hexdigest()


new_dir, base_dir = sys.argv[1], sys.argv[2]
out = []
for name in sorted(os.listdir(new_dir)):
    if not name.endswith('.png'):
        continue
    other = os.path.join(base_dir, name)
    if os.path.exists(other) and sha(os.path.join(new_dir, name)) != sha(other):
        out.append(name[:-4].replace('__', os.sep) + '.peak')
print(';'.join(out))
