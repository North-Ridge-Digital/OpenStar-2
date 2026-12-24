"""List the functions whose raw or demangled name matches a regex (no decompile): "ADDR SIZE NAME".

usage: python -I ida_list_names.py <db.i64> <out.txt> <regex> [<regex> ...]
Open a COPY of the database (it is opened without auto analysis but idalib may still write to it).
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
patterns = [re.compile(p) for p in sys.argv[3:]]
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_name, idautils

with open(out, "w", encoding="utf-8") as fh:
    for ea in idautils.Functions():
        raw = ida_name.get_name(ea)
        dem = ida_name.get_demangled_name(ea, ida_name.GN_SHORT | ida_name.GN_DEMANGLED, 0) or raw
        if any(p.search(raw) or p.search(dem) for p in patterns):
            f = ida_funcs.get_func(ea)
            fh.write("%08X %6d %s\n" % (ea, f.end_ea - f.start_ea if f else 0, dem))
idapro.close_database(False)
