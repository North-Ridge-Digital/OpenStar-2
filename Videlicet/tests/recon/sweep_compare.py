"""Compare two corpus_sweep.ps1 output folders (new vs base).

usage: python -B -I sweep_compare.py <new-dir> <base-dir>
Reports: scenes in each, drawn/skipped/exit differences, warning lines gained or lost, and how many PNGs are
byte-identical. Differing PNGs are listed with their pixel difference so wall-clock noise (a handful of pixels
by one level) can be told from a change.
"""
import csv
import hashlib
import os
import sys

import numpy as np
from PIL import Image


def rows(path):
    with open(os.path.join(path, 'summary.csv'), encoding='utf-8-sig') as f:
        return {r['scene']: r for r in csv.DictReader(f)}


def warnings(path):
    with open(os.path.join(path, 'warnings.csv'), encoding='utf-8-sig') as f:
        return {(r['scene'], r['line']) for r in csv.DictReader(f)}


def png_for(path, scene):
    return os.path.join(path, scene.replace('\\', '__').replace('/', '__').removesuffix('.peak') + '.png')


def sha(path):
    return hashlib.sha1(open(path, 'rb').read()).hexdigest() if os.path.exists(path) else None


new_dir, base_dir = sys.argv[1], sys.argv[2]
a, b = rows(new_dir), rows(base_dir)
print('scenes: new %d, base %d, common %d' % (len(a), len(b), len(set(a) & set(b))))
diff = [s for s in a if s in b and (a[s]['exit'], a[s]['drawn'], a[s]['skipped']) != (b[s]['exit'], b[s]['drawn'], b[s]['skipped'])]
print('exit/drawn/skipped differences:', len(diff))
for s in diff[:10]:
    print('  ', s, a[s], b[s])
wa, wb = warnings(new_dir), warnings(base_dir)
print('warning lines: new %d, base %d, only in new %d, only in base %d' % (len(wa), len(wb), len(wa - wb), len(wb - wa)))
for w in sorted(wa - wb)[:5]:
    print('   only new :', w)
for w in sorted(wb - wa)[:5]:
    print('   only base:', w)
same = differ = 0
worst = []
for s in sorted(set(a) & set(b)):
    pa, pb = png_for(new_dir, s), png_for(base_dir, s)
    if sha(pa) == sha(pb):
        same += 1
        continue
    differ += 1
    x = np.asarray(Image.open(pa).convert('RGBA')).astype(int)
    y = np.asarray(Image.open(pb).convert('RGBA')).astype(int)
    d = np.abs(x - y).max(axis=2) if x.shape == y.shape else None
    worst.append((int((d > 0).sum()) if d is not None else -1, int(d.max()) if d is not None else -1, s))
print('PNGs byte-identical: %d, different: %d' % (same, differ))
worst.sort(reverse=True)
for count, level, s in worst[:12]:
    print('   %6d px differ, max level %3d  %s' % (count, level, s))
