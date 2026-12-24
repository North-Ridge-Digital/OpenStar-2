#!/usr/bin/env python3
# Refine-group-1 helper: extract DWARF-reconstructed declarations from
# include_raw/types_twc.h, types_enums.h and types_prototypes.h by provenance.
# Usage:
#   python -I g1_types.py --stem TwcPcr            # decls owned by TwcPcr.h/.c
#   python -I g1_types.py --stem TwcPcr --refs     # + list referenced type names
#   python -I g1_types.py --type TwcA52b_bsi_t     # emit decl(s) of one type (for stubs)
#   python -I g1_types.py --proto-stem TwcPcr      # prototypes only
import argparse, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402
from collections import OrderedDict

ROOT = i2jpaths.repo("include_raw", i2jpaths.DEFAULT_BUILD)  # I2J_BUILD=hd|jr

def read(name):
    with open(os.path.join(ROOT, name), encoding="utf-8", errors="replace") as f:
        return f.read().splitlines()

PROV = re.compile(r"/\*\s*([^*]+?):(\d+)\s*\*/")
TYPEDEF = re.compile(r"^typedef\s+(.+?);\s*(?:/\*.*)?$")
TAGOPEN = re.compile(r"^(struct|union|enum)\s+([A-Za-z_][A-Za-z0-9_]*)\s*\{\s*(?:/\*.*)?$")

def parse(lines, want_bodies=("struct", "union", "enum")):
    """Return (typedefs, bodies, plain_typedefs).
    typedefs: list of (text_wo_comment, name, prov) for 'typedef <tag-ref> Name;'
    bodies:  list of (kind, tag, prov, size, [member lines raw])
    """
    typedefs, bodies = [], []
    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        m = TAGOPEN.match(line)
        if m and m.group(1) in want_bodies:
            kind, tag = m.group(1), m.group(2)
            pm = PROV.search(line)
            prov = (pm.group(1), int(pm.group(2))) if pm else ("?", 0)
            sm = re.search(r"/\*\s*size\s+(\d+)\s*\*/", line)
            size = int(sm.group(1)) if sm else 0
            members = []
            i += 1
            while i < n and lines[i].strip() != "};":
                members.append(lines[i])
                i += 1
            bodies.append((kind, tag, prov, size, members))
            i += 1
            continue
        tm = TYPEDEF.match(line.strip())
        if tm and ("struct " in line or "enum " in line or "( *" in line or "(*" in line):
            pm = PROV.search(line)
            prov = (pm.group(1), int(pm.group(2))) if pm else ("?", 0)
            rhs = tm.group(1)
            # name is the last identifier (handle '(*Name)(args)')
            fm = re.search(r"\(\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)", rhs)
            if fm:
                name = fm.group(1)
            else:
                ids = re.findall(r"[A-Za-z_][A-Za-z0-9_]*", rhs)
                name = ids[-1] if ids else "?"
            typedefs.append((rhs, name, prov))
        i += 1
    return typedefs, bodies

def tag_of(rhs):
    m = re.match(r"^(?:const\s+)?(struct|union|enum)\s+([A-Za-z_][A-Za-z0-9_]*)", rhs.strip())
    return (m.group(1), m.group(2)) if m else None

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stem")
    ap.add_argument("--type", action="append", default=[])
    ap.add_argument("--refs", action="store_true")
    ap.add_argument("--proto-stem")
    args = ap.parse_args()

    twc_t, twc_b = parse(read("types_twc.h"))
    en_t, en_b = parse(read("types_enums.h"))
    all_t = twc_t + en_t
    all_b = twc_b + en_b

    # map tag -> typedef names
    tag2names = {}
    for rhs, name, prov in all_t:
        tg = tag_of(rhs)
        if tg:
            tag2names.setdefault((tg[0], tg[1]), []).append((name, prov))
    # map name -> bodies (dedupe identical per-CU copies)
    name2body = {}
    for kind, tag, prov, size, members in all_b:
        names = tag2names.get((kind, tag))
        if not names:
            continue
        for name, tprov in names:
            raw = (kind, tag, prov, size, members, tprov)
            if name in name2body:
                continue  # per-CU duplicate DIE; keep first
            name2body[name] = raw

    def owns(prov):
        if not args.stem:
            return True
        p = prov[0].replace("\\", "/")
        base = p.rsplit("/", 1)[-1]
        return base in (args.stem + ".h", args.stem + ".c")

    want = OrderedDict()
    if args.stem:
        for name, raw in name2body.items():
            kind, tag, prov, size, members, tprov = raw
            if owns(prov) or owns(tprov):
                want[name] = raw
        for rhs, name, prov in all_t:
            if owns(prov) and name not in want:
                # typedef-only (function ptr or alias)
                want[name] = ("td", "", prov, 0, [rhs], prov)
    for t in args.type:
        if t in name2body and t not in want:
            want[t] = name2body[t]
        for rhs, name, prov in all_t:
            if name == t and name not in want:
                want[name] = ("td", "", prov, 0, [rhs], prov)

    refs = set()
    for name, raw in want.items():
        kind, tag, prov, size, members, tprov = raw
        for ln in members:
            if kind == "td":
                continue
            ids = re.findall(r"[A-Za-z_][A-Za-z0-9_]*", re.sub(r"/\*.*?\*/", "", ln))
            for idn in ids:
                refs.add(idn)

    print("/* extracted by g1_types.py */")
    for name, raw in want.items():
        kind, tag, prov, size, members, tprov = raw
        if kind == "td":
            print(f"\n/* typedef {name}  ({prov[0]}:{prov[1]}) */")
            print(f"typedef {members[0]};")
            continue
        print(f"\n/* {name}  (typedef {tprov[0]}:{tprov[1]}; {kind} body {prov[0]}:{prov[1]}; size {size}) */")
        if tag.startswith("_anon"):
            print("typedef %s {" % kind)
            for m in members:
                print(m)
            print("} %s;" % name)
        else:
            print("typedef %s %s %s;" % (kind, tag, name))
            print("%s %s {" % (kind, tag))
            for m in members:
                print(m)
            print("};")

    # prototypes
    pro = read("types_prototypes.h")
    for ln in pro:
        pm = PROV.search(ln)
        if not pm:
            continue
        p = pm.group(1).replace("\\", "/")
        base = p.rsplit("/", 1)[-1]
        if args.proto_stem and base == args.proto_stem + ".h":
            print("PROTO-HEADER : " + ln)
        elif args.proto_stem and base == args.proto_stem + ".c":
            print("PROTO-DEF    : " + ln)
        elif args.stem and base in (args.stem + ".h", args.stem + ".c"):
            print("PROTO        : " + ln)

    if args.refs:
        known = set(name2body.keys())
        ext = sorted(r for r in refs if r in known and r not in want)
        print("\n/* referenced known type names not emitted here (deps): */")
        for r in ext:
            prov = name2body[r][2]
            tprov = name2body[r][5]
            print(f"DEP {r}  ({prov[0]}:{prov[1]} / typedef {tprov[0]}:{tprov[1]})")

if __name__ == "__main__":
    main()
