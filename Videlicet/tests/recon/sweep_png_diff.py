"""Compare two corpus_sweep.ps1 output folders scene by scene.

  python tests/recon/sweep_png_diff.py <base-dir> <new-dir> [--pixels N] [--level L] [--only SUBSTRING]

Renders are not bit-reproducible even with one binary (wall-clock text, GPU rounding: a few pixels differ by one level between two
runs of the same exe), so a byte hash is too strict. A scene counts as "same" when the PNG bytes match, or when at most N pixels
(default 64) differ and none by more than L levels (default 8). Everything else is listed with its difference bounding box.
Also compares the summary.csv rows (exit code, drawn, skipped, fatal) and warnings.csv lines.
"""
import argparse, csv, hashlib, os, sys
import numpy as np
from PIL import Image

def sha(path):
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()

def rows(folder, name):
    path = os.path.join(folder, name)
    if not os.path.exists(path):
        return []
    with open(path, newline="") as f:
        return list(csv.DictReader(f))

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("base"); ap.add_argument("new")
    ap.add_argument("--pixels", type=int, default=64)
    ap.add_argument("--level", type=int, default=8)
    ap.add_argument("--only", default="")
    args = ap.parse_args()
    names = sorted(n for n in os.listdir(args.base) if n.lower().endswith(".png") and args.only in n)
    identical = near = 0
    different = []
    missing = []
    for name in names:
        a, b = os.path.join(args.base, name), os.path.join(args.new, name)
        if not os.path.exists(b):
            missing.append(name); continue
        if sha(a) == sha(b):
            identical += 1; continue
        ia = np.asarray(Image.open(a).convert("RGBA")).astype(int)
        ib = np.asarray(Image.open(b).convert("RGBA")).astype(int)
        if ia.shape != ib.shape:
            different.append((name, "shape %s vs %s" % (ia.shape, ib.shape))); continue
        d = np.abs(ia - ib).max(axis=2)
        ys, xs = np.nonzero(d)
        if len(ys) <= args.pixels and d.max() <= args.level:
            near += 1; continue
        different.append((name, "%d pixels differ, max %d, box x %d..%d y %d..%d" % (len(ys), d.max(), xs.min(), xs.max(), ys.min(), ys.max())))
    print("scenes %d  byte-identical %d  near-identical (<=%d px, <=%d levels) %d  different %d  missing %d" %
          (len(names), identical, args.pixels, args.level, near, len(different), len(missing)))
    for name, text in different: print("  DIFF", name, text)
    for name in missing: print("  MISSING", name)
    sb, sn = rows(args.base, "summary.csv"), rows(args.new, "summary.csv")
    if not sb or "skipped" not in sb[0]:
        return  # not a corpus_sweep.ps1 folder (for example the A/B stills of docs/IMAGE_CLIP_MODES_EVIDENCE.md)
    def clean(r): return [x for x in r if x["exit"] == "0" and x["skipped"] == "0"]
    print("summary base: %d rows, %d clean, %d fatal | new: %d rows, %d clean, %d fatal" %
          (len(sb), len(clean(sb)), sum(1 for x in sb if x["exit"] != "0"), len(sn), len(clean(sn)), sum(1 for x in sn if x["exit"] != "0")))
    dm = {x["scene"]: (x["exit"], x["drawn"], x["skipped"]) for x in sb}
    for x in sn:
        if dm.get(x["scene"]) != (x["exit"], x["drawn"], x["skipped"]):
            print("  SUMMARY DIFF", x["scene"], dm.get(x["scene"]), "->", (x["exit"], x["drawn"], x["skipped"]))
    wb = {(x["scene"], x["line"]) for x in rows(args.base, "warnings.csv")}
    wn = {(x["scene"], x["line"]) for x in rows(args.new, "warnings.csv")}
    for item in sorted(wn - wb): print("  NEW WARNING", item)
    for item in sorted(wb - wn): print("  GONE WARNING", item)

if __name__ == "__main__":
    main()
