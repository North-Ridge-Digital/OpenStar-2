"""Decompile every function whose (demangled or raw) name matches a regex; write one C file plus an index.

usage: python -I ida_decompile_matching.py <db.i64> <out.c> <regex> [<regex> ...]
The database is opened without auto-analysis (use a COPY). Output: Hex-Rays pseudocode with a header per function and an
index line "ADDR SIZE NAME" at the top of the file.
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
import ida_funcs, ida_hexrays, ida_name, idautils

ida_hexrays.init_hexrays_plugin()
hits = []
for ea in idautils.Functions():
    raw = ida_name.get_name(ea)
    dem = ida_name.get_demangled_name(ea, ida_name.GN_SHORT | ida_name.GN_DEMANGLED, 0) or raw
    if any(p.search(raw) or p.search(dem) for p in patterns):
        f = ida_funcs.get_func(ea)
        hits.append((ea, f.end_ea - f.start_ea if f else 0, raw))
with open(out, "w", encoding="utf-8") as fh:
    fh.write("// index\n")
    for ea, size, raw in hits:
        fh.write("//  %08X %6d %s\n" % (ea, size, raw))
    fh.write("\n")
    for ea, size, raw in hits:
        try:
            fh.write("// %s @ %08X (%d bytes)\n%s\n\n" % (raw, ea, size, ida_hexrays.decompile(ea)))
        except Exception as e:  # noqa: BLE001
            fh.write("// %s @ %08X decompile failed %s\n\n" % (raw, ea, e))
idapro.close_database(False)
