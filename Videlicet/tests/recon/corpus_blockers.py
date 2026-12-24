"""What blocks the scenes of a corpus builder run (tests/recon/scene_edit_corpus.cpp CSV): the combinations of field classes that still differ.

usage: python -I corpus_blockers.py <corpus.csv>
Classified residue (clock_loop bytes, plugin file lists) is ignored. A scene is "clean" when nothing else differs. The CSV lists at most 60 differing fields per scene,
so a scene with a long list shows only the first classes.
"""
import csv
import re
import sys
from collections import Counter

RES = re.compile(r"clock_loop$|\.resources$|\.resource_count$")


def cat(p):
    if p.startswith("cameras"):
        return "cameras"
    if p.startswith("lights"):
        return "lights"
    if p.startswith("sound"):
        return "sound"
    if p == "camera_aspect":
        return "camera_aspect"
    if p.startswith("targa") or p.startswith("cgp"):
        return "targa/cgp"
    if p.startswith("stage"):
        return "stage"
    if "animation" in p:
        return "tree animation"
    for k in ["shader", "material", "texture", "geometry", "extrusion", "window_mask", "control_channels", "function"]:
        if k in p:
            return "tree " + k
    return "other:" + p[:60]


for name in sys.argv[1:]:
    rows = list(csv.DictReader(open(name, newline="", encoding="utf-8"), delimiter="\t"))
    combos = Counter()
    only_scene_objects = 0
    for r in rows:
        cats = set(cat(p) for p in r["paths"].split("|") if p and not RES.search(p))
        combos[tuple(sorted(cats))] += 1
        if cats and cats <= {"cameras", "lights", "sound", "camera_aspect"}:
            only_scene_objects += 1
    print(f"{name}: {len(rows)} scenes; blocked only by cameras / lights / sound channels / camera_aspect: {only_scene_objects}")
    for k, v in combos.most_common(16):
        print(f"  {v:4d}  {', '.join(k) if k else '(clean)'}")
