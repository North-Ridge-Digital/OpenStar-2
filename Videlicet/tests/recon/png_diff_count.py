"""Pixel difference between PNGs: python png_diff_count.py a.png b.png [...]  (pairs)

Prints, for each pair, the number of differing pixels and the largest per-channel difference. Used to tell
wall-clock noise (base vs base) from a change (base vs new).
"""
import sys

import numpy as np
from PIL import Image

args = sys.argv[1:]
for a, b in zip(args[0::2], args[1::2]):
    x = np.asarray(Image.open(a).convert('RGBA')).astype(int)
    y = np.asarray(Image.open(b).convert('RGBA')).astype(int)
    if x.shape != y.shape:
        print('%s vs %s: shape %s vs %s' % (a, b, x.shape, y.shape))
        continue
    d = np.abs(x - y).max(axis=2)
    print('%d differing pixels, max channel diff %d  (%s vs %s)' % (int((d > 0).sum()), int(d.max()), a.split('\\')[-1], b.split('\\')[-1]))
