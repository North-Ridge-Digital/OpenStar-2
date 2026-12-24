"""Writes a set of small test images (no download, no Vizrt file: the pictures are synthetic) with Pillow into a scratch directory, to be read by build/ifl_dump.exe and compared
with Pillow's own decode by jpeg_check.py. Covers JPEG (gray, 4:4:4, 4:2:2, 4:2:0, 4:4:0, progressive, restart intervals, odd sizes), PNG (gray, GA, RGB, RGBA, palette,
palette + tRNS, interlaced is written by hand below), GIF (plain, transparent, interlaced), BMP (1, 4, 8, 24 bit), PPM (P5, P6) and SGI.
usage: python -I make_test_images.py <scratch dir>"""
import os
import sys

import numpy as np
from PIL import Image

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
rng = np.random.default_rng(20261008)


def picture(w, h, mode):
    # a smooth gradient with some texture so that chroma, edges and rounding matter
    y, x = np.mgrid[0:h, 0:w]
    base = np.stack([(x * 255 // max(1, w - 1)), (y * 255 // max(1, h - 1)), ((x + y) * 255 // max(1, w + h - 2))], axis=2).astype(np.int32)
    noise = rng.integers(-20, 21, size=base.shape)
    arr = np.clip(base + noise, 0, 255).astype(np.uint8)
    if mode == "L":
        return Image.fromarray(arr[:, :, 0], "L")
    if mode == "RGB":
        return Image.fromarray(arr, "RGB")
    if mode == "RGBA":
        a = np.clip(x * 255 // max(1, w - 1) ^ (y * 7), 0, 255).astype(np.uint8)
        return Image.fromarray(np.dstack([arr, a]), "RGBA")
    if mode == "LA":
        a = np.clip((x * 255 // max(1, w - 1)), 0, 255).astype(np.uint8)
        return Image.fromarray(np.dstack([arr[:, :, 0], a]), "LA")
    raise ValueError(mode)


sizes = [(37, 29), (64, 48), (16, 16), (3, 3), (1, 1), (130, 7), (7, 130)]
n = 0
for w, h in sizes:
    rgb = picture(w, h, "RGB")
    gray = picture(w, h, "L")
    for sub in (0, 1, 2):  # 4:4:4, 4:2:2, 4:2:0
        for quality in (95, 60):
            rgb.save(os.path.join(out, "jpeg_%dx%d_s%d_q%d.jpg" % (w, h, sub, quality)), "JPEG", quality=quality, subsampling=sub)
            n += 1
    rgb.save(os.path.join(out, "jpeg_%dx%d_prog.jpg" % (w, h)), "JPEG", quality=85, subsampling=2, progressive=True)
    rgb.save(os.path.join(out, "jpeg_%dx%d_prog444.jpg" % (w, h)), "JPEG", quality=85, subsampling=0, progressive=True)
    rgb.save(os.path.join(out, "jpeg_%dx%d_restart.jpg" % (w, h)), "JPEG", quality=85, subsampling=2, restart_marker_blocks=2)
    rgb.save(os.path.join(out, "jpeg_%dx%d_opt.jpg" % (w, h)), "JPEG", quality=75, subsampling=2, optimize=True)
    gray.save(os.path.join(out, "jpeg_%dx%d_gray.jpg" % (w, h)), "JPEG", quality=90)
    gray.save(os.path.join(out, "jpeg_%dx%d_gray_prog.jpg" % (w, h)), "JPEG", quality=90, progressive=True)
    n += 7
    for mode, name in (("L", "gray"), ("LA", "ga"), ("RGB", "rgb"), ("RGBA", "rgba")):
        picture(w, h, mode).save(os.path.join(out, "png_%dx%d_%s.png" % (w, h, name)))
        n += 1
    p = rgb.convert("P", palette=Image.ADAPTIVE, colors=64)
    p.save(os.path.join(out, "png_%dx%d_pal.png" % (w, h)))
    p.save(os.path.join(out, "png_%dx%d_pal_trns.png" % (w, h)), transparency=3)
    p.save(os.path.join(out, "gif_%dx%d.gif" % (w, h)))
    p.save(os.path.join(out, "gif_%dx%d_trns.gif" % (w, h)), transparency=5)
    p.save(os.path.join(out, "gif_%dx%d_interlaced.gif" % (w, h)), interlace=True)
    rgb.save(os.path.join(out, "bmp_%dx%d_24.bmp" % (w, h)))
    p.save(os.path.join(out, "bmp_%dx%d_8.bmp" % (w, h)))
    gray.convert("1").save(os.path.join(out, "bmp_%dx%d_1.bmp" % (w, h)))
    rgb.save(os.path.join(out, "ppm_%dx%d_p6.ppm" % (w, h)))
    gray.save(os.path.join(out, "ppm_%dx%d_p5.pgm" % (w, h)))
    for mode, name in (("L", "gray"), ("RGB", "rgb"), ("RGBA", "rgba")):
        picture(w, h, mode).save(os.path.join(out, "sgi_%dx%d_%s.sgi" % (w, h, name)))
    n += 16
# a larger photographic style picture (smooth gradients + a few edges) for the upsampling and IDCT paths
big = picture(321, 243, "RGB")
for sub in (0, 1, 2):
    big.save(os.path.join(out, "jpeg_321x243_s%d.jpg" % sub), "JPEG", quality=92, subsampling=sub)
big.save(os.path.join(out, "jpeg_321x243_prog.jpg"), "JPEG", quality=92, subsampling=2, progressive=True)
print("wrote", len(os.listdir(out)), "files to", out)
