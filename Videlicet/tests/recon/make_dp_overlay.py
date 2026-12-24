"""Build a DataPool schema directory = a unit's installed *.dp set plus members its saved scenes need.

usage: python make_dp_overlay.py <unit viz dir> <azul-era dp dir> <new output dir> <name.dp> [<name.dp> ...]

For each named type file, members the Azul-era file declares that the unit's file lacks are appended
(with the Azul-era source comment) before the type's closing brace; everything else in the unit's
files is left as installed. Reads both inputs only; writes only into the new output directory.
"""
import glob
import os
import re
import shutil
import sys

unit, era, out = sys.argv[1], sys.argv[2], sys.argv[3]
names = sys.argv[4:]
if os.path.exists(out) and os.listdir(out):
    sys.exit(f"{out} exists and is not empty")
os.makedirs(out, exist_ok=True)
for p in glob.glob(os.path.join(unit, "*.dp")):
    shutil.copyfile(p, os.path.join(out, os.path.basename(p)))

MEMBER = re.compile(r"\s*(\w+)\s+(\w+)\s*;")
for n in names:
    have = {m.group(2) for l in open(os.path.join(unit, n), "rb").read().decode("latin1").splitlines()
            if (m := MEMBER.match(l))}
    lines = [l for l in open(os.path.join(era, n), "rb").read().decode("latin1").splitlines()
             if (m := MEMBER.match(l)) and m.group(2) not in have]
    dst = os.path.join(out, n)
    text = open(dst, "rb").read().decode("latin1")
    close = text.rstrip().rfind("}")
    nl = "\r\n" if "\r\n" in text else "\n"
    text = text[:close] + nl.join(lines) + nl + "\t" + text[close:]
    open(dst, "wb").write(text.encode("latin1"))
    print(n, "added", [MEMBER.match(l).group(2) for l in lines])
