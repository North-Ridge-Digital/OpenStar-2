"""Decompile functions of a database COPY by address (hex) or by exact / regex name into one text file (idalib, closes without saving).

usage: python ida_decompile_eas.py <db copy> <out.c> <ea-or-regex> [...]
An argument that parses as hex is an address; anything else is a regex matched against the (demangled) function names.
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out, items = sys.argv[1], sys.argv[2], sys.argv[3:]
if idapro.open_database(db, run_auto_analysis=not db.lower().endswith(".i64")) != 0:  # a fresh binary copy is analysed first
    print("open failed")
    sys.exit(1)
import ida_funcs
import ida_hexrays
import ida_name
import idautils

ida_hexrays.init_hexrays_plugin()
targets = []
patterns = []
for it in items:
    try:
        targets.append(int(it, 16))
    except ValueError:
        patterns.append(re.compile(it))
if patterns:
    for ea in idautils.Functions():
        name = ida_name.get_name(ea)
        dname = ida_name.demangle_name(name, 0) or name
        if any(p.search(name) or p.search(dname) for p in patterns):
            targets.append(ea)
with open(out, "w", encoding="utf-8") as f:
    for ea in targets:
        fn = ida_funcs.get_func(ea)
        if not fn:
            f.write("// no function at %08X\n\n" % ea)
            continue
        name = ida_name.get_name(fn.start_ea)
        dname = ida_name.demangle_name(name, 0) or name
        try:
            f.write("// %s @ %08X\n%s\n\n" % (dname, fn.start_ea, ida_hexrays.decompile(fn.start_ea)))
        except Exception as e:  # noqa: BLE001
            f.write("// %s @ %08X decompile failed: %s\n\n" % (dname, fn.start_ea, e))
idapro.close_database(False)
