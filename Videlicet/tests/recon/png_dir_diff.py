"""Compare two flat directories of same-named PNGs: differing pixel count per file.

usage: python png_dir_diff.py <dir-a> <dir-b> [min-pixels]
"""
import os
import sys

import numpy as np
from PIL import Image

a_dir, b_dir = sys.argv[1], sys.argv[2]
threshold = int(sys.argv[3]) if len(sys.argv) > 3 else 1
rows = []
for name in sorted(os.listdir(a_dir)):
    if not name.endswith(".png"):
        continue
    b_path = os.path.join(b_dir, name)
    if not os.path.exists(b_path):
        continue
    a = np.asarray(Image.open(os.path.join(a_dir, name)).convert("RGBA")).astype(int)
    b = np.asarray(Image.open(b_path).convert("RGBA")).astype(int)
    if a.shape != b.shape:
        rows.append((10**9, name, "shape differs"))
        continue
    d = np.abs(a - b).max(axis=2)
    n = int((d > 0).sum())
    if n >= threshold:
        rows.append((n, name, f"max delta {int(d.max())}"))
rows.sort(reverse=True)
print(f"{len(rows)} files differ (>= {threshold} pixels)")
for n, name, note in rows:
    print(f"{n:8d}  {name}  {note}")
