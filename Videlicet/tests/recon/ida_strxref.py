"""Find the functions that reference string literals containing a substring, and print the decompiled lines around the use.

usage: python -I ida_strxref.py <db.i64> <out.txt> <substring> [<substring> ...]    (database opened without auto-analysis; use a COPY)
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
subs = sys.argv[3:]
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_hexrays, ida_name, idautils

ida_hexrays.init_hexrays_plugin()
strings = idautils.Strings()
cache = {}
with open(out, "w", encoding="utf-8") as fh:
    for item in strings:
        text = str(item)
        for sub in subs:
            if sub in text:
                fh.write("== %08X %r\n" % (item.ea, text))
                for x in idautils.XrefsTo(item.ea):
                    fn = ida_funcs.get_func(x.frm)
                    if not fn:
                        fh.write("   %08X (no function)\n" % x.frm)
                        continue
                    fh.write("   %08X in %s @ %08X\n" % (x.frm, ida_name.get_name(fn.start_ea), fn.start_ea))
                    if fn.start_ea not in cache:
                        try:
                            cache[fn.start_ea] = str(ida_hexrays.decompile(fn.start_ea)).split("\n")
                        except Exception as e:  # noqa: BLE001
                            cache[fn.start_ea] = ["decompile failed %s" % e]
                    lines = cache[fn.start_ea]
                    for i, line in enumerate(lines):
                        if text in line:
                            for j in range(max(0, i - 1), min(len(lines), i + 4)):
                                fh.write("      %s\n" % lines[j].rstrip())
                            fh.write("      ...\n")
                            break
idapro.close_database(False)
