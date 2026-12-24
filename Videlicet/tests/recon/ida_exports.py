"""List the exports (ordinal, address, name) of a database COPY whose name matches a regex, and decompile them (idalib, closes without saving).

usage: python ida_exports.py <db copy> <out.c> <regex> [...]
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out, patterns = sys.argv[1], sys.argv[2], [re.compile(p) for p in sys.argv[3:]]
if idapro.open_database(db, run_auto_analysis=not db.lower().endswith(".i64")) != 0:
    print("open failed")
    sys.exit(1)
import ida_hexrays
import idautils

ida_hexrays.init_hexrays_plugin()
with open(out, "w", encoding="utf-8") as f:
    for index, ordinal, ea, name in idautils.Entries():
        if not any(p.search(name or "") for p in patterns):
            continue
        f.write("// export %d %08X %s\n" % (ordinal, ea, name))
        try:
            f.write("%s\n\n" % ida_hexrays.decompile(ea))
        except Exception as e:  # noqa: BLE001
            f.write("// decompile failed %s\n\n" % e)
idapro.close_database(False)
