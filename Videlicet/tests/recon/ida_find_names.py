"""List function names (with addresses) matching regexes, and optionally decompile them.

usage: python ida_find_names.py <db> <out> <regex> [<regex> ...] [--dec]
Open a COPY of the database; closes without saving.
"""
import re
import sys

import idapro

idapro.enable_console_messages(False)
args = sys.argv[1:]
dec = '--dec' in args
args = [a for a in args if a != '--dec']
db, out, patterns = args[0], args[1], [re.compile(p) for p in args[2:]]
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print('open failed')
    sys.exit(1)
import ida_funcs
import ida_hexrays
import ida_name
import idautils

ida_hexrays.init_hexrays_plugin()
with open(out, 'w', encoding='utf-8') as f:
    for ea in idautils.Functions():
        name = ida_name.get_name(ea)
        dname = ida_name.demangle_name(name, 0) or name
        if any(p.search(name) or p.search(dname) for p in patterns):
            f.write('%08X %s\n' % (ea, dname))
            if dec:
                try:
                    f.write('%s\n\n' % ida_hexrays.decompile(ea))
                except Exception as e:
                    f.write('// decompile failed %s\n\n' % e)
idapro.close_database(False)
