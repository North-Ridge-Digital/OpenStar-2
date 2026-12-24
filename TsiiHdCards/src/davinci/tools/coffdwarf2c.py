#!/usr/bin/env python3
"""DWARF skeletons of the TWC compile units in a TI C6000 COFF image (DaVinci DSP side).

TI cl6x 6.0.x DWARF 2 differs from GCC's: the linker merges all types into the first CU
(referenced with DW_FORM_ref_addr), decl_file/decl_line are replaced by TI vendor
attributes (0x2003 begin_file, 0x2004 begin_line, 0x2006 end_file, 0x2007 end_line),
locals of optimised code are mostly absent, and vendor tags describe registers (0x4082),
loops (0x4086/0x4087) and call sites (0x4088, DW_AT_name = callee symbol).
pyelftools reports the 0x2000 range under MIPS names; they are mapped back here.

For every TWC compile unit (TWC_CU) writes <out>/<cu>.skel.c: globals and functions in
source-line order with prototype, source line range, .text range, parameters, locals and
callees (from the call-site tags).  <out>/types.h: every named struct/union/enum/typedef
reachable from those functions and globals whose name is not a TI/RTS type.
<out>/functions.json, compile_units.json, symbols.json: machine-readable records.

usage: coffdwarf2c.py <image.x64P> <outdir>
"""
import inspect, io, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools"))
from ticoff import Coff  # noqa: E402
import dwarf2c  # noqa: E402
from dwarf2c import attr, sval, typeof, TypeNamer, render_type_def  # noqa: E402
from elftools.dwarf.dwarfinfo import DWARFInfo, DwarfConfig, DebugSectionDescriptor  # noqa: E402

TWC_CU = re.compile(r"^(TWC|Twc)[A-Za-z0-9_]*\.(c|cpp)$|^stdmain\.c$|^main\.c$")
TI_BEGIN_FILE, TI_BEGIN_LINE = "DW_AT_MIPS_tail_loop_begin", "DW_AT_MIPS_epilog_begin"   # 0x2003, 0x2004
TI_END_LINE, TI_SYMBOL = "DW_AT_MIPS_linkage_name", "DW_AT_MIPS_fde"                      # 0x2007, 0x2001
TAG_CALL = 0x4088
TI_TYPES = re.compile(r"^(X?DAS|XDAS|IVID|IAUD|IALG|IRES|IDMA|IDMA3|IMOD|Int|Uns|Bool|Ptr|LgUns|LgInt|Uint|"
                      r"Char|String|Arg|Fxn|SmInt|SmUns|Float|Double|Void|Bits|EDMA3|DSPLINK|DSP_|MSGQ|POOL|"
                      r"RINGIO|NOTIFY|HAL_|IPS_|SHM|BCACHE|CLK_|HWI_|SWI_|TSK_|SEM_|MEM_|QUE_|LCK_|KNL_|LOG_|"
                      r"STS_|PRD_|SYS_|OBJ_|FXN_|GBL_|ECM_|IDL_|PIP_|ATM_|RTDX|_?_?FILE|fpos_t|size_t|ptrdiff_t|"
                      r"va_list|wchar_t|div_t|ldiv_t|clock_t|time_t|tm|_DEVICE|__tm|hdvicp|HDVICP|HDVCP|CSL_|"
                      r"Uint8|Uint16|Uint32|Int8|Int16|Int32|Int40|Uint40|Int64|Uint64)")


def open_dwarf(path):
    c = Coff(path)

    def sec(n):
        d = c.section_data(n)
        return None if d is None else DebugSectionDescriptor(io.BytesIO(d), n, None, len(d), 0)

    cfg = DwarfConfig(little_endian=True, machine_arch="C6000", default_address_size=4)
    params = [p for p in inspect.signature(DWARFInfo.__init__).parameters if p != "self"]
    kw = {p: None for p in params}
    kw.update(config=cfg, debug_info_sec=sec(".debug_info"), debug_abbrev_sec=sec(".debug_abbrev"),
              debug_line_sec=sec(".debug_line"))
    return c, DWARFInfo(**kw)


def reach_types(die, acc, depth=0):
    """Collect named type DIEs reachable from die's DW_AT_type chain and aggregate members."""
    t = typeof(die)
    while t is not None and depth < 40:
        if t.offset in acc:
            return
        if t.tag in ("DW_TAG_typedef", "DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
            acc[t.offset] = t
            if t.tag in ("DW_TAG_structure_type", "DW_TAG_union_type"):
                for m in t.iter_children():
                    if m.tag == "DW_TAG_member":
                        reach_types(m, acc, depth + 1)
        if t.tag == "DW_TAG_subroutine_type":
            for p in t.iter_children():
                if p.tag == "DW_TAG_formal_parameter":
                    reach_types(p, acc, depth + 1)
        t = typeof(t)
        depth += 1


def main(path, outdir):
    c, dw = open_dwarf(path)
    os.makedirs(outdir, exist_ok=True)
    tn = TypeNamer()
    types, funcs, cus = {}, [], []
    for cu in dw.iter_CUs():
        top = cu.get_top_DIE()
        cuname = sval(attr(top, "DW_AT_name")) or ""
        twc = bool(TWC_CU.match(os.path.basename(cuname)))
        nf = 0
        items = []
        for die in top.iter_children():
            if die.tag == "DW_TAG_subprogram" and "DW_AT_low_pc" in die.attributes:
                nf += 1
            if not twc or die.tag not in ("DW_TAG_subprogram", "DW_TAG_variable"):
                continue
            nm = sval(attr(die, "DW_AT_name")) or "?"
            line = attr(die, TI_BEGIN_LINE, 0) or 0
            reach_types(die, types)
            if die.tag == "DW_TAG_variable":
                st = "" if attr(die, "DW_AT_external") else "static "
                items.append((line, f"/* {cuname}:{line or '?'} */ {st}{tn.name(typeof(die), nm)};"))
                continue
            params, locs, calls = [], [], []
            for ch in die.iter_children():
                if ch.tag == "DW_TAG_formal_parameter":
                    reach_types(ch, types)
                    params.append(tn.name(typeof(ch), sval(attr(ch, "DW_AT_name")) or ""))
                elif ch.tag == "DW_TAG_unspecified_parameters":
                    params.append("...")
                elif ch.tag == "DW_TAG_variable":
                    reach_types(ch, types)
                    locs.append(f"    {tn.name(typeof(ch), sval(attr(ch, 'DW_AT_name')) or '?')};")
                elif ch.tag == TAG_CALL:
                    cn = sval(attr(ch, "DW_AT_name")) or "?"
                    cn = cn[1:] if cn.startswith("_") else cn  # C symbol prefix
                    if cn not in calls and not re.match(r"^B\d+$|^\$C\$", cn):
                        calls.append(cn)
            low, high = attr(die, "DW_AT_low_pc"), attr(die, "DW_AT_high_pc")
            proto = tn.name(typeof(die), f"{nm}({', '.join(params) or 'void'})")
            if not attr(die, "DW_AT_external"):
                proto = "static " + proto
            end = attr(die, TI_END_LINE, 0)
            head = f"/* {cuname}:{line}..{end}"
            if low is not None:
                head += f"  pc {low:#010x}..{high:#010x} ({high - low} bytes)"
            head += " */"
            body = "\n".join(locs)
            if calls:
                body += ("\n" if body else "") + "    /* calls: " + ", ".join(calls) + " */"
            items.append((line, head + "\n" + proto + "\n{\n" + body + "\n}"))
            funcs.append({"name": nm, "cu": cuname, "line": line, "end_line": end, "low_pc": low, "high_pc": high,
                          "external": bool(attr(die, "DW_AT_external")), "prototype": proto, "calls": calls})
        cus.append({"cu": cuname, "functions": nf, "twc": twc})
        if twc and items:
            items.sort(key=lambda x: x[0])
            with open(os.path.join(outdir, os.path.basename(cuname) + ".skel.c"), "w", encoding="utf-8") as o:
                o.write(f"/* DWARF skeleton of {cuname} ({os.path.basename(path)})\n"
                        f" * producer: {sval(attr(top, 'DW_AT_producer'))}\n"
                        " * generated by src/davinci/tools/coffdwarf2c.py: machine output, do not edit */\n"
                        '#include "types.h"\n\n' + "\n".join(t for _, t in items) + "\n")
    seen, out = set(), []
    for off, d in sorted(types.items()):
        n = sval(attr(d, "DW_AT_name"))
        if not n or TI_TYPES.match(n):
            continue
        txt = render_type_def(tn, d)
        if txt and (d.tag, n) not in seen:
            seen.add((d.tag, n))
            out.append(f"/* {d.tag[7:]} @{off:#x} */\n{txt}\n")
    with open(os.path.join(outdir, "types.h"), "w", encoding="utf-8") as o:
        o.write(f"/* Types reachable from the TWC compile units of {os.path.basename(path)} (DWARF, machine output;\n"
                " * definition order is DWARF order, not dependency order) */\n\n" + "\n".join(out))
    syms = [s for s in c.symbols() if s["scn"] > 0 and s["sclass"] in (2, 3)]
    for s in syms:
        s["section"] = c.sections[s["scn"] - 1]["name"]
    with open(os.path.join(outdir, "symbols.json"), "w", encoding="utf-8") as o:
        json.dump(sorted(syms, key=lambda s: s["value"]), o, indent=0)
    with open(os.path.join(outdir, "functions.json"), "w", encoding="utf-8") as o:
        json.dump(sorted(funcs, key=lambda f: f["low_pc"] or 0), o, indent=1)
    with open(os.path.join(outdir, "compile_units.json"), "w", encoding="utf-8") as o:
        json.dump(cus, o, indent=0)
    print(f"{path}: {sum(1 for c_ in cus if c_['twc'])} TWC CUs / {len(cus)}, {len(funcs)} TWC functions, "
          f"{len(out)} types")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
