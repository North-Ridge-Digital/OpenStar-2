"""List viz.exe's Tcl surface: imports from the Tcl/Tk/Itcl/Itk/Tix DLLs and every call site of the command
registration functions, with the decompiled line that names the command.

usage: python -I ida_tcl_surface.py <viz.i64 COPY> <out.txt> [<import-name-regex>]
Without the regex: lists the Tcl/Tk/Itcl/Itk/Tix imports and all registration calls (Tcl_CreateCommand and
Tcl_CreateObjCommand). With the regex: lists the xrefs of the matching imports with the decompiled lines.
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
pattern = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_hexrays, ida_nalt, ida_name, idautils

ida_hexrays.init_hexrays_plugin()

imports = []  # (ea, module, name)
for i in range(ida_nalt.get_import_module_qty()):
    module = ida_nalt.get_import_module_name(i)

    def cb(ea, name, ordinal, module=module):
        imports.append((ea, module, name or ("#%d" % ordinal)))
        return True

    ida_nalt.enum_import_names(i, cb)

wanted = [(ea, m, n) for ea, m, n in imports if re.match(r"(tcl|tk|itcl|itk|tix)", (m or "").lower())]
cache = {}


def lines_of(ea):
    fn = ida_funcs.get_func(ea)
    if not fn:
        return None, []
    if fn.start_ea not in cache:
        try:
            cache[fn.start_ea] = str(ida_hexrays.decompile(fn.start_ea)).split("\n")
        except Exception as e:  # noqa: BLE001
            cache[fn.start_ea] = ["decompile failed %s" % e]
    return fn, cache[fn.start_ea]


with open(out, "w", encoding="utf-8") as fh:
    if pattern is None:
        fh.write("== imports from the Tcl/Tk family (%d)\n" % len(wanted))
        for ea, m, n in sorted(wanted, key=lambda t: (t[1], t[2])):
            fh.write("  %08X %-12s %-40s xrefs=%d\n" % (ea, m, n, len(list(idautils.XrefsTo(ea)))))
        fh.write("\n")
    for ea, m, n in wanted:
        if pattern is None:
            if n not in ("Tcl_CreateCommand", "Tcl_CreateObjCommand"):
                continue
        elif not pattern.search(n):
            continue
        fh.write("== %s!%s @ %08X\n" % (m, n, ea))
        for x in idautils.XrefsTo(ea):
            fn, lines = lines_of(x.frm)
            if fn is None:
                fh.write("   %08X (no function)\n" % x.frm)
                continue
            fh.write("   %08X in %s @ %08X\n" % (x.frm, ida_name.get_name(fn.start_ea), fn.start_ea))
            for line in lines:
                if n in line or ("(*" in line and False):
                    fh.write("        %s\n" % line.strip())
        fh.write("\n")
idapro.close_database(False)
