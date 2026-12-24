#!/usr/bin/env python3
"""Turn the DWARF 2 debug info of a TWC card binary into C declarations.

For every compile unit (skipping the modpost *.mod.c), writes:
  <out>/types/<header path>.h  TWC-defined types, grouped by the header that declared them
                               (decl_file), in decl_line order, deduplicated across CUs
  <out>/<cu>.skel.c            the CU's globals and functions in decl_line order: prototype,
                               .text range, parameters, locals (with lexical blocks) and the
                               inline functions expanded into it
  <out>/functions.json         per-function record (name, cu, low/high pc, decl line, ...)

Only types whose declaring file lies outside the kernel include tree are emitted as TWC
types; kernel types are referenced by name. Output is machine-generated evidence: it is
copied into decomp_native/ unedited.

usage: dwarf2c.py <elf> <outdir>
"""
import json
import os
import sys
from collections import defaultdict

from elftools.elf.elffile import ELFFile
import elftools.elf.relocation as _rel

# pyelftools has no 32-bit PowerPC recipes; R_PPC_ADDR32 (1) has the same number and
# meaning (S + A, 4 bytes) as R_PPC64_ADDR32, the only type the .debug_* RELA sections use.
_orig_apply = _rel.RelocationHandler._do_apply_relocation


def _apply_ppc32(self, stream, reloc, symtab):
    if self.elffile["e_machine"] == "EM_PPC":
        self.elffile.get_machine_arch = lambda: "64-bit PowerPC"
        try:
            return _orig_apply(self, stream, reloc, symtab)
        finally:
            del self.elffile.get_machine_arch
    return _orig_apply(self, stream, reloc, symtab)


_rel.RelocationHandler._do_apply_relocation = _apply_ppc32

KERNEL_MARKERS = ("/include/", "include/linux", "include/asm", "/linux-2.6.23", "gcc/", "/usr/")


def attr(die, name, default=None):
    a = die.attributes.get(name)
    return a.value if a is not None else default


def sval(v):
    return v.decode("latin1") if isinstance(v, bytes) else v


class Ctx:
    def __init__(self, cu, lineprog, comp_dir=""):
        self.cu = cu
        self.files = {}
        if lineprog:
            hdr = lineprog.header
            dirs = [sval(d) for d in hdr["include_directory"]]
            for i, fe in enumerate(hdr["file_entry"], start=1):
                d = dirs[fe.dir_index - 1] if fe.dir_index > 0 else ""
                n = sval(fe.name)
                p = (d + "/" + n) if d else n
                if not p.startswith("/") and not p.startswith("include/") and comp_dir:
                    p = "/" + norm(comp_dir + "/" + p)  # -I paths are relative to the kbuild dir
                self.files[i] = p

    def file_of(self, die):
        f = attr(die, "DW_AT_decl_file")
        return self.files.get(f, "?") if f else "?"


def is_twc_file(path):
    if path in ("?", None):
        return False
    # user-space executables: compiler pseudo-files (<built-in>) and the ELDK libc/gcc headers
    if "<" in path or "/usr/include/" in path or "/lib/gcc/" in path:
        return False
    if path.startswith("include/") or "/include/linux" in path or "/include/asm" in path:
        return False
    if path.startswith("/home/") and "/linux-2.6.23/" in path:
        return False
    if path.startswith(("arch/", "kernel/", "include")):
        return False
    return True


def short_path(path):
    # strip the build-tree prefix; keep the relative layout below .../I2HD/ppc/
    for mark in ("/I2HD/",):
        if mark in path:
            return path.split(mark, 1)[1]
    return path.lstrip("./")


def norm(p):
    parts = []
    for seg in p.replace("\\", "/").split("/"):
        if seg == "..":
            if parts and parts[-1] != "..":
                parts.pop()
            else:
                parts.append(seg)
        elif seg and seg != ".":
            parts.append(seg)
    return "/".join(parts)


class TypeNamer:
    def __init__(self):
        self.cache = {}

    def name(self, die, inner=""):
        """C declarator for die with 'inner' as the declared identifier/declarator."""
        if die is None:
            return ("void " + inner).strip()
        tag = die.tag
        if tag == "DW_TAG_base_type" or tag == "DW_TAG_typedef":
            return (sval(attr(die, "DW_AT_name")) + " " + inner).strip()
        if tag in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
            kw = {"DW_TAG_structure_type": "struct", "DW_TAG_union_type": "union",
                  "DW_TAG_enumeration_type": "enum"}[tag]
            n = attr(die, "DW_AT_name")
            n = sval(n) if n else f"<anon@{die.offset:#x}>"
            return f"{kw} {n} {inner}".strip()
        if tag == "DW_TAG_pointer_type":
            t = die.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in die.attributes else None
            if t is not None and t.tag in ("DW_TAG_subroutine_type", "DW_TAG_array_type"):
                return self.name(t, "(*" + inner + ")")
            return self.name(t, "*" + inner)
        if tag == "DW_TAG_const_type" or tag == "DW_TAG_volatile_type":
            q = "const" if tag == "DW_TAG_const_type" else "volatile"
            t = die.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in die.attributes else None
            if t is not None and t.tag == "DW_TAG_pointer_type":
                return self.name(t, q + " " + inner)
            return q + " " + self.name(t, inner)
        if tag == "DW_TAG_array_type":
            t = die.get_DIE_from_attribute("DW_AT_type")
            dims = ""
            for c in die.iter_children():
                if c.tag == "DW_TAG_subrange_type":
                    ub = attr(c, "DW_AT_upper_bound")
                    dims += f"[{ub + 1}]" if isinstance(ub, int) else "[]"
            return self.name(t, inner + dims)
        if tag == "DW_TAG_subroutine_type":
            t = die.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in die.attributes else None
            ps = [self.name(c.get_DIE_from_attribute("DW_AT_type")) for c in die.iter_children()
                  if c.tag == "DW_TAG_formal_parameter"]
            if any(c.tag == "DW_TAG_unspecified_parameters" for c in die.iter_children()):
                ps.append("...")
            if not ps and attr(die, "DW_AT_prototyped"):
                ps = ["void"]
            return self.name(t, inner + "(" + ", ".join(ps) + ")")
        return f"/*{tag}*/ {inner}"


def typeof(die):
    return die.get_DIE_from_attribute("DW_AT_type") if "DW_AT_type" in die.attributes else None


def member_offset(m):
    loc = attr(m, "DW_AT_data_member_location")
    if isinstance(loc, int):
        return loc
    if isinstance(loc, list) and loc and loc[0] == 0x23:  # DW_OP_plus_uconst ULEB
        v, shift = 0, 0
        for b in loc[1:]:
            v |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                break
        return v
    return None


def render_type_def(tn, die, force=False):
    tag = die.tag
    n = attr(die, "DW_AT_name")
    n = sval(n) if n else None
    if tag == "DW_TAG_typedef":
        t = typeof(die)
        if t is not None and not attr(t, "DW_AT_name") and t.tag in (
                "DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
            return "typedef " + render_type_def(tn, t, True)[:-1] + " " + n + ";"
        return "typedef " + tn.name(t, n) + ";"
    if not n and not force and tag in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
        return None  # anonymous: emitted with the typedef that names it
    if tag == "DW_TAG_enumeration_type":
        lines = [f"enum {n or ''} {{".replace("  ", " ")]
        for c in die.iter_children():
            if c.tag == "DW_TAG_enumerator":
                lines.append(f"    {sval(attr(c, 'DW_AT_name'))} = {attr(c, 'DW_AT_const_value')},")
        lines.append("};")
        return "\n".join(lines)
    if tag in ("DW_TAG_structure_type", "DW_TAG_union_type"):
        kw = "struct" if tag == "DW_TAG_structure_type" else "union"
        if attr(die, "DW_AT_declaration"):
            return f"{kw} {n};"
        size = attr(die, "DW_AT_byte_size")
        lines = [f"{kw} {n or ''} {{  /* size {size:#x} */".replace("  {", " {")]
        for m in die.iter_children():
            if m.tag != "DW_TAG_member":
                continue
            mn = sval(attr(m, "DW_AT_name")) if attr(m, "DW_AT_name") else ""
            off = member_offset(m)
            bits = ""
            if attr(m, "DW_AT_bit_size") is not None:
                bits = f" : {attr(m, 'DW_AT_bit_size')}"
            t = typeof(m)
            decl = render_inline_aggregate(tn, t, mn) if t is not None and not attr(t, "DW_AT_name") and \
                t.tag in ("DW_TAG_structure_type", "DW_TAG_union_type") else tn.name(t, mn)
            o = f"/* {off:#06x} */ " if off is not None else ""
            lines.append(f"    {o}{decl}{bits};")
        lines.append("};")
        return "\n".join(lines)
    return None


def render_inline_aggregate(tn, die, mn):
    body = render_type_def(tn, die, True)
    body = body[:-1]  # drop ';'
    body = body.replace("\n", "\n    ")
    return body + " " + mn


def collect(path, outdir):
    with open(path, "rb") as fh:
        elf = ELFFile(fh)
        collect_dwarf(elf.get_dwarf_info(), path, outdir)


def collect_dwarf(dw, path, outdir, is_twc=None, cu_filter=None):
    """Body of collect() for an already opened DWARFInfo (also used for TI COFF DSP images).
    is_twc(path) overrides is_twc_file; cu_filter(cuname) -> False skips a compile unit."""
    is_twc_file_ = is_twc or is_twc_file
    if True:
        tn = TypeNamer()
        headers = defaultdict(dict)  # header -> {(kind,name): (line, text)}
        funcs = []
        os.makedirs(outdir, exist_ok=True)
        for cu in dw.iter_CUs():
            top = cu.get_top_DIE()
            cuname = sval(attr(top, "DW_AT_name")) or ""
            if cuname.endswith(".mod.c") or (cu_filter and not cu_filter(cuname)):
                continue
            ctx = Ctx(cu, dw.line_program_for_CU(cu), sval(attr(top, "DW_AT_comp_dir", b"")))
            cushort = short_path(cuname)
            skel = [f"/* DWARF skeleton of {cushort} ({os.path.basename(path)})",
                    f" * producer: {sval(attr(top, 'DW_AT_producer'))}",
                    " * generated by tools/dwarf2c.py: machine output, do not edit */", ""]
            items = []
            for die in top.iter_children():
                f = ctx.file_of(die)
                line = attr(die, "DW_AT_decl_line", 0)
                if die.tag in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type",
                               "DW_TAG_typedef"):
                    if is_twc_file_(f):
                        txt = render_type_def(tn, die)
                        nm = sval(attr(die, "DW_AT_name")) if attr(die, "DW_AT_name") else f"@{line}"
                        key = (die.tag, nm)
                        hdr = norm(short_path(f))
                        if txt and (key not in headers[hdr] or "size" in txt and "size" not in headers[hdr][key][1]):
                            headers[hdr][key] = (line, txt)
                elif not is_twc_file_(f):
                    continue  # kernel/compiler declarations: referenced by name only
                elif die.tag == "DW_TAG_variable":
                    nm = sval(attr(die, "DW_AT_name"))
                    ext = attr(die, "DW_AT_external")
                    decl = attr(die, "DW_AT_declaration")
                    st = "" if ext else "static "
                    if decl:
                        st = "extern "
                    loc = ""
                    if "DW_AT_location" in die.attributes:
                        loc = " /* has storage */"
                    items.append((line, f"/* {short_path(f)}:{line} */ {st}{tn.name(typeof(die), nm)};{loc}"))
                elif die.tag == "DW_TAG_subprogram":
                    nm = sval(attr(die, "DW_AT_name"))
                    rec = sub_record(tn, ctx, die, cushort)
                    if rec["low_pc"] is not None:
                        funcs.append(rec)
                    items.append((line, rec["text"]))
            items.sort(key=lambda x: x[0])
            skel += [t for _, t in items]
            base = os.path.basename(cushort)
            with open(os.path.join(outdir, base + ".skel.c"), "w", encoding="utf-8") as o:
                o.write("\n".join(skel) + "\n")
        for hdr, ents in headers.items():
            p = os.path.join(outdir, "types", hdr.lstrip("/"))
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, "w", encoding="utf-8") as o:
                o.write(f"/* 3D Crew types declared in {hdr} (from DWARF of {os.path.basename(path)};"
                        " machine output) */\n\n")
                for (k, nm), (line, txt) in sorted(ents.items(), key=lambda kv: kv[1][0]):
                    o.write(f"/* line {line} */\n{txt}\n\n")
        funcs.sort(key=lambda r: (r["section"], r["low_pc"]))
        with open(os.path.join(outdir, "functions.json"), "w", encoding="utf-8") as o:
            json.dump([{k: v for k, v in r.items() if k != "text"} for r in funcs], o, indent=1)
        print(f"{path}: {len(funcs)} functions, {len(headers)} TWC headers")


SECTION_BY_PC = {}


def sub_record(tn, ctx, die, cushort):
    nm = sval(attr(die, "DW_AT_name"))
    ext = attr(die, "DW_AT_external")
    inline = attr(die, "DW_AT_inline")
    low = attr(die, "DW_AT_low_pc")
    high = attr(die, "DW_AT_high_pc")
    params = []
    for c in die.iter_children():
        if c.tag == "DW_TAG_formal_parameter":
            params.append(tn.name(typeof(c), sval(attr(c, "DW_AT_name")) or ""))
        elif c.tag == "DW_TAG_unspecified_parameters":
            params.append("...")
    if not params and attr(die, "DW_AT_prototyped"):
        params = ["void"]
    proto = tn.name(typeof(die), f"{nm}({', '.join(params)})")
    if not ext:
        proto = "static " + proto
    if inline:
        proto = "inline " + proto
    head = f"/* {short_path(ctx.file_of(die))}:{attr(die, 'DW_AT_decl_line', 0)}"
    if low is not None:
        head += f"  pc {low:#06x}..{high:#06x}"
    head += " */"
    body = []
    walk_locals(tn, ctx, die, body, 1)
    text = head + "\n" + proto + ("\n{\n" + "\n".join(body) + "\n}" if low is not None or body else ";")
    return {"name": nm, "cu": cushort, "section": "?", "low_pc": low, "high_pc": high,
            "decl_line": attr(die, "DW_AT_decl_line", 0), "external": bool(ext),
            "prototype": proto, "text": text,
            "inlined": sorted({sval(attr(c.get_DIE_from_attribute("DW_AT_abstract_origin"), "DW_AT_name"))
                               for c in die.iter_children() if c.tag == "DW_TAG_inlined_subroutine"})}


def walk_locals(tn, ctx, die, out, depth):
    ind = "    " * depth
    for c in die.iter_children():
        if c.tag == "DW_TAG_variable":
            nm = attr(c, "DW_AT_name")
            if nm is None and "DW_AT_abstract_origin" in c.attributes:
                o = c.get_DIE_from_attribute("DW_AT_abstract_origin")
                nm, t = attr(o, "DW_AT_name"), typeof(o)
            else:
                t = typeof(c)
            st = "static " if "DW_AT_location" in c.attributes and isinstance(attr(c, "DW_AT_location"), list) \
                and attr(c, "DW_AT_location")[:1] == [3] else ""
            out.append(f"{ind}{st}{tn.name(t, sval(nm) or '?')};  /* line {attr(c, 'DW_AT_decl_line', '?')} */")
        elif c.tag == "DW_TAG_lexical_block":
            out.append(f"{ind}{{")
            walk_locals(tn, ctx, c, out, depth + 1)
            out.append(f"{ind}}}")
        elif c.tag == "DW_TAG_inlined_subroutine":
            o = c.get_DIE_from_attribute("DW_AT_abstract_origin")
            out.append(f"{ind}/* inlined: {sval(attr(o, 'DW_AT_name'))}() call line "
                       f"{attr(c, 'DW_AT_call_line', '?')} */")


if __name__ == "__main__":
    collect(sys.argv[1], sys.argv[2])
