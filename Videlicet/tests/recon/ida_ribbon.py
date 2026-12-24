"""Export original 2DRibbon spline evidence from an isolated IDA database.

Run idat -A -o<new database> -S"<this script> <output>" <2DRibbon.evp>.
The input DLL is never modified. This is a reconstruction tool, not runtime code.
"""
import ida_auto
import ida_funcs
import ida_hexrays
import ida_name
import ida_pro
import idautils
import idc

ida_auto.auto_wait()
output = idc.ARGV[1]
ready = ida_hexrays.init_hexrays_plugin()
with open(output, "w", encoding="utf-8") as stream:
    stream.write("// Original 2DRibbon spline implementation; decompiler output is evidence, not a specification.\n")
    for address in idautils.Functions():
        raw = ida_funcs.get_func_name(address)
        name = ida_name.demangle_name(raw, idc.get_inf_attr(idc.INF_SHORT_DN)) or raw
        selected = any(token in name for token in (
            "CVSpline", "CVMultiplePolygonSpline", "CVSinglePolygonSpline", "C2DLine",
            "C2DRibbon::", "evVertex3D::normalize"))
        if not selected:
            continue
        stream.write("\n// %s @ %08X\n" % (name, address))
        if ready:
            try:
                stream.write(str(ida_hexrays.decompile(address)) + "\n")
            except Exception as error:
                stream.write("// Decompilation failed: %s\n" % error)
        else:
            stream.write("// Decompiler unavailable.\n")
    stream.write("// END\n")
ida_pro.qexit(0)
