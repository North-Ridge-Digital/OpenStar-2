# Disassembles the function containing an address: python ida_disasm.py <plugin.evp> <out.asm> <hex-address>
import sys
import idapro
idapro.enable_console_messages(False)
rc = idapro.open_database(sys.argv[1], run_auto_analysis=False)
import idc, idautils, ida_funcs
start = int(sys.argv[3], 16)
fn = ida_funcs.get_func(start)
out = open(sys.argv[2], "w")
for ea in idautils.FuncItems(fn.start_ea):
    out.write("%08X  %s\n" % (ea, idc.generate_disasm_line(ea, 0)))
idapro.close_database(False)
