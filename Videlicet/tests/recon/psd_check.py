"""Checks CVPhotoshopFileReader (src/psd_reader.cpp, via the psd_dump tool) against independent decoders.

usage: python psd_check.py <psd_dump.exe> <scratch dir> [magick.exe]

ImageMagick writes Photoshop files (RGB / grayscale / RGBA, raw and PackBits, a layered file with three layers) from PNG sources made by ImageMagick too; the
reader's layers and combined image (rows bottom first, as viz.exe stores them) must equal Pillow's decode of the same file and the PNG sources. A layered file
with ZIP compressed channels (ImageMagick's default for layers) is read as raw bytes by the original (only compression 1 is PackBits, ReadAll 004F1420), so
there only the combined image is compared. Nothing is written outside the scratch directory.
"""
import os
import subprocess
import sys

from PIL import Image


def main():
    dump, scratch = sys.argv[1], sys.argv[2]
    magick = sys.argv[3] if len(sys.argv) > 3 else "magick"
    os.makedirs(scratch, exist_ok=True)
    m = lambda *args: subprocess.run([magick, *args], check=True, cwd=scratch)
    m("-size", "40x30", "gradient:yellow-green", "-depth", "8", "base.png")
    m("-size", "40x30", "xc:none", "-fill", "blue", "-draw", "rectangle 5,5 20,20", "-depth", "8", "l1.png")
    m("-size", "40x30", "xc:none", "-fill", "rgba(0,255,255,0.6)", "-draw", "circle 25,15 25,5", "-depth", "8", "l2.png")
    m("base.png", "l1.png", "l2.png", "-background", "none", "-flatten", "comp.png")
    m("comp.png", "base.png", "l1.png", "-label", "Second", "l2.png", "-depth", "8", "-type", "TrueColorAlpha", "-compress", "RLE", "layered_rle.psd")
    m("comp.png", "base.png", "l1.png", "l2.png", "-depth", "8", "-type", "TrueColorAlpha", "-compress", "None", "layered_raw.psd")
    m("comp.png", "base.png", "l1.png", "l2.png", "-depth", "8", "-type", "TrueColorAlpha", "layered_zip.psd")
    m("-size", "37x23", "gradient:red-blue", "-depth", "8", "-compress", "RLE", "rgb_rle.psd")
    m("-size", "37x23", "gradient:red-blue", "-depth", "8", "-compress", "None", "rgb_raw.psd")
    m("-size", "29x17", "gradient:white-black", "-colorspace", "Gray", "-depth", "8", "gray.psd")
    m("-size", "31x19", "xc:none", "-fill", "rgba(255,0,0,0.5)", "-draw", "circle 15,9 15,2", "-depth", "8", "rgba.psd")
    failures = 0

    def records(name):
        out = os.path.join(scratch, "out_" + name)
        os.makedirs(out, exist_ok=True)
        text = subprocess.run([dump, os.path.join(scratch, name + ".psd"), out], check=True, capture_output=True, text=True).stdout
        recs = []
        for line in text.splitlines():
            n, label, w, h, bpp = line.split("\t")
            raw = open(os.path.join(out, n + ".raw"), "rb").read()
            w, h, bpp = int(w), int(h), int(bpp)
            top_first = b"".join(raw[(h - 1 - y) * w * bpp:(h - y) * w * bpp] for y in range(h))
            recs.append((label, w, h, bpp, top_first))
        return recs

    def check(what, ok):
        nonlocal failures
        print(("ok   " if ok else "FAIL ") + what)
        failures += 0 if ok else 1

    for name, mode in (("rgb_rle", "RGB"), ("rgb_raw", "RGB"), ("gray", "L"), ("rgba", "RGBA")):
        recs = records(name)
        im = Image.open(os.path.join(scratch, name + ".psd"))
        check(name + ": combined image equals Pillow's", recs[-1][4] == im.convert(mode).tobytes())
        im.seek(1)
        check(name + ": layer equals Pillow's", recs[0][4] == im.convert(mode).tobytes())
    for name in ("layered_rle", "layered_raw"):
        recs = records(name)
        check(name + ": 3 layers and the combined image", len(recs) == 4)
        for i, png in enumerate(("base.png", "l1.png", "l2.png")):
            check("%s: layer %d (%s) equals its source" % (name, i, recs[i][0]), recs[i][4] == Image.open(os.path.join(scratch, png)).convert("RGBA").tobytes())
        check(name + ": combined image equals comp.png", recs[3][4] == Image.open(os.path.join(scratch, "comp.png")).convert("RGBA").tobytes())
    recs = records("layered_zip")
    check("layered_zip: combined image equals comp.png (the ZIP layers are read as raw bytes, like the original)", recs[3][4] == Image.open(os.path.join(scratch, "comp.png")).convert("RGBA").tobytes())
    print("failures:", failures)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
