"""Create a fresh IDA database for a binary (a COPY of it) and decompile every function whose name or body matches.

usage: python -I ida_analyze_new.py <binary COPY> <out_dir> <out.c> [<substring-in-decompiled-text> ...]
Creates <out_dir>/<name>.i64 (auto-analysis), writes every decompiled function that contains one of the substrings
(or all functions when none are given) to <out.c>. Run only on copies, never on a unit's file.
"""
import os
import sys

import idapro

idapro.enable_console_messages(False)
binary, out_dir, out = sys.argv[1], sys.argv[2], sys.argv[3]
subs = sys.argv[4:]
os.makedirs(out_dir, exist_ok=True)
db = os.path.join(out_dir, os.path.splitext(os.path.basename(binary))[0] + ".i64")
if idapro.open_database(binary, run_auto_analysis=True, args="-o" + db) != 0:
    print("open failed")
    sys.exit(1)
import ida_funcs, ida_hexrays, ida_name, idautils

ida_hexrays.init_hexrays_plugin()
count = 0
with open(out, "w", encoding="utf-8") as fh:
    for ea in idautils.Functions():
        fn = ida_funcs.get_func(ea)
        try:
            text = str(ida_hexrays.decompile(fn.start_ea))
        except Exception as e:  # noqa: BLE001
            continue
        if subs and not any(s in text for s in subs):
            continue
        fh.write("// %s @ %08X\n%s\n\n" % (ida_name.get_name(fn.start_ea), fn.start_ea, text))
        count += 1
print("functions written:", count)
idapro.close_database(True)
