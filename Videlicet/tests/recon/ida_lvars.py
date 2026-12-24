"""Print the local variables (name, argument?, stack offset, type) of the decompiled functions whose name matches a regex (idalib, database COPY, closes without saving).

usage: python ida_lvars.py <db or binary copy> <regex> [...]
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, patterns = sys.argv[1], [re.compile(p) for p in sys.argv[2:]]
if idapro.open_database(db, run_auto_analysis=not db.lower().endswith(".i64")) != 0:
    print("open failed")
    sys.exit(1)
import ida_hexrays
import ida_name
import idautils

ida_hexrays.init_hexrays_plugin()
for ea in idautils.Functions():
    name = ida_name.get_name(ea)
    dname = ida_name.demangle_name(name, 0) or name
    if not any(p.search(name) or p.search(dname) for p in patterns):
        continue
    print("%08X %s" % (ea, dname))
    try:
        cfunc = ida_hexrays.decompile(ea)
    except Exception as e:  # noqa: BLE001
        print("  decompile failed", e)
        continue
    for i, lv in enumerate(cfunc.get_lvars()):
        print("  %3d %-16s arg=%d stk=%s type=%s" % (i, lv.name, lv.is_arg_var, ("%+d" % lv.get_stkoff()) if lv.is_stk_var() else "-", lv.type().dstr()))
idapro.close_database(False)
