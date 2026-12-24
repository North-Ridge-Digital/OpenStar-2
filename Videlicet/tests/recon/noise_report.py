"""Reads the output of rerender_noise.ps1 (<dir>/<unit>/<scene>_{b1,a1,b2,a2}.png, drawn.txt) and classifies each scene.

usage: python -I noise_report.py <dir>/<unit>

For every scene the four renders are compared pairwise (differing pixels, largest channel delta). b = old binary, a = new binary:
  noise    : every old/new pair differs by no more than 1.5 x the larger run to run difference of one binary (b1-b2, a1-a2) + 32 px
  CHANGED  : every old/new pair exceeds that bound (not explained by noise)
  mixed    : anything else (listed for a closer look)
A scene whose `drawn=` summary line differs between binaries is listed separately.
"""
import collections
import os
import sys

import numpy as np
from PIL import Image


def load(path):
    return np.asarray(Image.open(path).convert("RGBA")).astype(int)


def diff(a, b):
    if a.shape != b.shape:
        return (10**9, 255)
    d = np.abs(a - b).max(axis=2)
    return (int((d > 0).sum()), int(d.max()))


def main():
    folder = sys.argv[1]
    stems = sorted({f[:-7] for f in os.listdir(folder) if f.endswith("_b1.png")})
    drawn = collections.defaultdict(dict)
    dpath = os.path.join(folder, "drawn.txt")
    if os.path.exists(dpath):
        for line in open(dpath, encoding="utf-8"):
            parts = line.rstrip("\n").split("\t")
            if len(parts) == 3:
                drawn[parts[0]][parts[1]] = parts[2]
    counts = collections.Counter()
    for stem in stems:
        im = {k: load(os.path.join(folder, "%s_%s.png" % (stem, k))) for k in ("b1", "a1", "b2", "a2")}
        self_b = diff(im["b1"], im["b2"])
        self_a = diff(im["a1"], im["a2"])
        cross = [diff(im["b1"], im["a1"]), diff(im["b1"], im["a2"]), diff(im["b2"], im["a1"]), diff(im["b2"], im["a2"])]
        self_max = max(self_b[0], self_a[0])
        bound = self_max * 1.5 + 32  # runs of one binary differ by this much among themselves; allow the same spread across binaries
        if max(c[0] for c in cross) <= bound:
            verdict = "noise"
        elif min(c[0] for c in cross) > bound:
            verdict = "CHANGED"
        else:
            verdict = "mixed"
        counts[verdict] += 1
        d = drawn.get(stem, {})
        dd = " drawn:" + "/".join(d.get(k, "?").replace("drawn=", "").split(" ")[0] for k in ("b1", "a1", "b2", "a2")) if d else ""
        print("%-8s %-62s self b %6d px (max %3d) a %6d px (max %3d) cross %s%s" % (
            verdict, stem[:62], self_b[0], self_b[1], self_a[0], self_a[1], ",".join("%d" % c[0] for c in cross), dd))
    print(dict(counts))


if __name__ == "__main__":
    main()
