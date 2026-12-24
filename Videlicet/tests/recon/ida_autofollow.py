"""Read-only input analysis: export Autofollow and its small SDK wrappers."""
import ida_auto
import ida_funcs
import ida_hexrays
import ida_pro
import idautils
import idc

ida_auto.auto_wait()
ready = ida_hexrays.init_hexrays_plugin()
with open(idc.ARGV[1], "w", encoding="utf-8") as output:
    for address in idautils.Functions():
        if address not in (0x10001140, 0x100047b0) and not 0x10005290 <= address <= 0x10005490:
            continue
        output.write("\n// %s @ %08X\n" % (ida_funcs.get_func_name(address), address))
        if ready:
            try:
                output.write(str(ida_hexrays.decompile(address)) + "\n")
            except Exception as error:
                output.write("// %s\n" % error)
        for item in idautils.FuncItems(address):
            output.write("// %08X %s\n" % (item, idc.generate_disasm_line(item, 0)))
ida_pro.qexit(0)
