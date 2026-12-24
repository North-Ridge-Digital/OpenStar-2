"""Dumps an array of {char *name, void *value} pairs (8 bytes) of viz.exe, e.g. the cfgSections table (name, reader member pointer).
usage: python -I ida_dump_pairs.py <db.i64> <out.txt> <hex address> [count]"""
import sys

import idapro

idapro.enable_console_messages(False)
db, out, where = sys.argv[1], sys.argv[2], sys.argv[3]
count = int(sys.argv[4]) if len(sys.argv) > 4 else 40
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes, ida_name, idc

ea = int(where, 16)
with open(out, "w", encoding="utf-8") as fh:
    for i in range(count):
        a = ea + 8 * i
        name_ptr = ida_bytes.get_dword(a)
        val = ida_bytes.get_dword(a + 4)
        s = idc.get_strlit_contents(name_ptr, -1, 0) if name_ptr else None
        fh.write("%2d %08X: name=%08X %r value=%08X %s\n" % (i, a, name_ptr, s.decode("latin1") if s else None, val, ida_name.get_name(val)))
idapro.close_database(False)
