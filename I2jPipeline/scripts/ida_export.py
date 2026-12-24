# IDA Hex-Rays export pass for I2JPipeline.exe.
# Opens the pre-built database (i2jpipeline.i64), decompiles EVERY function and
# writes one decomp_raw/<cu>.c per original source file (DWARF CU names preserved).
# Each function carries a traceability header (original name, address, DWARF source
# file:line). Falls back to per-function disassembly text if Hex-Rays is unavailable.
#
# Run (database outside the repo; see scripts/i2jpaths.py):
#   idat -A -S"<repo>\scripts\ida_export.py --build hd|jr" <stage>\i2jpipeline-<build>.i64
# Writes decomp_raw/<build>/*.c + _export_manifest.json and
# include_raw/<build>/types_ida_til_raw.txt; reads .ida/<build>/cu_manifest.json.
import json
import os
import sys
import time
import traceback

import ida_auto
import ida_funcs
import ida_hexrays
import ida_idaapi
import ida_lines
import ida_name
import ida_nalt
import ida_typeinf
import idautils
import idc

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

_NS, _ = i2jpaths.common_args(i2jpaths.ida_argv())
BUILD = _NS.build
DECOMP_DIR = i2jpaths.raw_dir(BUILD)
INC_DIR = i2jpaths.repo("include_raw", BUILD)
MANIFEST = os.path.join(i2jpaths.meta_dir(BUILD), "cu_manifest.json")

FUNC_BANNER = (
    "/* ===========================================================================\n"
    " * FUNCTION : {name}\n"
    " * ADDRESS  : {start:#010x} .. {end:#010x}   (IDA ea {ea:#x})\n"
    " * SOURCE   : {src}\n"
    " * DWARF    : DW_TAG_subprogram DIE @ .debug_info+{die:#x}\n"
    " * STATUS   : {status}\n"
    " * ========================================================================= */\n")

FILE_BANNER = (
    "/* {outname} -- raw Hex-Rays decompilation of one DWARF compilation unit.\n"
    " * Binary : I2JPipeline.exe build '{build}' (PE32 i386 MinGW/GCC 4.7.0, DWARF v2, base 0x400000)\n"
    " * CU     : {cuname}\n"
    " * GENERATED from decomp_raw export pass; every function keeps its traceability\n"
    " * header (original name, address, original source file:line). Refine into src/.\n"
    " * INFERRED code is marked at the point of inference; nothing beyond DWARF/asm\n"
    " * is intended. */\n\n")


def log(msg):
    print("[ida_export] %s" % msg)


def main():
    t0 = time.time()
    ida_auto.auto_wait()
    manifest = json.load(open(MANIFEST, encoding="utf-8"))
    hexray_ok = bool(ida_hexrays.init_hexrays_plugin())
    log("hexrays=%s (%s)" % (hexray_ok,
                             ida_hexrays.get_hexrays_version() if hexray_ok else "n/a"))

    base = ida_nalt.get_imagebase()
    mib = manifest["imagebase"]

    # ---- index DWARF functions by rva ----
    va_index = {}
    for cu in manifest["cus"]:
        for fn in cu["functions"]:
            if fn.get("low_pc"):
                va_index[fn["low_pc"] - mib] = (cu, fn)
    log("DWARF function bodies indexed: %d" % len(va_index))

    # ---- group IDA functions per original source file ----
    groups = {}          # out_basename -> {"cu": cu|None, "funcs": [(ea, name, cu, fn)]}
    seen_ea = set()
    for ea in idautils.Functions():
        rva = ea - base
        hit = va_index.get(rva)
        cu, fn = hit if hit else (None, None)
        if cu is not None:
            outname = cu["cu_name"].replace("\\", "/").split("/")[-1]
        else:
            outname = "_no_dwarf.c"
        g = groups.setdefault(outname, {"cu": cu, "funcs": []})
        nm = fn["name"] if fn else (ida_name.get_name(ea) or "sub_%x" % ea)
        if nm == "<anon>":
            nm = ida_name.get_name(ea) or nm
        g["funcs"].append((ea, nm, cu, fn))
        seen_ea.add(rva)

    # DWARF bodies IDA did not make functions for: create on the fly (DB changes
    # are not saved; this only enables decompilation).
    for rva, (cu, fn) in sorted(va_index.items()):
        if rva in seen_ea:
            continue
        ea = base + rva
        if ida_funcs.get_func(ea) is None:
            ida_funcs.add_func(ea, ida_idaapi.BADADDR)
        outname = cu["cu_name"].replace("\\", "/").split("/")[-1]
        g = groups.setdefault(outname, {"cu": cu, "funcs": []})
        g["funcs"].append((ea, fn["name"], cu, fn))
        log("created missing function %s @ %x" % (fn["name"], ea))

    os.makedirs(DECOMP_DIR, exist_ok=True)
    os.makedirs(INC_DIR, exist_ok=True)

    # ---- decompile ----
    index = {}
    n_ok = n_fail = 0
    for outname in sorted(groups):
        g = groups[outname]
        cu = g["cu"]
        cuname = cu["cu_name"] if cu else "<no DWARF CU: CRT thunks, libgcc helpers, imports>"
        path = os.path.join(DECOMP_DIR, outname)
        with open(path, "w", encoding="utf-8") as f:
            f.write(FILE_BANNER.format(outname=outname, cuname=cuname, build=BUILD))
            f.write("/* functions in this file: %d  (Hex-Rays: %s) */\n\n" % (
                len(g["funcs"]), "yes" if hexray_ok else "NO - asm fallback"))
            entries = []
            for (ea, nm, fcu, fn) in sorted(g["funcs"], key=lambda x: x[0]):
                fdata = ida_funcs.get_func(ea)
                start = fdata.start_ea if fdata else ea
                end = fdata.end_ea if fdata else ea
                if fn and fn.get("decl_file"):
                    src = "%s:%s   (CU %s)" % (fn["decl_file"],
                                               fn.get("decl_line"), fcu["cu_name"])
                elif fn:
                    src = "declared in CU %s (no decl_file in DWARF)" % fcu["cu_name"]
                else:
                    src = "NOT IN DWARF (infer: CRT/libgcc/import thunk)"
                text, status = decompile_one(ea, hexray_ok)
                if status.startswith("ok"):
                    n_ok += 1
                else:
                    n_fail += 1
                f.write(FUNC_BANNER.format(
                    name=nm, start=start, end=end, ea=ea, src=src,
                    die=(fn or {}).get("die_off", 0), status=status))
                f.write(text)
                if not text.endswith("\n"):
                    f.write("\n")
                f.write("\n")
                entries.append({"name": nm, "ea": ea, "start": start, "end": end,
                                "size": end - start, "status": status,
                                "decl_file": (fn or {}).get("decl_file"),
                                "decl_line": (fn or {}).get("decl_line"),
                                "cu": fcu["cu_name"] if fcu else None})
        index[outname] = {"cu": cuname, "functions": entries}
        log("wrote %s (%d functions)" % (path, len(g["funcs"])))

    # ---- bonus: IDA TIL type dump (best effort) ----
    try:
        dump_til()
    except Exception as e:
        log("TIL dump failed: %r" % e)

    summary = {
        "build": BUILD,
        "hexrays": hexray_ok,
        "hexrays_version": ida_hexrays.get_hexrays_version() if hexray_ok else None,
        "ida_functions_total": sum(len(g["funcs"]) for g in groups.values()),
        "decompiled_ok": n_ok,
        "decompile_failures": n_fail,
        "cu_files": {k: {"cu": v["cu"], "n": len(v["functions"])} for k, v in index.items()},
        "elapsed_sec": round(time.time() - t0, 1)}
    with open(os.path.join(DECOMP_DIR, "_export_manifest.json"), "w", encoding="utf-8") as f:
        json.dump({"summary": summary, "index": index}, f, indent=1)
    log("DONE ok=%d fail=%d in %.1fs" % (n_ok, n_fail, time.time() - t0))
    idc.qexit(0)


def decompile_one(ea, hexray_ok):
    if hexray_ok:
        try:
            cf = ida_hexrays.decompile(ea)
            if cf is None:
                return asm_text(ea), "hexrays-returned-none; asm fallback"
            return str(cf), "ok (hexrays)"
        except Exception as e:
            return asm_text(ea), "hexrays-failed: %r (asm fallback)" % e
    return asm_text(ea), "asm fallback (hexrays unavailable)"


def asm_text(ea):
    f = ida_funcs.get_func(ea)
    if f is None:
        try:
            return idc.generate_disasm_line(ea, 0) or ""
        except Exception:
            return "/* no disassembly available */\n"
    lines = []
    a = f.start_ea
    while a < f.end_ea:
        try:
            t = idc.generate_disasm_line(a, 0) or ""
        except Exception:
            t = ""
        lines.append("  %s" % t)
        a = idc.next_head(a, f.end_ea)
        if a == ida_idaapi.BADADDR:
            break
    return "\n".join(lines) + "\n"


def dump_til():
    til = ida_typeinf.get_idati()
    n = ida_typeinf.get_ordinal_count(til)
    out = []
    out.append("/* IDA TIL type list after DWARF import (%d ordinals).\n"
               " * Raw dump via tinfo_t; authoritative types are the DWARF renders in\n"
               " * types_*.h. Kept as cross-reference. */\n\n" % n)
    for i in range(1, n + 1):
        try:
            tif = ida_typeinf.tinfo_t()
            if not tif.get_numbered_type(til, i):
                continue
            nm = ida_typeinf.get_numbered_type_name(til, i) or ""
            out.append("/* ordinal %d: %s */\n%s\n\n" % (i, nm, tif))
        except Exception:
            continue
    with open(os.path.join(INC_DIR, "types_ida_til_raw.txt"), "w", encoding="utf-8") as f:
        f.write("".join(out))


main()
