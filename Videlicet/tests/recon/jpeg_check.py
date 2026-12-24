"""Compares the reconstructed IFL image readers (build/ifl_dump.exe) with an independent decoder (Pillow / libjpeg-turbo, libpng, ...) on real files.
usage: python -I jpeg_check.py <ifl_dump.exe> <scratch dir> <file or directory> [<file or directory> ...] [--limit n]
The inputs are only read; the decoded PNM files go to the scratch directory. Prints one line per file that differs or is not converted and a summary:
  identical : every pixel of the IFL reader equals Pillow's
  differs   : the largest channel difference is reported
Pillow is used only as the reference: it is not part of the repository."""
import os
import subprocess
import sys

import numpy as np
from PIL import Image

exe, scratch = sys.argv[1], sys.argv[2]
limit = None
ext = None
paths = []
args = sys.argv[3:]
while args:
    a = args.pop(0)
    if a == "--limit":
        limit = int(args.pop(0))
    elif a == "--ext":
        ext = tuple(x.lower() for x in args.pop(0).split(","))
    else:
        paths.append(a)
os.makedirs(scratch, exist_ok=True)
files = []
for p in paths:
    if os.path.isdir(p):
        for root, _, names in os.walk(p):
            for n in sorted(names):
                files.append(os.path.join(root, n))
    else:
        files.append(p)
if ext:
    files = [f for f in files if f.lower().endswith(ext)]
if limit:
    files = files[:limit]
same = differ = refused = 0
worst = 0
for number, f in enumerate(files):
    out = os.path.join(scratch, "out%d.pnm" % number)
    r = subprocess.run([exe, f, out], capture_output=True, text=True)
    if r.returncode != 0:
        refused += 1
        print("NOT CONVERTED %s: %s" % (f, r.stdout.strip()))
        continue
    try:
        with Image.open(f) as ref_image:
            ref_image.load()
            ref = ref_image.copy()
            mode_a = ref_image.mode
            has_transparency = "transparency" in ref_image.info
    except Exception as e:  # the reference cannot read it either
        print("REFERENCE FAILED %s: %s" % (f, e))
        continue
    with Image.open(out) as mine_image:
        mine_image.load()
        mine = mine_image.copy()
    if mode_a in ("P", "PA"):
        ref = ref.convert("RGBA" if has_transparency else "RGB")
    elif mode_a not in ("L", "RGB", "RGBA", "LA"):
        ref = ref.convert("RGB")
    a = np.asarray(ref).astype(int)
    b = np.asarray(mine).astype(int)
    if os.path.exists(out + ".alpha"):
        al = np.frombuffer(open(out + ".alpha", "rb").read(), dtype=np.uint8).reshape(b.shape[0], b.shape[1], 1).astype(int)
        b = np.concatenate([b if b.ndim == 3 else b[:, :, None], al], axis=2)
    if a.shape != b.shape:
        differ += 1
        print("SHAPE DIFFERS %s: reference %s, ifl %s" % (f, a.shape, b.shape))
        continue
    d = int(np.abs(a - b).max()) if a.size else 0
    if d == 0:
        same += 1
    else:
        differ += 1
        worst = max(worst, d)
        print("DIFFERS %s: max channel difference %d, %d of %d samples" % (f, d, int((a != b).sum()), a.size))
print("files %d: identical %d, differ %d (largest difference %d), not converted %d" % (len(files), same, differ, worst, refused))
