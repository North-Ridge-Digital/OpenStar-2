"""List instructions that use given immediate values, grouped by function, and decompile the functions.

usage: python -I ida_find_imm.py <db COPY> <out.txt> <value> [<value> ...]   (values decimal or 0x..)
"""
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
values = {int(v, 0) for v in sys.argv[3:]}
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_hexrays, ida_idaapi, ida_name, ida_ua, idautils, idc

ida_hexrays.init_hexrays_plugin()
hits = {}
for fea in idautils.Functions():
    fn = ida_funcs.get_func(fea)
    for ea in idautils.FuncItems(fea):
        insn = ida_ua.insn_t()
        if ida_ua.decode_insn(insn, ea) == 0:
            continue
        for op in insn.ops:
            if op.type == ida_ua.o_void:
                break
            if op.type == ida_ua.o_imm and (op.value & 0xFFFFFFFF) in values:
                hits.setdefault(fea, []).append((ea, idc.generate_disasm_line(ea, 0)))
with open(out, "w", encoding="utf-8") as fh:
    for fea, items in sorted(hits.items()):
        fh.write("// %s @ %08X\n" % (ida_name.get_name(fea), fea))
        for ea, text in items:
            fh.write("//   %08X %s\n" % (ea, text))
        try:
            fh.write(str(ida_hexrays.decompile(fea)) + "\n\n")
        except Exception as e:  # noqa: BLE001
            fh.write("// decompile failed %s\n\n" % e)
print("functions:", len(hits))
idapro.close_database(False)
