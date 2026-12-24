"""Reads the output of scene_edit_renders.ps1 (<dir>/<label>_{o1,b1,o2,b2}.png, drawn.txt) and classifies every proof scene.

usage: python -I scene_edit_render_report.py <dir>

o = the original corpus file, b = the file the editor built. For every scene the four renders are compared pairwise (differing pixels, largest channel delta):
  identical : original and built renders are pixel identical
  noise     : the original/built differences are no larger than 1.5 x the larger run to run difference (o1-o2, b1-b2) plus 32 px
  CHANGED   : anything else
A scene whose `drawn=` summary line differs between original and built is listed with the lines.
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
    stems = sorted({f[:-7] for f in os.listdir(folder) if f.endswith("_o1.png")})
    drawn = collections.defaultdict(dict)
    dpath = os.path.join(folder, "drawn.txt")
    if os.path.exists(dpath):
        for line in open(dpath, encoding="utf-8"):
            parts = line.rstrip("\n").split("\t")
            if len(parts) == 3:
                drawn[parts[0]][parts[1]] = parts[2]
    counts = collections.Counter()
    for s in stems:
        im = {k: load(os.path.join(folder, f"{s}_{k}.png")) for k in ("o1", "o2", "b1", "b2")}
        noise_o, noise_b = diff(im["o1"], im["o2"]), diff(im["b1"], im["b2"])
        cross = [diff(im["o1"], im["b1"]), diff(im["o2"], im["b2"]), diff(im["o1"], im["b2"]), diff(im["o2"], im["b1"])]
        worst = max(c[0] for c in cross)
        bound = max(noise_o[0], noise_b[0]) * 1.5 + 32
        if worst == 0:
            cls = "identical"
        elif worst <= bound:
            cls = "noise"
        else:
            cls = "CHANGED"
        d_o = {drawn[s].get("o1"), drawn[s].get("o2")}
        d_b = {drawn[s].get("b1"), drawn[s].get("b2")}
        drawn_note = "" if d_o == d_b else "  drawn= differs: orig %s built %s" % (sorted(map(str, d_o)), sorted(map(str, d_b)))
        counts[cls] += 1
        lit = float((im["o1"][:, :, :3].max(axis=2) > 8).mean())
        drawn_o = str(drawn[s].get("o1", "")).split(" ")[0]
        print("%-52s %-9s run-to-run orig %s built %s; orig/built worst %d px (bound %d), max delta %d; %s, %.1f%% of the pixels lit%s" % (
            s, cls, noise_o, noise_b, worst, bound, max(c[1] for c in cross), drawn_o, 100 * lit, drawn_note))
    print(dict(counts))


main()
