# IDA 9.4 script: dump, per function, the ordered list of direct calls (callee names) and the
# import table, as JSON. Used by tools/verify_wdf.py to compare the original TSII_BUS.sys
# (annotated database, see ida_annotate_wdf.py) with the rebuilt driver (loaded with its PDB).
#
#   idat.exe -A -S"ida_callseq.py <out.json> [pdb]" <db-or-binary>
#
# With a pdb argument the PDB is loaded first (the rebuilt driver).
import json, os
import idc, idautils, ida_auto, ida_funcs, ida_nalt, ida_name, ida_netnode, ida_ua, ida_idp, ida_xref

ida_auto.auto_wait()
OUT = idc.ARGV[1]
if len(idc.ARGV) > 2:
    n = ida_netnode.netnode("$ pdb", 0, True)
    n.altset(0, ida_nalt.get_imagebase())
    n.supset(0, idc.ARGV[2])
    idc.load_and_run_plugin("pdb", 3)
    ida_auto.auto_wait()

def clean(name):
    name = ida_name.get_short_name(ida_name.get_name_ea(idc.BADADDR, name)) or name
    for p in ("__imp_", "_imp_"):
        if name.startswith(p):
            name = name[len(p):]
    return name

funcs = {}
for fea in idautils.Functions():
    f = ida_funcs.get_func(fea)
    calls = []
    for ea in idautils.FuncItems(fea):
        insn = ida_ua.insn_t()
        if not ida_ua.decode_insn(insn, ea) or not ida_idp.is_call_insn(insn):
            continue
        tgt = None
        for x in idautils.XrefsFrom(ea, 0):
            if x.type in (ida_xref.fl_CN, ida_xref.fl_CF) or x.type in (ida_xref.dr_R,):
                tgt = x.to
                break
        if tgt is None:
            continue
        nm = ida_name.get_name(tgt) or ("%#x" % tgt)
        calls.append(clean(nm))
    funcs[ida_name.get_name(fea)] = {"ea": fea, "size": f.end_ea - f.start_ea, "calls": calls}

# IOCTL dispatch: map every control code the dispatcher tests to the first call made in the code
# that handles it. Codes come from compare-and-branch chains (cmp <code>; jz target) and from
# IDA's recovered jump tables (value = case index applied to the switch's base).
DISPATCH = idc.ARGV[3] if len(idc.ARGV) > 3 else "TsiiEvtIoDeviceControl"

def first_call_from(ea, limit=64):
    for _ in range(limit):
        insn = ida_ua.insn_t()
        if not ida_ua.decode_insn(insn, ea):
            return None
        if ida_idp.is_call_insn(insn):
            for x in idautils.XrefsFrom(ea, 0):
                if x.type in (ida_xref.fl_CN, ida_xref.fl_CF, ida_xref.dr_R):
                    return clean(ida_name.get_name(x.to))
        m = insn.get_canon_mnem()
        if m == "jmp" and insn.Op1.type == ida_ua.o_near:
            ea = insn.Op1.addr
            continue
        if m in ("retn", "ret"):
            return None
        ea += insn.size
    return None

ioctls = {}
dea = ida_name.get_name_ea(idc.BADADDR, DISPATCH)
if dea != idc.BADADDR:
    items = list(idautils.FuncItems(dea))
    for i, ea in enumerate(items):
        insn = ida_ua.insn_t()
        ida_ua.decode_insn(insn, ea)
        if insn.get_canon_mnem() == "cmp" and insn.Op2.type == ida_ua.o_imm and 0x220000 <= insn.Op2.value <= 0x22FFFF:
            nxt = ida_ua.insn_t()
            ida_ua.decode_insn(nxt, ea + insn.size)
            if nxt.get_canon_mnem() == "jz":
                ioctls["%#x" % insn.Op2.value] = first_call_from(nxt.Op1.addr)
        si = ida_nalt.get_switch_info(ea)
        if si is not None:
            import idaapi
            ct = idaapi.calc_switch_cases(ea, si)   # IDA 9: cases_and_targets_t
            if ct is not None:
                for ci in range(ct.cases.size()):
                    if ct.targets[ci] == si.defjump:
                        continue    # filler entries of the jump table that go to default
                    for v in ct.cases[ci]:
                        code = v & 0xFFFFFFFF
                        if 0x220000 <= code <= 0x22FFFF:
                            ioctls.setdefault("%#x" % code, first_call_from(ct.targets[ci]))

imports = {}
def cb(ea, name, ordinal):
    imports.setdefault(cur, []).append(name or "#%d" % ordinal)
    return True
for i in range(ida_nalt.get_import_module_qty()):
    cur = ida_nalt.get_import_module_name(i)
    ida_nalt.enum_import_names(i, cb)

with open(OUT, "w", encoding="utf-8") as fh:
    json.dump({"functions": funcs, "imports": imports, "ioctls": ioctls}, fh, indent=1, sort_keys=True)
idc.qexit(0)
