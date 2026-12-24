"""List the call targets (address, name) of the given functions.
usage: python -I ida_callees.py <db.i64> <out.txt> <ADDR> [<ADDR> ...]   (opens a COPY of the database, closes without saving)"""
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_name, idautils, idc

with open(out, "w", encoding="utf-8") as fh:
    for a in sys.argv[3:]:
        ea = int(a, 16)
        fn = ida_funcs.get_func(ea)
        if not fn:
            fh.write("// no function at %08X\n" % ea)
            continue
        fh.write("// %08X %s\n" % (fn.start_ea, ida_name.get_name(fn.start_ea)))
        seen = set()
        for item in idautils.FuncItems(fn.start_ea):
            for x in idautils.XrefsFrom(item, 0):
                if x.type in (16, 17):  # fl_CN, fl_CF
                    if x.to in seen:
                        continue
                    seen.add(x.to)
                    nm = ida_name.get_name(x.to)
                    dm = ida_name.demangle_name(nm, 0) or nm
                    fh.write("  %08X %s\n" % (x.to, dm[:150]))
idapro.close_database(False)
