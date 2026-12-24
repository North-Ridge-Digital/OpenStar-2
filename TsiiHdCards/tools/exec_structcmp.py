#!/usr/bin/env python3
"""Compare struct/union layouts (size and member offsets) of an original executable's DWARF
with the rebuilt executable's DWARF. Stdlib only; reads `<cross>-readelf --debug-dump=info`.

  exec_structcmp.py --has-dwarf ELF          exit 0 if ELF has .debug_info
  exec_structcmp.py ORIG REBUILT [--names-from DIR ...] [--all]
        writes a markdown section on stdout

Only 3D Crew types are compared: names (struct tag, or the typedef of an anonymous aggregate)
starting with TWC/_TWC/DM646, plus every aggregate tag or typedef name declared in the
*.h/*.c files below --names-from (default: src/ppc/apps/davinci of this repo). --all compares
every name present in both. A type the rebuilt binary does not use has no DWARF there and is
listed as "not in rebuilt" (not an error).
"""
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
READELF = next((c for c in ("powerpc-linux-gnu-readelf", "ppc_4xx-readelf", "readelf") if shutil.which(c)), "readelf")

DIE_RE = re.compile(r"^\s*<(\d+)><([0-9a-f]+)>: Abbrev Number: (\d+)(?: \((\w+)\))?")
ATTR_RE = re.compile(r"^\s*<[0-9a-f]+>\s+(DW_AT_\w+)\s*:\s*(.*)$")
NAME_RE = re.compile(r"^(TWC|_TWC|DM646)")


def has_dwarf(path):
    out = subprocess.run([READELF, "-SW", path], capture_output=True, text=True).stdout
    return ".debug_info" in out


def parse(path):
    """-> dict offset -> die; die = {tag, level, attrs, children}"""
    p = subprocess.run([READELF, "--debug-dump=info", "-W", path], capture_output=True, text=True,
                       errors="replace")
    dies = {}
    stack = []
    cur = None
    cu_base = 0
    for line in p.stdout.splitlines():
        if "Compilation Unit @ offset" in line:
            stack = []
            continue
        m = DIE_RE.match(line)
        if m:
            level, off, abbrev, tag = int(m.group(1)), int(m.group(2), 16), int(m.group(3)), m.group(4)
            if abbrev == 0:
                cur = None
                continue
            cur = {"tag": tag, "level": level, "attrs": {}, "children": [], "off": off}
            dies[off] = cur
            del stack[level:]
            if stack and level > 0:
                stack[-1]["children"].append(cur)
            stack.append(cur)
            continue
        m = ATTR_RE.match(line)
        if m and cur is not None:
            v = m.group(2).strip()
            if v.startswith("(") and ") " in v and not v.startswith("(indirect"):
                v = v.split(") ", 1)[1].strip()      # binutils >= 2.35 prints "(form) value"
            cur["attrs"][m.group(1)] = v
    return dies


def aname(die):
    v = die["attrs"].get("DW_AT_name")
    if v is None:
        return None
    if v.startswith("(") and "):" in v:   # (indirect string, offset: 0x..): name
        v = v.rsplit("): ", 1)[1]
    return v.strip()


def ref(die):
    v = die["attrs"].get("DW_AT_type")
    if not v:
        return None
    m = re.search(r"<0x([0-9a-f]+)>", v)
    return int(m.group(1), 16) if m else None


def member_off(die):
    v = die["attrs"].get("DW_AT_data_member_location")
    if v is None:
        return None
    m = re.search(r"DW_OP_plus_uconst: (\d+)", v)
    if m:
        return int(m.group(1))
    try:
        return int(v.split()[0], 0)
    except ValueError:
        return None


def layouts(path):
    dies = parse(path)
    agg = {}            # name -> list of (size, members)

    def lay(d):
        size = d["attrs"].get("DW_AT_byte_size")
        try:
            size = int(size.split()[0], 0) if size else None
        except ValueError:
            size = None
        mem = []
        for c in d["children"]:
            if c["tag"] == "DW_TAG_member":
                off = member_off(c)
                if off is None and d["tag"] == "DW_TAG_union_type":
                    off = 0
                mem.append((aname(c) or "?", off))
        return size, tuple(mem)

    for d in dies.values():
        if d["tag"] in ("DW_TAG_structure_type", "DW_TAG_union_type"):
            if "DW_AT_declaration" in d["attrs"]:
                continue
            n = aname(d)
            if n:
                kind = "struct" if d["tag"] == "DW_TAG_structure_type" else "union"
                agg.setdefault(n, {"kind": kind, "lay": set()})["lay"].add(lay(d))
        elif d["tag"] == "DW_TAG_typedef":
            t = ref(d)
            td = dies.get(t) if t is not None else None
            if td and td["tag"] in ("DW_TAG_structure_type", "DW_TAG_union_type") and not aname(td) \
                    and "DW_AT_declaration" not in td["attrs"]:
                agg.setdefault(aname(d), {"kind": "typedef", "lay": set()})["lay"].add(lay(td))
    return agg


def names_from(dirs):
    names = set()
    rx = re.compile(r"\b(?:struct|union)\s+(\w+)\s*\{|\}\s*(\w+)\s*;")
    for top in dirs:
        for root, _, files in os.walk(top):
            for f in files:
                if f.endswith((".h", ".c")):
                    with open(os.path.join(root, f), encoding="utf-8", errors="replace") as fh:
                        for m in rx.finditer(fh.read()):
                            names.add(m.group(1) or m.group(2))
    return names


def main(argv):
    if argv[:1] == ["--has-dwarf"]:
        return 0 if has_dwarf(argv[1]) else 1
    args = [a for a in argv if not a.startswith("--")]
    dirs = []
    i = 0
    while i < len(argv):
        if argv[i] == "--names-from":
            dirs.append(argv[i + 1])
            i += 1
        i += 1
    orig, rebuilt = args[0], args[1]
    if not dirs:
        dirs = [os.path.join(REPO, "src", "ppc", "apps", "davinci")]
    wanted = names_from(dirs)
    a, b = layouts(orig), layouts(rebuilt)
    rows, ok, notin = [], 0, []
    for n in sorted(a):
        if not ("--all" in argv or NAME_RE.match(n) or n in wanted):
            continue
        la = a[n]["lay"]
        if len(la) > 1:
            rows.append((n, "orig has %d layouts" % len(la), "", "CHECK"))
        if n not in b:
            notin.append(n)
            continue
        lb = b[n]["lay"]
        sa = sorted(la, key=str)[0]
        if sa in lb and len(lb) == 1:
            ok += 1
            continue
        sb = sorted(lb, key=str)[0]
        diff = []
        if sa[0] != sb[0]:
            diff.append("size 0x%x != 0x%x" % (sa[0] or 0, sb[0] or 0))
        ma, mb = dict(sa[1]), dict(sb[1])
        for mname, off in sa[1]:
            if mname not in mb:
                diff.append("%s missing" % mname)
            elif mb[mname] != off:
                diff.append("%s @0x%x != 0x%x" % (mname, off or 0, mb[mname] or 0))
        for mname, _ in sb[1]:
            if mname not in ma:
                diff.append("extra %s" % mname)
        if len(lb) > 1:
            diff.append("rebuilt has %d layouts" % len(lb))
        rows.append((n, "0x%x" % (sa[0] or 0), "; ".join(diff), "DIFF"))
    out = sys.stdout
    out.write("\n#### Struct layouts vs the original's DWARF\n\n")
    out.write("%d types identical (size and every member offset), %d differ, %d not in the rebuilt "
              "DWARF (unused there).\n\n" % (ok, sum(1 for r in rows if r[3] == "DIFF"), len(notin)))
    if rows:
        out.write("| type | orig size | difference | status |\n|---|---|---|---|\n")
        for r in rows:
            out.write("| `%s` | %s | %s | %s |\n" % r)
        out.write("\n")
    if notin:
        out.write("Not in rebuilt: %s\n" % ", ".join("`%s`" % n for n in notin))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
