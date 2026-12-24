"""Counts the files of directory trees by the IFL magic (ifl_database0) and lists a few examples of each format. The trees are only read.
usage: python -I ifl_magic_scan.py <dir> [<dir> ...]"""
import collections
import os
import sys

MAGIC = [
    ("SGI", lambda b: b[:2] in (b"\x01\xda", b"\xda\x01")),
    ("TIFF", lambda b: b[:4] in (b"II*\x00", b"MM\x00*")),
    ("JFIF", lambda b: b[:2] == b"\xff\xd8"),
    ("GIF", lambda b: b[:6] in (b"GIF87a", b"GIF89a")),
    ("PPM", lambda b: len(b) > 1 and b[0:1] == b"P" and b[1:2] in b"123456"),
    ("PNG", lambda b: b[:8] == b"\x89PNG\r\n\x1a\n"),
    ("XPM", lambda b: b[:9] == b"/* XPM */"),
    ("BMP", lambda b: b[:2] == b"BM"),
]
count = collections.Counter()
examples = collections.defaultdict(list)
for top in sys.argv[1:]:
    for root, _, names in os.walk(top):
        for n in names:
            path = os.path.join(root, n)
            try:
                with open(path, "rb") as f:
                    head = f.read(16)
            except OSError:
                continue
            for name, test in MAGIC:
                if len(head) >= 2 and test(head):
                    # the plain text formats start with letters: require an image extension for them to keep the listing meaningful
                    if name in ("PPM", "BMP") and not n.lower().endswith((".ppm", ".pgm", ".pbm", ".pnm", ".bmp")):
                        continue
                    count[name] += 1
                    if len(examples[name]) < 4:
                        examples[name].append(path)
                    break
for name, c in count.most_common():
    print(name, c)
    for e in examples[name]:
        print("   ", e)
