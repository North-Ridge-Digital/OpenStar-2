#!/usr/bin/env python3
"""Split an IDA/Hex-Rays export of a DaVinci ARM program into per-module TWC draft sources.

Inputs: the raw export <prog>.c/.json (decomp_native/davinci-arm/<side>/), an optional
armmatch name map, the DSP DWARF function records (decomp_native/davinci-arm/dsp/*/functions.json:
the same TWC library sources are compiled for the C64x+ with debug info, giving prototypes,
source file and line numbers), and optionally a list of library functions already emitted
elsewhere (dedup).  Every function is classified:
  crt   - PLT thunks, crt0/crti/crtn/crtstuff, libc_csu
  3p    - TI CMEM / DSP/Link user library / Codec Engine / OSAL / DMAI / libgcc (by name or by
          TI trace strings), and functions enclosed by 3p neighbours
  twc   - TWC code: TWC names, TWC strings/__FILE__ names, or enclosed by TWC neighbours
  ?     - not decidable
TWC functions are grouped into modules by the __FILE__ string they reference ("TWCFifo.c"),
by the DSP DWARF compile unit of their (transferred) name, or by address contiguity (INFERRED).
Output: <outdir>/<module>.c (draft: original address banner, DWARF prototype when known,
Hex-Rays body) and <outdir>/index.json.

usage: gendraft.py <export.c> <export.json> <outdir> <program> [--names m.json] [--dsp dir]
                   [--lib libindex.json] [--libname NAME]
"""
import argparse, glob, json, os, re

CRT = re.compile(r"^(\.init_proc|\.term_proc|start|_start|init|call_gmon_start|frame_dummy|"
                 r"__do_global_dtors_aux|__libc_csu_init|__libc_csu_fini|_init|_fini|__plt_header|"
                 r"nullsub_\d+|j_.*|__imp_.*|_Jv_RegisterClasses|__gmon_start__|atexit)$")
P3_NAME = re.compile(r"^(CMEM_|DRV_|PROC_|_IDM_|_MEM_USR|_SYNC_USR|NOTIFY_|_NOTIFY_|DSPLINK_|allocFromPool|getPool|"
                     r"_RemoveModule|__aeabi|__.*(div|mod|float|fix|extend|trunc|add|sub|mul|cmp|neg)[sdt]?i?[23]$|"
                     r"__div0|__gnu_|__udivsi3|__divsi3|__umodsi3|__modsi3|ALG_|Algorithm_|Comm_|Global_|"
                     r"Engine_|Server_|Memory_|Processor_|VISA_|LockMP_|SemMP_|Sem_|Lock_|Thread_|GT_|"
                     r"AUDDEC1_|VIDDEC2_|Dmai_|Buffer_|BufTab_|Rendezvous_|Fifo_|Pause_)")
P3_STR = re.compile(r"Engine_|Comm_|Processor_|ti\.sdo|VISA_|Algorithm_|LockMP|SemMP|Memory_[a-zA-Z_]+>|Global_|"
                    r"Server_|GT: |GT_|CMEM Error|/dev/dsplink|/dev/cmem|ID_API_|Entered enterCS|"
                    r"Event worker thread|assertion violation|AUDDEC1_|VIDDEC2_|VIDENC1_|AUDENC1_|"
                    r"illegal trace mask|ModNameListElem|Rendezvous|Dmai|ALG_create|\[DSP\]|CE_DEBUG|"
                    r"OSAL|ProcMgr|DSPLINK|LDRV_|PMGR_|_DRV_|_SYNC_|ERROR> invalid|doCmd>|daemon>")
MOD_STR = re.compile(r"^((?:TWC|Twc)[A-Za-z0-9_]*|stdmain|captest|pciutil|twccp|TWCSerialServer)\.(c|cpp)$")


def parse_export(path):
    src = open(path, encoding="utf-8").read()
    parts = re.split(r"/\* =+\n \* FUNCTION : (.*)\n \* ADDRESS  : 0x([0-9a-f]+) \.\. 0x([0-9a-f]+).*\n"
                     r" \* STATUS   : (.*)\n \* =+ \*/\n", src)
    out = []
    for i in range(1, len(parts) - 1, 5):
        out.append({"name": parts[i].replace(" [library]", ""), "start": int(parts[i + 1], 16),
                    "end": int(parts[i + 2], 16), "status": parts[i + 3], "body": parts[i + 4].rstrip() + "\n"})
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("export_c"); ap.add_argument("export_json"); ap.add_argument("outdir"); ap.add_argument("program")
    ap.add_argument("--names"); ap.add_argument("--dsp"); ap.add_argument("--strref", action="append", default=[]); ap.add_argument("--lib"); ap.add_argument("--libname")
    a = ap.parse_args()
    funcs = parse_export(a.export_c)
    meta = {f["start"]: f for f in json.load(open(a.export_json))["functions"]}
    names = {}
    if a.names:
        names = {m["start"]: m["match"] for m in json.load(open(a.names)) if m["match"]}
    dsp, dspcu = {}, {}
    if a.dsp:
        for fj in glob.glob(os.path.join(a.dsp, "*", "functions.json")):
            for r in json.load(open(fj)):
                dsp.setdefault(r["name"], r)
                dspcu.setdefault(r["name"], set()).add(r["cu"])
    lib = {}
    if a.lib:
        lib = {r["name"]: r for r in json.load(open(a.lib)) if r["class"] == "twc"}
    for f in funcs:
        m = meta.get(f["start"], {})
        f["thunk"] = m.get("thunk", False)
        f["orig_name"] = names.get(f["start"]) or (None if f["name"].startswith("sub_") else f["name"])
        nm = f["orig_name"] or ""
        strs = re.findall(r'"((?:[^"\\]|\\.)*)"', f["body"])
        f["strings"] = strs
        mods = [s for s in strs if MOD_STR.match(s)]
        f["module"] = os.path.splitext(mods[0])[0] if mods else None
        f["module_src"] = "__FILE__" if mods else None
        if not mods and any("[-G/-D]" in s for s in strs):   # the GPP-side stdmain.c main()
            f["module"], f["module_src"] = "stdmain", "usage string (stdmain.c)"
        if nm in dsp and not f["module"] and len(dspcu[nm]) == 1 and nm not in ("TWCMain", "TWCStartupFxn"):
            f["module"] = os.path.splitext(dsp[nm]["cu"])[0]
            f["module_src"] = "dsp-dwarf"
        if f["thunk"] or CRT.match(nm) or f["start"] >= 0x10000000:
            f["class"] = "crt"
        elif P3_NAME.match(nm) or any(P3_STR.search(s) for s in strs):
            f["class"] = "3p"
        elif nm.startswith(("TWC", "_TWC", "Twc")) or nm == "main" or f["module"] or \
                any(re.search(r"TWC|Twc", s) for s in strs):
            f["class"] = "twc"
        else:
            f["class"] = "?"
    # gap fill by neighbours (ignoring crt), repeated until stable
    seq = [f for f in funcs if f["class"] != "crt"]
    for _ in range(4):
        for i, f in enumerate(seq):
            if f["class"] != "?":
                continue
            lo = next((g["class"] for g in reversed(seq[:i]) if g["class"] != "?"), None)
            hi = next((g["class"] for g in seq[i + 1:] if g["class"] != "?"), None)
            if lo and lo == hi:
                f["class"] = lo
                f["gap"] = True
    # module by contiguity
    cur = a.program  # code before the first library module is the program's own source file
    for f in seq:
        if f["class"] != "twc":
            cur = None if f["class"] == "3p" and cur != a.program else cur
            continue
        if f["module"]:
            cur = f["module"]
        elif cur:
            f["module"] = cur
            f["module_src"] = "contiguity (INFERRED)"
        else:
            f["module"] = a.program + "_unassigned"
            f["module_src"] = "none"
    # name recovery for stripped functions:
    #  (1) a single __FUNCTION__-like string (TWC identifier, not a file name) in the body;
    #  (2) __FILE__/__LINE__ pairs passed to TWCMalloc/TWCFree/trace macros: the line lies in the
    #      [begin,end] line range of exactly one function of that file in the DSP DWARF.
    taken = {f["orig_name"] for f in funcs if f["orig_name"]}
    bycu = {}
    for nm_, r in dsp.items():
        bycu.setdefault(r["cu"], []).append(r)
    for f in funcs:
        if f["orig_name"] or f["class"] != "twc":
            continue
        mods_here = {os.path.splitext(m)[0] for m in f["strings"] if MOD_STR.match(m)}
        idents = sorted({x for x in f["strings"] if re.match(r"^_?(TWC|Twc)[A-Za-z0-9_]+$", x)
                         and x not in taken and x not in mods_here and x not in ("TWCMain", "TWCStdMemAlloc")
                         and (x in dsp or re.search(r"(Create|Destroy|Start|Stop|Thread|Get|Put|Free|Alloc|Dump|"
                                                    r"Process|Reset|Init|Open|Close|Read|Write|Seek|Pause|Resume|"
                                                    r"Send|Recv|Service|Manager|Handler|Cmd|Defaults|Discard|Use\w+)$", x))})
        if len(idents) == 1:
            f["orig_name"], f["name_src"] = idents[0], "__FUNCTION__ string (INFERRED)"
            taken.add(idents[0])
            continue
        hits = set()
        for fn, ln in re.findall(r'"((?:TWC|Twc)\w*\.(?:c|cpp))",\s*(?:a\d+:\s*)?(\d+)', f["body"]):
            for r in bycu.get(fn, ()):
                if r["line"] and r["end_line"] and r["line"] <= int(ln) <= r["end_line"]:
                    hits.add(r["name"])
        if len(hits) == 1:
            h = hits.pop()
            if h not in taken:
                f["orig_name"], f["name_src"] = h, "__LINE__ inside DSP DWARF line range (INFERRED)"
                taken.add(h)
    #  (3) same set of distinctive string literals as exactly one named function of a reference
    #      export (--strref, e.g. the unstripped captest): another build of the same TWC source.
    def strkey(strs):
        k = frozenset(x for x in strs if len(x) >= 8 and not MOD_STR.match(x))
        return k if k else None
    refkeys = {}
    for rp in a.strref:
        for g in parse_export(rp):
            if not g["name"].startswith("sub_"):
                k = strkey(re.findall(r'"((?:[^"\\]|\\.)*)"', g["body"]))
                if k:
                    refkeys.setdefault(k, set()).add(g["name"].replace(" [library]", ""))
    for f in funcs:
        if f["orig_name"] or f["class"] != "twc":
            continue
        k = strkey(f["strings"])
        c = refkeys.get(k, set()) - taken if k else set()
        if len(c) == 1:
            f["orig_name"], f["name_src"] = c.pop(), "same string literals as the reference build (INFERRED)"
            taken.add(f["orig_name"])
    os.makedirs(a.outdir, exist_ok=True)
    for old in glob.glob(os.path.join(a.outdir, "*.c")):
        os.remove(old)
    bymod = {}
    for f in funcs:
        if f["class"] == "twc":
            bymod.setdefault(f["module"], []).append(f)
    for mod, fl in bymod.items():
        hdr = [f"/*\n * {mod}.c - TWC module of {a.program} (DaVinci DM6467 ARM, GPP side).\n *",
               " * DRAFT generated by src/davinci/tools/gendraft.py from the Hex-Rays export",
               f" * decomp_native/davinci-arm/.../{os.path.basename(a.export_c)}: bodies are machine output",
               " * (Hex-Rays pseudo-C, not yet compilable).  Names: original where transferred from the",
               " * unstripped captest/pciutil builds or from the DSP DWARF; sub_XXXX otherwise.  The",
               " * prototype lines come from the DSP-side DWARF of the same TWC source file when available.",
               " */", '#include "twc_gpp_draft.h"', ""]
        body = []
        for f in sorted(fl, key=lambda x: x["start"]):
            nm = f["orig_name"] or f["name"]
            ln = [f"/* {'=' * 74}", f" * {nm}  @ {f['start']:#010x}..{f['end']:#010x} ({f['end'] - f['start']} bytes)"]
            if f.get("name_src"):
                ln.append(f" * name: {f['name_src']} (IDA: {f['name']})")
            elif f["orig_name"] and f["orig_name"] != f["name"]:
                ln.append(f" * name: transferred from reference build (IDA: {f['name']})")
            if not f["orig_name"]:
                ln.append(" * name: INFERRED/unknown (stripped)")
            ln.append(f" * module: {f['module']} ({f['module_src']})" + (" ; class by neighbours (INFERRED)" if f.get("gap") else ""))
            d = dsp.get(nm)
            if d:
                ln.append(f" * DSP DWARF: {d['cu']}:{d['line']}..{d['end_line']}  {d['prototype']}")
            ln.append(f" * status: {f['status']}")
            ln.append(f" * {'=' * 74} */")
            if nm in lib and a.libname:
                ln.append(f"/* identical machine code to {a.libname} {lib[nm]['start']:#x}: see that module */\n")
                body.append("\n".join(ln))
                continue
            body.append("\n".join(ln) + "\n" + f["body"])
        with open(os.path.join(a.outdir, mod + ".c"), "w", encoding="utf-8", newline="\n") as o:
            o.write("\n".join(hdr) + "\n" + "\n".join(body))
    idx = [{k: f.get(k) for k in ("name", "orig_name", "name_src", "start", "end", "class", "module", "module_src",
                                  "status")}
           for f in funcs]
    for r in idx:
        r["name"] = r["orig_name"] or r["name"]
    with open(os.path.join(a.outdir, "index.json"), "w", encoding="utf-8", newline="\n") as o:
        json.dump(idx, o, indent=0)
    cnt = {}
    for f in funcs:
        cnt[f["class"]] = cnt.get(f["class"], 0) + 1
    print(a.program, cnt, "modules:", len(bymod))


if __name__ == "__main__":
    main()
