#!/usr/bin/env python3
"""Normalize include/*.h against the shared umbrella include/TwcDwarfTypes.h.

Run with: python -I scripts_fix_headers.py   (idempotent)
Part of the F1 fix (docs/BUILD_STATUS.md): the per-CU headers used to carry
divergent anonymous copies of shared DWARF types (and typedefs before their
first use), so they could not be consumed as a set.  This script makes
TwcDwarfTypes.h the single definition site:

  1. anonymous DWARF tags are spelled the tree-canonical way everywhere
     (_anon_<hex> / _twct_<hex> -> _twcanon_<hex>);
  2. every type COPY that TwcDwarfTypes.h already defines (TWCTYPE_/TWCTAG_
     guarded blocks, the unguarded "forward declarations (DWARF type universe)"
     lists, and the TWCG3_SHARED_TYPES blocks) is REMOVED from the per-CU
     header -- the header keeps its comments and prototypes and gains
     #include "TwcDwarfTypes.h";
  3. definitions the umbrella does NOT cover (non-DWARF locals) are kept and
     wrapped in the same TWCTYPE_/TWCTAG_ guards;
  4. the F5 one-liners: TwcGstUtil.h gains <stdio.h>, TwcCirrusMon.h <glib.h>.

Removing the copies (instead of merely guarding them) also removes every
typedef-after-use ordering defect: the umbrella is included before first use,
so each self-typedef now precedes its uses by construction.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
INC = os.path.join(ROOT, "include")
UMBRELLA = os.path.join(INC, "TwcDwarfTypes.h")

ANON_TAG = re.compile(r"\b_anon_([0-9a-f]{2,8})\b")
TWCT_TAG = re.compile(r"\b_twct_([0-9a-f]{2,8})\b")
TYPEDEF = re.compile(r"^typedef\s+.+;\s*(?:/\*.*)?$")
ITEM_START = re.compile(r"^(struct|union|enum)\s+([_A-Za-z][_A-Za-z0-9]*)\s*\{")
TYPEDEF_BODY = re.compile(r"^typedef\s+(?:struct|union|enum)\b.*\{\s*$")
BODY_CLOSE = re.compile(r"^\}\s*([_A-Za-z][_A-Za-z0-9]*)\s*;")
GUARD_START = re.compile(r"^#ifndef\s+(TWCTYPE_([_A-Za-z0-9]+)|TWCTAG_([_A-Za-z0-9]+))_DEFINED\s*$")


def canon(text):
    text = ANON_TAG.sub(lambda m: "_twcanon_" + m.group(1), text)
    text = TWCT_TAG.sub(lambda m: "_twcanon_" + m.group(1), text)
    return text


def umbrella_names():
    tw, tg = set(), set()
    with open(UMBRELLA, encoding="utf-8") as f:
        for line in f:
            m = re.match(r"#ifndef (TWCTYPE_|TWCTAG_)([_A-Za-z0-9]+)_DEFINED", line)
            if m:
                (tw if m.group(1) == "TWCTYPE_" else tg).add(m.group(2))
    return tw, tg


def typedef_name(line):
    m = re.search(r"\(\s*\*\s*([_A-Za-z][_A-Za-z0-9]*)\s*\)", line)
    if m:
        return m.group(1)
    m = re.search(r"\s([_A-Za-z][_A-Za-z0-9]*)\s*;", line)
    return m.group(1) if m else None


def strip_copies(lines, tw, tg, fname, warns):
    """Remove umbrella-covered copies; guard what stays; rename anon tags."""
    out = []
    i = 0
    n = len(lines)
    while i < n:
        raw = lines[i]
        line = canon(raw)

        # -- TWCTYPE_/TWCTAG_ guarded block --
        m = GUARD_START.match(line)
        if m:
            # find matching #endif (guard blocks are flat)
            j = i + 1
            while j < n and not lines[j].startswith("#endif"):
                j += 1
            name = m.group(2) or m.group(3)
            covered = (name in tw) if m.group(2) else (name in tg)
            if covered:
                i = j + 1          # drop the whole block (umbrella owns it)
                continue
            out.extend(canon(l) for l in lines[i:j + 1])
            i = j + 1
            continue

        # -- TWCG3_SHARED_TYPES block (whole-block DWARF copy) --
        if line.startswith("#ifndef TWCG3_SHARED_TYPES"):
            j = i + 1
            while j < n and not lines[j].startswith("#endif"):
                j += 1
            for l in lines[i + 1:j]:
                mm = re.search(r"typedef\s+.*?([_A-Za-z][_A-Za-z0-9]*)\s*;", l)
                nm = typedef_name(l) if l.startswith("typedef") else None
                if nm and nm not in tw and not re.match(r"_twcanon_[0-9a-f]+$", nm):
                    warns.append("%s: TWCG3 copy of '%s' not in TwcDwarfTypes.h" % (fname, nm))
            i = j + 1          # drop: TwcDwarfTypes.h defines TWCG3_SHARED_TYPES
            continue

        # -- bare top-level body --
        m = ITEM_START.match(line)
        if m:
            j = i
            while j < n and not lines[j].startswith("};"):
                j += 1
            tag = m.group(2)
            if tag in tg:
                i = j + 1      # umbrella owns it
                continue
            out.append("#ifndef TWCTAG_%s_DEFINED" % tag)
            out.append("#define TWCTAG_%s_DEFINED" % tag)
            out.extend(canon(l) for l in lines[i:j + 1])
            out.append("#endif /* TWCTAG_%s_DEFINED */" % tag)
            i = j + 1
            continue

        # -- typedef struct X { ... } Name; (multi-line copy) --
        if TYPEDEF_BODY.match(line):
            j = i
            while j < n and not BODY_CLOSE.match(canon(lines[j])):
                j += 1
            mc = BODY_CLOSE.match(canon(lines[j])) if j < n else None
            name = mc.group(1) if mc else None
            if name and name in tw:
                i = j + 1      # umbrella owns it
                continue
            guard = "TWCTYPE_%s_DEFINED" % (name or "anon%d" % i)
            out.append("#ifndef %s" % guard)
            out.append("#define %s" % guard)
            out.extend(canon(l) for l in lines[i:j + 1])
            out.append("#endif /* %s */" % guard)
            i = j + 1
            continue

        # -- typedef line --
        if TYPEDEF.match(line):
            nm = typedef_name(line)
            if nm and nm in tw:
                i += 1         # umbrella owns it (also fixes typedef-after-use)
                continue
            guard = "TWCTYPE_%s_DEFINED" % (nm or "anon%d" % i)
            out.append("#ifndef %s" % guard)
            out.append("#define %s" % guard)
            out.append(line.split("/*")[0].rstrip())
            out.append("#endif /* %s */" % guard)
            i += 1
            continue

        out.append(line)
        i += 1
    return out


def insert_umbrella_include(lines):
    for l in lines:
        if "TwcDwarfTypes.h" in l and l.startswith("#include"):
            return lines
    # place after the leading comment + pragma-once + include cluster
    last_inc = -1
    for i, l in enumerate(lines[:80]):
        if l.startswith("#include"):
            last_inc = i
    pos = last_inc + 1 if last_inc >= 0 else 1
    lines.insert(pos, '#include "TwcDwarfTypes.h"   /* shared DWARF type universe (single definition site) */')
    return lines


def main():
    tw, tg = umbrella_names()
    warns = []
    changed = []
    for fn in sorted(os.listdir(INC)):
        if not fn.endswith(".h") or fn == "TwcDwarfTypes.h":
            continue
        path = os.path.join(INC, fn)
        with open(path, encoding="utf-8") as f:
            text = f.read()
        orig = text
        lines = text.splitlines()
        lines = strip_copies(lines, tw, tg, fn, warns)
        lines = insert_umbrella_include(lines)
        if fn == "TwcGstUtil.h" and not any(l.strip() == "#include <stdio.h>" for l in lines):
            lines.insert(1, "#include <stdio.h>   /* FILE (F5) */")
        if fn == "TwcCirrusMon.h" and not any(l.strip() == "#include <glib.h>" for l in lines):
            lines.insert(1, "#include <glib.h>   /* gboolean etc. (F5) */")
        new = "\n".join(lines) + "\n"
        if new != orig:
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(new)
            changed.append(fn)
    print("rewrote %d headers" % len(changed))
    for w in warns:
        print("WARN:", w)


if __name__ == "__main__":
    main()
