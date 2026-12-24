"""Lists the import modules of the database and (optionally) the imports whose name matches a regex.
usage: python -I ida_imports.py <db.i64> <out.txt> [<name regex>]"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
pattern = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_nalt

with open(out, "w", encoding="utf-8") as fh:
    for i in range(ida_nalt.get_import_module_qty()):
        module = ida_nalt.get_import_module_name(i)
        names = []

        def callback(ea, name, ordinal):
            names.append((ea, name, ordinal))
            return True

        ida_nalt.enum_import_names(i, callback)
        fh.write("== %s (%d imports)\n" % (module, len(names)))
        for ea, name, ordinal in names:
            if pattern is None and len(names) > 60:
                continue
            if pattern is None or pattern.search(name or ""):
                fh.write("   %08X %s %s\n" % (ea, name, ordinal))
idapro.close_database(False)
