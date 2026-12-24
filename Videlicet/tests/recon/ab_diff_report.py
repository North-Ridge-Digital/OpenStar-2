"""Pixel report for an ab_sweep.ps1 output folder: python -B -I ab_diff_report.py <out-dir> [--delete-identical]

Lists every scene whose PNG differs between <out>/base and <out>/new with the number of differing pixels, the largest per-channel difference and the bounding box,
so that wall-clock noise (a handful of pixels by one level) can be told from a change. --delete-identical removes the PNG pairs that are byte-identical (disk space).
"""
import os
import sys

import numpy as np
from PIL import Image

out = sys.argv[1]
delete = "--delete-identical" in sys.argv
base, new = os.path.join(out, "base"), os.path.join(out, "new")
rows = []
for name in sorted(os.listdir(base)):
    if not name.endswith(".png"):
        continue
    a, b = os.path.join(base, name), os.path.join(new, name)
    if not os.path.exists(b):
        rows.append((name, "missing in new"))
        continue
    with open(a, "rb") as fa, open(b, "rb") as fb:
        same = fa.read() == fb.read()
    if same:
        if delete:
            os.remove(a)
            os.remove(b)
        continue
    ia, ib = np.asarray(Image.open(a).convert("RGBA"), dtype=np.int16), np.asarray(Image.open(b).convert("RGBA"), dtype=np.int16)
    if ia.shape != ib.shape:
        rows.append((name, "size differs"))
        continue
    d = np.abs(ia - ib).max(axis=2)
    ys, xs = np.nonzero(d)
    rows.append((name, f"{len(ys)} px, max {int(d.max())}, bbox x {xs.min()}..{xs.max()} y {ys.min()}..{ys.max()}"))
for name, text in rows:
    print(f"{name[:-4]}: {text}")
print(f"{len(rows)} differing")
