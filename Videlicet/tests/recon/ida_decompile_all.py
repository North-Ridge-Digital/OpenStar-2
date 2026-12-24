import sys
import idapro
idapro.enable_console_messages(False)
db = sys.argv[1]; out = sys.argv[2]
rc = idapro.open_database(db, run_auto_analysis=True)
if rc != 0:
    print("open failed", rc); sys.exit(1)
import ida_hexrays, ida_funcs, ida_name, idautils, ida_auto
ida_auto.auto_wait()
ida_hexrays.init_hexrays_plugin()
with open(out, "w", encoding="utf-8") as f:
    for ea in idautils.Functions():
        nm = ida_name.get_name(ea)
        try:
            f.write("// %s @ %08X\n%s\n\n" % (nm, ea, ida_hexrays.decompile(ea)))
        except Exception as e:
            f.write("// %s @ %08X failed %s\n\n" % (nm, ea, e))
idapro.close_database(False)
