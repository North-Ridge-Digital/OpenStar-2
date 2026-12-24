"""Inspect native global object table initialization; diagnostic only."""
import ida_auto, ida_hexrays, ida_funcs, ida_pro, idautils, idc
import traceback
status=1
try:
    ida_auto.auto_wait()
    if not ida_hexrays.init_hexrays_plugin(): raise RuntimeError("Hex-Rays unavailable")
    with open(idc.ARGV[1],"w",encoding="utf-8") as output:
        functions=set()
        for target in (0x5E1FE0,0xF96484,0xF96488,0xF96490,0xABE4BC):
            output.write("// references to %08X\n"%target)
            for ref in idautils.XrefsTo(target):
                output.write("%08X %s\n"%(ref.frm,idc.generate_disasm_line(ref.frm,0)))
                f=ida_funcs.get_func(ref.frm)
                if f and (target==0x5E1FE0 or f.start_ea>0x790000):functions.add(f.start_ea)
        for address in sorted(functions):
            output.write("\n// %08X %s\n%s\n"%(address,idc.get_func_name(address),ida_hexrays.decompile(address)))
    status=0
except Exception:traceback.print_exc()
finally:ida_pro.qexit(status)
