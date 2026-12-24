# Headless: finish auto-analysis (loading the PDB that sits next to the input when present),
# then write <out>.json with every function: name, demangled name, start, end, and a
# position-independent fingerprint for cross-build matching:
#   - "mnem": hash of the mnemonic sequence (operands dropped, so relocations do not matter)
#   - "consts": sorted immediate constants and referenced string literals
#   - "calls": number of call sites, "blocks": basic blocks, "size"
# Run: idat.exe -A -T"Portable executable" -o<db.i64> -S"ida_symbols.py <out-stem> [pdb-path]" <binary>
import hashlib, json, os
import ida_auto, ida_bytes, ida_funcs, ida_gdl, ida_name, ida_nalt, ida_pro, ida_ua, idautils, idc


def load_pdb(path):
    import ida_netnode
    n = ida_netnode.netnode("$ pdb")
    n.altset(0, ida_nalt.get_imagebase())
    n.supset(0, path)
    idc.load_and_run_plugin("pdb", 3)


def fingerprint(f):
    mn, consts, calls = [], set(), 0
    for ea in idautils.FuncItems(f.start_ea):
        insn = ida_ua.insn_t()
        if not ida_ua.decode_insn(insn, ea):
            continue
        m = insn.get_canon_mnem()
        mn.append(m)
        if m == "call":
            calls += 1
        for op in insn.ops:
            if op.type == ida_ua.o_void:
                break
            if op.type == ida_ua.o_imm and 0x100 < op.value < 0x10000000 and not ida_bytes.is_mapped(op.value):
                consts.add(op.value)
        for dref in idautils.DataRefsFrom(ea):
            if ida_bytes.is_strlit(ida_bytes.get_flags(dref)):
                s = idc.get_strlit_contents(dref, -1, idc.get_str_type(dref))
                if s:
                    consts.add(s.decode("latin-1")[:80])
    blocks = sum(1 for _ in ida_gdl.FlowChart(f))
    return {"mnem": hashlib.sha1(" ".join(mn).encode()).hexdigest()[:16], "ninsn": len(mn),
            "consts": sorted(map(str, consts))[:40], "calls": calls, "blocks": blocks}


def main():
    stem = idc.ARGV[1]
    if len(idc.ARGV) > 2 and os.path.isfile(idc.ARGV[2]):
        ida_auto.auto_wait()
        load_pdb(idc.ARGV[2])
    ida_auto.auto_wait()
    out = []
    for ea in idautils.Functions():
        f = ida_funcs.get_func(ea)
        name = ida_name.get_name(ea)
        out.append({"start": f.start_ea, "end": f.end_ea, "name": name,
                    "demangled": idc.demangle_name(name, idc.get_inf_attr(idc.INF_SHORT_DN)) or name,
                    "lib": bool(f.flags & ida_funcs.FUNC_LIB), **fingerprint(f)})
    with open(stem + ".json", "w", encoding="utf-8") as fh:
        json.dump({"input": ida_nalt.get_input_file_path(), "imagebase": ida_nalt.get_imagebase(),
                   "functions": out}, fh)
    print(f"[ida_symbols] {len(out)} functions -> {stem}.json")


try:
    main()
finally:
    ida_pro.qexit(0)
