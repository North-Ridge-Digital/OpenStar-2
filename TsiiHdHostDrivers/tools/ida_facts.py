# IDA 9.4 script: dump per-function facts of an x86 driver image loaded with its PDB, as JSON,
# for tools/verify.py (original tsii_*.sys 1.0.9 vs rebuilt).
#
#   idat.exe -A -T"Portable executable" -o<db.i64> -S"ida_facts.py <out.json> <pdb> [dispatcher]" <x.sys>
#
# Per function: decorated name, short name, size, and in code order
#   calls    direct calls / calls through the IAT (callee short names); indirect calls through a
#            table as "[+disp]" (in the KMDF wrappers: WdfFunctions[disp/4])
#   strings  string literals referenced
#   consts   immediate operands that are not addresses, as hex (values >= 0x10)
# plus the import table and the IOCTL codes the dispatcher tests (cmp chains, jump tables).
import json
import re

import idc, idautils, ida_auto, ida_funcs, ida_nalt, ida_name, ida_netnode, ida_ua, ida_idp, ida_xref, ida_bytes, ida_segment

OUT = idc.ARGV[1]
PDB = idc.ARGV[2]
DISPATCH = idc.ARGV[3] if len(idc.ARGV) > 3 else None

ida_auto.auto_wait()
n = ida_netnode.netnode("$ pdb", 0, True)
n.altset(0, ida_nalt.get_imagebase())
n.supset(0, PDB)
idc.load_and_run_plugin("pdb", 3)
ida_auto.auto_wait()


def short(name):
    if not name:
        return name
    for p in ("__imp_", "_imp_"):
        if name.startswith(p):
            name = name[len(p):]
    d = idc.demangle_name(name, idc.get_inf_attr(idc.INF_SHORT_DEMNAMES))
    if d:
        d = re.sub(r"\(.*$", "", d)
        return d.split()[-1] if d.split() else d
    m = re.match(r"^[_@]?(.+?)(@\d+)?$", name)
    return m.group(1) if m else name


def callee(ea):
    for x in idautils.XrefsFrom(ea, 0):
        if x.type in (ida_xref.fl_CN, ida_xref.fl_CF, ida_xref.dr_R) and ida_segment.getseg(x.to):
            return short(ida_name.get_name(x.to) or ("%#x" % x.to))
    insn = ida_ua.insn_t()
    ida_ua.decode_insn(insn, ea)
    op = insn.Op1
    if op.type == ida_ua.o_displ and op.reg in (4, 5):
        return "[stack]"      # call through a local (esp/ebp based): frame offsets are not comparable
    if op.type == ida_ua.o_displ:
        return "[+%#x]" % (op.addr & 0xFFFFFFFF)
    if op.type == ida_ua.o_phrase:
        return "[+0]"
    return None


funcs = {}
for fea in idautils.Functions():
    f = ida_funcs.get_func(fea)
    name = ida_name.get_name(fea)
    calls, strings, consts = [], [], []
    for ea in idautils.FuncItems(fea):
        insn = ida_ua.insn_t()
        if not ida_ua.decode_insn(insn, ea):
            continue
        if ida_idp.is_call_insn(insn):
            c = callee(ea)
            if c:
                calls.append(c)
            continue
        for x in idautils.DataRefsFrom(ea):
            if ida_bytes.is_strlit(ida_bytes.get_flags(x)) and ida_nalt.get_str_type(x) not in (-1, ida_nalt.STRTYPE_C):
                s = idc.get_strlit_contents(x, -1, ida_nalt.get_str_type(x))     # UTF-16 literals
                if s is not None:
                    strings.append(s.decode("latin-1"))
                continue
            if not ida_segment.getseg(x) or ida_bytes.is_code(ida_bytes.get_flags(x)):
                continue
            if ida_bytes.get_byte(x - 1) != 0 and ida_bytes.get_item_head(x) != x:
                continue      # lands inside other text: an immediate that happens to be an address
            # 8-bit strings are read the same way in both images whatever IDA typed the target
            # as: string literal, short static const char[] left as data, or a literal copied
            # into a local array by dword moves. Accept a NUL-terminated printable run >= 4.
            s = idc.get_strlit_contents(x, -1, ida_nalt.STRTYPE_C)
            if s and len(s) >= 4 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
                strings.append(s.decode("latin-1"))
        fl = ida_bytes.get_flags(ea)
        for op in insn.ops:
            if op.type == ida_ua.o_void:
                break
            if op.type == ida_ua.o_imm and not ida_bytes.is_off(fl, op.n):
                v = op.value & 0xFFFFFFFF
                if 0x10 <= v < 0xFFFFFFF0:
                    consts.append("%#x" % v)
    funcs[name] = {"ea": fea, "short": short(name), "size": f.end_ea - f.start_ea,
                   "calls": calls, "strings": strings, "consts": consts}


def first_call_from(ea, limit=96):
    for _ in range(limit):
        insn = ida_ua.insn_t()
        if not ida_ua.decode_insn(insn, ea):
            return None
        if ida_idp.is_call_insn(insn):
            return callee(ea)
        m = insn.get_canon_mnem()
        if m == "jmp" and insn.Op1.type == ida_ua.o_near:
            ea = insn.Op1.addr
            continue
        if m in ("retn", "ret"):
            return "(return)"
        ea += insn.size
    return None


ioctls = {}
if DISPATCH:
    dea = idc.BADADDR
    for fn, v in funcs.items():
        if v["short"] == DISPATCH:
            dea = v["ea"]
    if dea != idc.BADADDR:
        import idaapi
        for ea in idautils.FuncItems(dea):
            insn = ida_ua.insn_t()
            ida_ua.decode_insn(insn, ea)
            mn = insn.get_canon_mnem()
            oid = DISPATCH.startswith("MP")      # NDIS OID dispatcher: any OID value
            if mn == "cmp" and insn.Op2.type == ida_ua.o_imm and (
                    0x220000 <= insn.Op2.value <= 0x22FFFF or (oid and insn.Op2.value >= 0x10000)):
                nxt = ida_ua.insn_t()
                ida_ua.decode_insn(nxt, ea + insn.size)
                if nxt.get_canon_mnem() in ("jz", "je"):
                    ioctls["%#x" % (insn.Op2.value & 0xFFFFFFFF)] = first_call_from(nxt.Op1.addr)
            si = ida_nalt.get_switch_info(ea)
            if si is not None:
                ct = idaapi.calc_switch_cases(ea, si)
                if ct is not None:
                    for ci in range(ct.cases.size()):
                        if ct.targets[ci] == si.defjump:
                            continue
                        for v in ct.cases[ci]:
                            code = v & 0xFFFFFFFF
                            if 0x220000 <= code <= 0x22FFFF or oid:
                                ioctls.setdefault("%#x" % code, first_call_from(ct.targets[ci]))

imports = {}
cur = None


def cb(ea, name, ordinal):
    imports.setdefault(cur, []).append(name or "#%d" % ordinal)
    return True


for i in range(ida_nalt.get_import_module_qty()):
    cur = ida_nalt.get_import_module_name(i)
    ida_nalt.enum_import_names(i, cb)

with open(OUT, "w", encoding="utf-8") as fh:
    json.dump({"functions": funcs, "imports": imports, "ioctls": ioctls}, fh, indent=1, sort_keys=True)
idc.qexit(0)
