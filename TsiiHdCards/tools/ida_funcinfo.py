# IDA (9.x) headless script: per-function facts for tsii.x (PPC32 BE ELF).
# For every function: bounds, IDA name, direct callees (name + address), string literals
# referenced (lis/addi or lis/lwz pairs resolved by IDA as data xrefs), other data refs,
# and whether it is a PLT stub.  Also dumps every vtable found in .rodata/.data
# (offset-to-top, typeinfo ptr, slot targets) with its class from the typeinfo name.
#
# Run: idat -A -L<log> -S"ida_funcinfo.py <out.json>" <db.i64>
import json, sys
import ida_auto, ida_funcs, ida_bytes, ida_segment, ida_name, ida_pro, idautils, idc


def seg_name(ea):
    s = ida_segment.getseg(ea)
    return ida_segment.get_segm_name(s) if s else None


def cstr(ea):
    if seg_name(ea) not in (".rodata",):
        return None
    b = ida_bytes.get_strlit_contents(ea, -1, idc.STRTYPE_C)
    if b and len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b):
        return b.decode("latin-1")
    return None


def main():
    out = idc.ARGV[1]
    ida_auto.auto_wait()
    funcs = []
    for ea in idautils.Functions():
        f = ida_funcs.get_func(ea)
        calls, strs, drefs = [], [], []
        for i in idautils.FuncItems(ea):
            for x in idautils.XrefsFrom(i, 0):
                if x.type in (idc.fl_CN, idc.fl_CF):
                    calls.append([x.to, idc.get_func_name(x.to) or ida_name.get_name(x.to)])
                elif x.type in (idc.dr_O, idc.dr_R, idc.dr_W):
                    s = cstr(x.to)
                    if s is not None:
                        strs.append([i, x.to, s])
                    else:
                        drefs.append([i, x.to, ida_name.get_name(x.to) or "", seg_name(x.to) or ""])
        funcs.append({"start": f.start_ea, "end": f.end_ea, "name": idc.get_func_name(ea),
                      "seg": seg_name(ea), "calls": calls, "strings": strs, "drefs": drefs})
    # vtables: scan .rodata/.data words for [0][typeinfo][code ptrs...]
    vt = []
    for segname in (".rodata", ".data", ".sdata"):
        s = ida_segment.get_segm_by_name(segname)
        if not s:
            continue
        ea = s.start_ea
        while ea + 8 <= s.end_ea:
            ti = ida_bytes.get_dword(ea + 4)
            if ida_bytes.get_dword(ea) == 0 and ti:
                tin = ida_name.get_name(ti) or ""
                if tin.startswith("_ZTI"):
                    slots = []
                    p = ea + 8
                    while p + 4 <= s.end_ea:
                        v = ida_bytes.get_dword(p)
                        if v and ida_funcs.get_func(v) and seg_name(v) == ".text":
                            slots.append([v, idc.get_func_name(v)])
                            p += 4
                        elif v == 0 and not slots:
                            p += 4  # pure virtual may be __cxa_pure_virtual (plt) - keep scanning
                            slots.append([0, ""])
                        else:
                            if v and seg_name(v) in (".plt", "extern", ".glink"):
                                slots.append([v, ida_name.get_name(v)])
                                p += 4
                                continue
                            break
                    vt.append({"addr": ea, "typeinfo": ti, "ti_name": tin, "slots": slots})
            ea += 4
    json.dump({"functions": funcs, "vtables": vt}, open(out, "w"), indent=0)
    print("[funcinfo] %d functions, %d vtables" % (len(funcs), len(vt)))


try:
    main()
finally:
    ida_pro.qexit(0)
