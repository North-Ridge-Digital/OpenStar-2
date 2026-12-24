"""Compare two render trees frame by frame: differing pixels, max delta, bbox.

usage: python png_diff.py <dir-a> <dir-b>
"""
import os
import sys

import numpy as np
from PIL import Image

a_root, b_root = sys.argv[1], sys.argv[2]
same = total = 0
for scene in sorted(os.listdir(a_root)):
    a_dir = os.path.join(a_root, scene)
    if not os.path.isdir(a_dir):
        continue
    for name in sorted(os.listdir(a_dir)):
        if not name.endswith(".png"):
            continue
        total += 1
        b_path = os.path.join(b_root, scene, name)
        if not os.path.exists(b_path):
            print(f"{scene}/{name}: missing in b")
            continue
        a = np.asarray(Image.open(os.path.join(a_dir, name)).convert("RGBA")).astype(int)
        b = np.asarray(Image.open(b_path).convert("RGBA")).astype(int)
        if a.shape != b.shape:
            print(f"{scene}/{name}: shape {a.shape} vs {b.shape}")
            continue
        d = np.abs(a - b).max(axis=2)
        n = int((d > 0).sum())
        if n == 0:
            same += 1
            continue
        ys, xs = np.nonzero(d)
        print(f"{scene}/{name}: {n} px differ, max {d.max()}, bbox x{xs.min()}-{xs.max()} y{ys.min()}-{ys.max()}")
print(f"identical {same}/{total}")
