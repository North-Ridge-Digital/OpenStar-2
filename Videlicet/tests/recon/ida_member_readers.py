import sys
import idapro
idapro.enable_console_messages(False)
idapro.open_database(sys.argv[1], run_auto_analysis=False)
import ida_typeinf, ida_funcs, ida_name, idautils, idc, ida_ua, ida_hexrays, ida_bytes
ida_hexrays.init_hexrays_plugin()
out = open(sys.argv[2], "w")
til = ida_typeinf.get_idati()
tif = ida_typeinf.tinfo_t()
assert tif.get_named_type(til, "Plugin"), "no Plugin type"
udm = ida_typeinf.udm_t(); udm.name = "exec_per_field"
idx = tif.find_udm(udm, ida_typeinf.STRMEM_NAME)
out.write("find_udm idx %s offset_bits %s offset_bytes %s\n" % (idx, udm.offset, udm.offset//8))
X = udm.offset // 8
# scan all code for displacement operands == X
hits = {}
for fea in idautils.Functions():
    fn = ida_funcs.get_func(fea)
    for head in idautils.Heads(fn.start_ea, fn.end_ea):
        if not ida_bytes.is_code(ida_bytes.get_flags(head)): continue
        insn = ida_ua.insn_t()
        if ida_ua.decode_insn(insn, head) == 0: continue
        for op in insn.ops:
            if op.type == ida_ua.o_void: break
            if op.type == ida_ua.o_displ and op.addr == X:
                hits.setdefault(fn.start_ea, []).append(head)
out.write("functions with a [reg+%#x] operand: %d\n" % (X, len(hits)))
found = []
for fea in hits:
    try:
        txt = str(ida_hexrays.decompile(fea))
    except Exception:
        continue
    if "exec_per_field" in txt:
        found.append(fea)
        out.write("READER %08X %s\n" % (fea, ida_name.get_name(fea)))
        for line in txt.split("\n"):
            if "exec_per_field" in line: out.write("    "+line.strip()+"\n")
idapro.close_database(False)
