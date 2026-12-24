"""Pixel histogram of two P6 icons: python icon_diff.py native.icon ours.icon [rows]"""
import sys
from collections import Counter


def load(path):
    data = open(path, "rb").read()
    parts = data.split(b" ", 4)
    assert parts[0] == b"P6"
    w, h = int(parts[1]), int(parts[2])
    pixels = parts[4][-w * h * 3:]
    return w, h, pixels


w, h, a = load(sys.argv[1])
_, _, b = load(sys.argv[2])
ca = Counter(a[i:i + 3] for i in range(0, len(a), 3))
cb = Counter(b[i:i + 3] for i in range(0, len(b), 3))
print("native top colours", [(tuple(k), v) for k, v in ca.most_common(6)])
print("ours   top colours", [(tuple(k), v) for k, v in cb.most_common(6)])
diffs = Counter()
for i in range(0, len(a), 3):
    d = tuple(int(b[i + c]) - int(a[i + c]) for c in range(3))
    if d != (0, 0, 0):
        diffs[d] += 1
print("difference (ours - native) most common", diffs.most_common(8))
rows = int(sys.argv[3]) if len(sys.argv) > 3 else 0
for y in range(rows):
    print("".join("%3d" % a[(y * w + x) * 3] for x in range(min(w, 40))))
    print("".join("%3d" % b[(y * w + x) * 3] for x in range(min(w, 40))))
    print()
