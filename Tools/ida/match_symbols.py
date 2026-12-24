"""Carry function names from a symbolized build to an unsymbolized build of the same program.

usage: python -I match_symbols.py <named.json> <target.json> <out.json>
Both inputs come from ida_symbols.py. A target function receives a name only when its
fingerprint is unique on BOTH sides at that level (no guessing among candidates):
  level 1  mnemonic-sequence hash + constants/strings + call count + block count
  level 2  mnemonic-sequence hash + constants/strings
  level 3  constants/strings + instruction count (+-2%) + call count, when the constant set
           is distinctive (>= 3 items) -- catches functions changed by small edits
Already-matched functions are removed before the next level. Output: list of
{target, name, demangled, source, level}; plus a summary on stdout.
"""
import json, sys
from collections import defaultdict

named = json.load(open(sys.argv[1]))["functions"]
target = json.load(open(sys.argv[2]))["functions"]
out_path = sys.argv[3]


def k1(f): return (f["mnem"], tuple(f["consts"]), f["calls"], f["blocks"])
def k2(f): return (f["mnem"], tuple(f["consts"]))
def k3(f): return (tuple(f["consts"]), f["calls"]) if len(f["consts"]) >= 3 else None


src = [f for f in named if not f["name"].startswith("sub_") and f["ninsn"] >= 4]
tgt = list(target)
used_src, used_tgt, result = set(), set(), []
for level, key in ((1, k1), (2, k2), (3, k3)):
    a, b = defaultdict(list), defaultdict(list)
    for f in src:
        if f["start"] in used_src: continue
        kk = key(f)
        if kk is not None: a[kk].append(f)
    for f in tgt:
        if f["start"] in used_tgt: continue
        kk = key(f)
        if kk is not None: b[kk].append(f)
    n = 0
    for kk, sl in a.items():
        tl = b.get(kk)
        if len(sl) != 1 or not tl or len(tl) != 1: continue
        s, t = sl[0], tl[0]
        if level == 3 and abs(s["ninsn"] - t["ninsn"]) > max(2, 0.02 * s["ninsn"]): continue
        used_src.add(s["start"]); used_tgt.add(t["start"]); n += 1
        result.append({"target": t["start"], "name": s["name"], "demangled": s["demangled"], "source": s["start"], "level": level})
    print(f"level {level}: {n} matched")
json.dump(result, open(out_path, "w"), indent=0)
real = [f for f in tgt if f["ninsn"] >= 4]
print(f"total {len(result)} of {len(real)} target functions (>=4 insns) named; {len(src)} named source functions")
