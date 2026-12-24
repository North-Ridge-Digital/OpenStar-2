"""Compare two directories of DataPool *.dp type definitions (read-only).

usage: python dp_set_diff.py <unit viz dir> <other dp dir>
"""
import glob
import os
import sys

a, b = sys.argv[1], sys.argv[2]
fa = {os.path.basename(p).lower(): p for p in glob.glob(os.path.join(a, "*.dp"))}
fb = {os.path.basename(p).lower(): p for p in glob.glob(os.path.join(b, "*.dp"))}
print(f"{len(fa)} in unit, {len(fb)} in other")
print("only in unit :", sorted(set(fa) - set(fb)))
print("only in other:", sorted(set(fb) - set(fa)))
same, diff = [], []
for k in sorted(set(fa) & set(fb)):
    (same if open(fa[k], "rb").read() == open(fb[k], "rb").read() else diff).append(k)
print("identical:", len(same))
print("differ   :", diff)
