"""Enumerate every parameter / push button a plugin registers (evRegister* calls).

usage: python ida_plugin_registrations.py <out.json> <plugin.evp> [<plugin.evp> ...]

Each .evp must be a COPY (idalib writes an .i64 next to it). Output: for each plugin, the
registration calls found in the decompiled functions that call any evRegister* import
(`func`, the call text) plus the PLUGIN_EXEC_ACTION / OnCommand handler addresses.
"""
import json
import re
import sys

import idapro

idapro.enable_console_messages(False)
out_path = sys.argv[1]
results = {}
CALL = re.compile(r'\b_?(evRegister\w+|evHideParameter)\s*\((.*?)\);')
for path in sys.argv[2:]:
    entry = {"registrations": [], "exports": {}, "error": None}
    results[path] = entry
    try:
        rc = idapro.open_database(path, run_auto_analysis=True)
        if rc != 0:
            entry["error"] = "open failed %s" % rc
            continue
        import ida_funcs
        import ida_hexrays
        import ida_name
        import idautils
        ida_hexrays.init_hexrays_plugin()
        reg = {}
        for ea, n in idautils.Names():
            bare = n.lstrip('_')
            if 'evRegister' in bare:
                reg[ea] = bare
            if bare.startswith('PLUGIN_') or bare.startswith('OnCommand'):
                entry["exports"][bare] = "%08X" % ea
        callers = set()
        for ea in reg:
            for x in idautils.XrefsTo(ea):
                f = ida_funcs.get_func(x.frm)
                if f:
                    callers.add(f.start_ea)
        for fea in sorted(callers):
            try:
                text = str(ida_hexrays.decompile(fea))
            except Exception as e:
                entry["registrations"].append({"func": "%08X" % fea, "decompile_failed": str(e)})
                continue
            for m in CALL.finditer(text.replace('\n', ' ')):
                if m.group(1) == "evRegisterPushButton":
                    entry["registrations"].append({"func": "%08X" % fea, "api": m.group(1), "args": m.group(2)})
                else:
                    entry["other_registration_calls"] = entry.get("other_registration_calls", 0) + 1
        idapro.close_database(False)
    except Exception as e:
        entry["error"] = repr(e)
        try:
            idapro.close_database(False)
        except Exception:
            pass
with open(out_path, "w", encoding="utf-8") as f:
    json.dump(results, f, indent=1)
