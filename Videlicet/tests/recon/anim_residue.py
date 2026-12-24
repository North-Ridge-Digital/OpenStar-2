"""Animation part of the corpus builder residue: how many scenes still differ in an animation field, per unit and per field class.

usage: python -I anim_residue.py <corpus.csv> [<corpus.csv> ...]
The CSV is the output of scene_edit_corpus (column `paths`: the normalised field paths that still differ). A path counts as animation when it contains
`animation`, `.keys`, `.director` or `stage.` (stage / director blocks, key lists, channel groups, container director assignments). The classified residue (clock_loop,
plugin file lists) is ignored. "Blocked only by animation" = scenes whose remaining differences are all animation fields.
"""
import csv
import re
import sys
from collections import Counter

ANIM = re.compile(r"animation|\.keys|\.director|stage\.|\.events")
RESIDUE = re.compile(r"clock_loop$|\.resources$|\.resource_count$")


def classify(path):
    p = re.sub(r"\[\*\]", "", path)
    p = p.replace("tree.roots.children+.", "").replace("tree.roots.", "")
    return p


for name in sys.argv[1:]:
    total = 0
    with_anim = 0
    only_anim = 0
    clean = 0
    classes = Counter()
    other = Counter()
    with open(name, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f, delimiter="\t"):
            total += 1
            paths = [p for p in row["paths"].split("|") if p and not RESIDUE.search(p)]
            anim = [p for p in paths if ANIM.search(p)]
            rest = [p for p in paths if not ANIM.search(p)]
            if not paths:
                clean += 1
            if anim:
                with_anim += 1
                if not rest:
                    only_anim += 1
            for p in set(classify(p) for p in anim):
                classes[p] += 1
            for p in set(classify(p) for p in rest):
                other[p] += 1
    print(f"{name}: {total} scenes; no difference outside the classified residue {clean}; animation field still differs {with_anim}; blocked only by animation {only_anim}")
    for k, v in classes.most_common(12):
        print(f"   anim {v:4d}  {k}")
    for k, v in other.most_common(8):
        print(f"   other {v:4d}  {k}")
