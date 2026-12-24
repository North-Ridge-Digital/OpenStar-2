import sys
import idapro
idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
cmds = sys.argv[3:]   # dec:ADDR  | xref:ADDR
rc = idapro.open_database(db, run_auto_analysis=False)
if rc != 0:
    print("open failed", rc); sys.exit(1)
import ida_hexrays, ida_funcs, ida_name, idautils, idc
ida_hexrays.init_hexrays_plugin()
with open(out, "w", encoding="utf-8") as f:
    for c in cmds:
        kind, a = c.split(":", 1)
        ea = int(a, 16)
        if kind == "dec":
            fn = ida_funcs.get_func(ea)
            if not fn:
                f.write("// no function at %08X\n\n" % ea); continue
            try:
                f.write("// %s @ %08X\n%s\n\n" % (ida_name.get_name(fn.start_ea), fn.start_ea, ida_hexrays.decompile(fn.start_ea)))
            except Exception as e:
                f.write("// %08X decompile failed %s\n\n" % (ea, e))
        elif kind == "xref":
            f.write("// xrefs to %08X (%s)\n" % (ea, ida_name.get_name(ea)))
            for x in idautils.XrefsTo(ea):
                fn = ida_funcs.get_func(x.frm)
                f.write("  %08X in %s\n" % (x.frm, ida_name.get_name(fn.start_ea) if fn else "?"))
            f.write("\n")
idapro.close_database(False)
