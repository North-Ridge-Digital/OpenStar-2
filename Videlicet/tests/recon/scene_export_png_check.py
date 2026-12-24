"""Independent check of the PNGs written by scene_export_xml: decodes each source Peak_Image with its own PEAK container + tag stream reader (nothing shared with
the C++ code) and compares size and EVERY pixel with the PNG read by Pillow.

usage: python -I scene_export_png_check.py <export root> <pool root (the data folder)> [<fallback pool root> ...]
A PNG's source is <pool>\\IMAGE\\<path under <export root>\\assets\\image>.peak, looked up in the pool first, then in the fallback pools. Read only on the pools.
The stored pixel rows are bottom-up (OpenGL), the PNG is top-down: the check flips rows itself.
"""
import os
import struct
import sys
import zlib

from PIL import Image


def payload(path):
    b = open(path, "rb").read()
    flags = struct.unpack_from("<I", b, 32)[0]
    if ((flags >> 8) & 255) == 0:
        return b[36:]
    out = bytearray()
    pos = 36
    while pos < len(b):
        stored = struct.unpack_from("<I", b, pos)[0]
        mode = struct.unpack_from(">I", b, pos + 4)[0]
        enc = b[pos + 8:pos + 8 + stored]
        out += enc if mode == 0xFFFFFFFF else zlib.decompress(enc)
        pos += 8 + stored
    return bytes(out)


def tag_leaves(data):
    """Yields (group, subtype, raw bytes) for every node of the tag stream: 0xFE xx yy opens (group xx, subtype yy) when xx < 0x80, else closes; 0xFE 0xFE is a data byte 0xFE."""
    stack = []
    i = 0
    n = len(data)
    while i < n:
        c = data[i]
        if c != 0xFE:
            if stack:
                stack[-1][2].append(c)
            i += 1
            continue
        if data[i + 1] == 0xFE:
            if stack:
                stack[-1][2].append(0xFE)
            i += 2
            continue
        hi, lo = data[i + 1], data[i + 2]
        i += 3
        if hi < 0x80:
            stack.append([hi, lo, bytearray()])
        else:
            node = stack.pop()
            yield node[0], node[1], bytes(node[2])


def decode(path):
    w = h = fmt = pix = None
    for g, s, raw in tag_leaves(payload(path)):
        if g != 7:
            continue
        if s == 1 and w is None:
            w, h = struct.unpack_from("<II", raw, 0)
        elif s == 2 and fmt is None:
            fmt = struct.unpack_from("<I", raw, 0)[0]
        elif s == 6 and pix is None:
            pix = raw
    ch = {0x1908: 4, 0x1907: 3, 0x190A: 2, 0x1909: 1, 0x1906: 1}[fmt]
    assert len(pix) == w * h * ch, (len(pix), w, h, ch)
    rgba = bytearray(w * h * 4)
    for y in range(h):
        for x in range(w):
            i = y * w + x
            p = pix[i * ch:(i + 1) * ch]
            if fmt == 0x1908:
                px = p
            elif fmt == 0x1907:
                px = p + b"\xff"
            elif fmt == 0x190A:
                px = bytes([p[0], p[0], p[0], p[1]])
            elif fmt == 0x1909:
                px = bytes([p[0], p[0], p[0], 255])
            else:
                px = bytes([255, 255, 255, p[0]])
            top = h - 1 - y  # stored row 0 is the bottom row
            rgba[(top * w + x) * 4:(top * w + x) * 4 + 4] = px
    return w, h, fmt, bytes(rgba)


root, pools = sys.argv[1], sys.argv[2:]
base = os.path.join(root, "assets", "image")
bad = 0
count = 0
for dp, _, files in os.walk(base):
    for f in files:
        if not f.endswith(".png"):
            continue
        png = os.path.join(dp, f)
        rel = os.path.relpath(png, base)[:-4]
        src = None
        for p in pools:
            c = os.path.join(p, "IMAGE", rel + ".peak")
            if os.path.isfile(c):
                src = c
                break
        if src is None:
            print("NO SOURCE", rel)
            bad += 1
            continue
        w, h, fmt, rgba = decode(src)
        im = Image.open(png)
        ok = im.size == (w, h) and im.mode == "RGBA" and im.tobytes() == rgba
        nz = sum(1 for i in range(3, len(rgba), 4) if rgba[i] != 255)
        print("OK  " if ok else "BAD ", rel, "%dx%d" % (w, h), "format 0x%04x" % fmt, "pixels", w * h, "non-opaque", nz, "source", src)
        count += 1
        bad += 0 if ok else 1
print("checked", count, "bad", bad)
sys.exit(1 if bad else 0)
