#!/usr/bin/env python3
"""Compare the layout of 3D Crew-declared types, and function prototypes, between two ELF files
with DWARF.

For every named struct/union/enum (and typedef of an anonymous one) whose declaring file is
3D Crew source (not the kernel / libc headers), the original's DWARF gives byte size, member
names, offsets and sizes, enumerator values. The rebuilt object is compiled from the
reconstructed headers with -g; this checks both agree.

usage: dwarfcmp.py <original> <rebuilt> [--md out.md] [--title T] [--twc REGEX]
"""
import argparse
import re
import sys

from elftools.elf.elffile import ELFFile

sys.path.insert(0, __file__.rsplit("/", 1)[0] if "/" in __file__ else ".")
try:
    import dwarf2c  # noqa: F401  (installs the PPC32 relocation fix for pyelftools)
except Exception:
    pass

DEFAULT_TWC = r"(/modules/|twccommon|common/messages|/apps/|/davinci/)"


def attr(die, name, default=None):
    a = die.attributes.get(name)
    return a.value if a is not None else default


def type_size(die):
    seen = 0
    while die is not None and seen < 20:
        seen += 1
        sz = attr(die, "DW_AT_byte_size")
        if sz is not None:
            return sz
        if die.tag == "DW_TAG_array_type":
            el = type_size(die.get_DIE_from_attribute("DW_AT_type"))
            n = 1
            for sub in die.iter_children():
                if sub.tag == "DW_TAG_subrange_type":
                    ub = attr(sub, "DW_AT_upper_bound")
                    cnt = attr(sub, "DW_AT_count")
                    n *= (cnt if cnt is not None else (ub + 1 if ub is not None else 0))
            return (el or 0) * n
        if "DW_AT_type" not in die.attributes:
            return None
        die = die.get_DIE_from_attribute("DW_AT_type")
    return None


def member_offset(m):
    a = m.attributes.get("DW_AT_data_member_location")
    if a is None:
        return 0
    v = a.value
    if isinstance(v, int):
        return v
    # DWARF 2 location expression: DW_OP_plus_uconst <uleb>
    if isinstance(v, list) and v and v[0] == 0x23:
        n, shift = 0, 0
        for b in v[1:]:
            n |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        return n
    return None


def collect(path, twc_re):
    elf = ELFFile(open(path, "rb"))
    dw = elf.get_dwarf_info()
    out = {}
    for cu in dw.iter_CUs():
        lp = dw.line_program_for_CU(cu)
        files = []
        if lp:
            ver = lp.header["version"]
            dirs = [d.decode() if isinstance(d, bytes) else d for d in lp.header["include_directory"]]
            for fe in lp.header["file_entry"]:
                nm = fe.name.decode() if isinstance(fe.name, bytes) else fe.name
                di = fe.dir_index
                if ver >= 5:
                    d = dirs[di] if di < len(dirs) else ""
                else:
                    d = dirs[di - 1] if di > 0 and di - 1 < len(dirs) else ""
                files.append(f"{d}/{nm}")
        top = cu.get_top_DIE()
        comp = attr(top, "DW_AT_name", b"").decode()
        for die in top.iter_children():
            if die.tag not in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type",
                               "DW_TAG_typedef"):
                continue
            if attr(die, "DW_AT_declaration"):
                continue
            fi = attr(die, "DW_AT_decl_file")
            if fi is None:
                continue
            if lp and lp.header["version"] < 5:
                fi -= 1
            f = files[fi] if 0 <= fi < len(files) else comp
            if not re.search(twc_re, f):
                continue
            name = attr(die, "DW_AT_name")
            target = die
            if die.tag == "DW_TAG_typedef":
                if "DW_AT_type" not in die.attributes:
                    continue
                target = die.get_DIE_from_attribute("DW_AT_type")
                if attr(target, "DW_AT_name") is not None or target.tag not in (
                        "DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
                    continue
            if name is None:
                continue
            key = f"{die.tag.split('_')[2].lower()} {name.decode()}"
            if key in out:
                continue
            desc = {"size": attr(target, "DW_AT_byte_size"), "members": [], "file": f.split("/")[-1]}
            for m in target.iter_children():
                if m.tag == "DW_TAG_member":
                    mn = attr(m, "DW_AT_name", b"").decode()
                    t = m.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in m.attributes else None
                    desc["members"].append((mn, member_offset(m), type_size(t) if t is not None else None))
                elif m.tag == "DW_TAG_enumerator":
                    desc["members"].append((attr(m, "DW_AT_name", b"").decode(), attr(m, "DW_AT_const_value"), None))
            out[key] = desc
    return out


def type_name(die, depth=0):
    """Readable C-ish name of a DWARF type (for prototype comparison)."""
    if die is None:
        return "void"
    if depth > 8:
        return "?"
    t = die.tag
    nm = attr(die, "DW_AT_name")
    nm = nm.decode() if isinstance(nm, bytes) else nm
    sub = die.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in die.attributes else None
    if t == "DW_TAG_pointer_type":
        return type_name(sub, depth + 1) + "*"
    if t == "DW_TAG_const_type":
        return "const " + type_name(sub, depth + 1)
    if t == "DW_TAG_volatile_type":
        inner = type_name(sub, depth + 1)
        # gcc 4.2 nests const(volatile(T)), gcc 14 volatile(const(T)): print one spelling
        return "const volatile " + inner[6:] if inner.startswith("const ") else "volatile " + inner
    if t == "DW_TAG_array_type":
        return type_name(sub, depth + 1) + "[]"
    if t == "DW_TAG_subroutine_type":
        return "fn"
    kind = {"DW_TAG_structure_type": "struct ", "DW_TAG_union_type": "union ",
            "DW_TAG_enumeration_type": "enum "}.get(t, "")
    return kind + (nm or "anon")


def collect_functions(path):
    """name -> (return type, [(param name, type)]) for every defined function."""
    elf = ELFFile(open(path, "rb"))
    out = {}
    for cu in elf.get_dwarf_info().iter_CUs():
        for die in cu.get_top_DIE().iter_children():
            if die.tag != "DW_TAG_subprogram" or attr(die, "DW_AT_declaration"):
                continue
            src = die
            if "DW_AT_specification" in die.attributes:
                src = die.get_DIE_from_attribute("DW_AT_specification")
            if "DW_AT_abstract_origin" in die.attributes:
                continue
            nm = attr(src, "DW_AT_name")
            if nm is None:
                continue
            ret = type_name(src.get_DIE_from_attribute("DW_AT_type")) if "DW_AT_type" in src.attributes else "void"
            params = []
            for c in die.iter_children():
                if c.tag == "DW_TAG_formal_parameter":
                    pn = attr(c, "DW_AT_name", b"").decode()
                    pt = type_name(c.get_DIE_from_attribute("DW_AT_type")) if "DW_AT_type" in c.attributes else "?"
                    params.append((pn, pt))
            out[nm.decode()] = (ret, params)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("orig")
    ap.add_argument("new")
    ap.add_argument("--md")
    ap.add_argument("--title", default="types")
    ap.add_argument("--twc", default=DEFAULT_TWC)
    a = ap.parse_args()
    o, n = collect(a.orig, a.twc), collect(a.new, a.twc)
    lines = [f"### {a.title}: 3D Crew type layouts (DWARF)", "",
             "| type | declared in | size orig/rebuilt | result |", "|---|---|---|---|"]
    same = 0
    for k in sorted(o):
        if k not in n:
            lines.append(f"| {k} | {o[k]['file']} | {o[k]['size']}/- | **missing in rebuilt** |")
            continue
        if o[k]["size"] == n[k]["size"] and o[k]["members"] == n[k]["members"]:
            same += 1
            lines.append(f"| {k} | {o[k]['file']} | {o[k]['size']}/{n[k]['size']} | identical ({len(o[k]['members'])} members) |")
        else:
            diffs = [f"{x} vs {y}" for x, y in zip(o[k]["members"], n[k]["members"]) if x != y]
            if len(o[k]["members"]) != len(n[k]["members"]):
                diffs.append(f"{len(o[k]['members'])} vs {len(n[k]['members'])} members")
            lines.append(f"| {k} | {o[k]['file']} | {o[k]['size']}/{n[k]['size']} | **differs**: {'; '.join(diffs)[:300]} |")
    extra = sorted(set(n) - set(o))
    lines += ["", f"{same}/{len(o)} 3D Crew types identical; only in rebuilt: {', '.join(extra) or 'none'}.", ""]
    of, nf = collect_functions(a.orig), collect_functions(a.new)
    fsame, fdiff = 0, []
    for k in sorted(of):
        if k not in nf:
            fdiff.append(f"| {k} | missing in rebuilt DWARF |")
        elif of[k] == nf[k]:
            fsame += 1
        else:
            fdiff.append(f"| {k} | orig `{of[k][0]} ({', '.join(t + ' ' + p for p, t in of[k][1])})` vs rebuilt "
                         f"`{nf[k][0]} ({', '.join(t + ' ' + p for p, t in nf[k][1])})` |")
    lines += [f"### {a.title}: function prototypes (DWARF)", "",
              f"{fsame}/{len(of)} functions have identical return type, parameter names and parameter types.", ""]
    if fdiff:
        lines += ["| function | difference |", "|---|---|"] + fdiff + [""]
    text = "\n".join(lines)
    if a.md:
        open(a.md, "w", encoding="utf-8").write(text)
    print(f"{a.title}: {same}/{len(o)} 3D Crew types identical, {len(extra)} only in rebuilt; "
          f"{fsame}/{len(of)} function prototypes identical")


if __name__ == "__main__":
    main()
