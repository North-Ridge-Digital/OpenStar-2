"""Side-by-side sheet: base render | fixed render | engine ScenePreview (resized to match).

usage: python triptych.py <out.png> <base.png> <fix.png> <preview.(jpg|png)>
Also prints the mean absolute RGB difference of each render against the preview
over pixels where the preview alpha is nonzero (lower is closer).
"""
import sys

import numpy as np
from PIL import Image

out, base_p, fix_p, prev_p = sys.argv[1:5]
base = Image.open(base_p).convert("RGBA")
fix = Image.open(fix_p).convert("RGBA")
prev = Image.open(prev_p).convert("RGBA").resize(base.size, Image.LANCZOS)
bg = Image.new("RGBA", base.size, (0, 0, 0, 255))
prev_flat = Image.alpha_composite(bg, prev)
a = np.asarray(prev).astype(int)
mask = a[:, :, 3] > 0
pf = np.asarray(prev_flat).astype(int)[:, :, :3]
for label, im in (("base", base), ("fixed", fix)):
    r = np.asarray(im).astype(int)[:, :, :3]
    d = np.abs(r - pf).mean(axis=2)
    print(f"{label}: mean diff vs preview {d[mask].mean():.2f} over {int(mask.sum())} preview pixels")
sheet = Image.new("RGB", (base.width * 3, base.height))
for i, im in enumerate((base, fix, prev_flat)):
    sheet.paste(im.convert("RGB"), (i * base.width, 0))
sheet.save(out)
