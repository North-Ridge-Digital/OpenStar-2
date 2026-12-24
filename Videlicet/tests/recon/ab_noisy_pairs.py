"""For the scenes whose base render differs run to run, compare pixel differences: base1 vs base2 (noise) and
base1 vs new1 / base1 vs new2.

usage: python ab_noisy_pairs.py <ab_scenes.txt> <png-dir>
"""
import os
import re
import sys

import numpy as np
from PIL import Image


def load(path):
    return np.asarray(Image.open(path).convert('RGBA')).astype(int)


def diff(a, b):
    d = np.abs(a - b).max(axis=2)
    return int((d > 0).sum()), int(d.max())


rows = []
for line in open(sys.argv[1], encoding='utf-8-sig'):
    runs = re.findall(r'(base1|new1|base2|new2) drawn=(\S+) (\S+)', line)
    if len(runs) != 4 or runs[0][2] == runs[2][2]:
        continue
    scene = line.split(' ')[0]
    name = scene.replace(os.sep, '__')[:-5]
    png = {tag: load(os.path.join(sys.argv[2], '%s.%s.png' % (name, tag))) for tag in ('base1', 'base2', 'new1', 'new2')}
    noise = diff(png['base1'], png['base2'])
    n1, n2 = diff(png['base1'], png['new1']), diff(png['base2'], png['new2'])
    rows.append((scene, noise, n1, n2))
print('%-62s %-16s %-16s %-16s' % ('scene', 'base1/base2', 'base1/new1', 'base2/new2'))
for scene, noise, n1, n2 in rows:
    print('%-62s %6d px L%-4d %6d px L%-4d %6d px L%-4d' % (scene[-62:], noise[0], noise[1], n1[0], n1[1], n2[0], n2[1]))
worst_noise = max(r[1][0] for r in rows)
worst_new = max(max(r[2][0], r[3][0]) for r in rows)
print('largest base-vs-base difference: %d px; largest base-vs-new difference: %d px' % (worst_noise, worst_new))
