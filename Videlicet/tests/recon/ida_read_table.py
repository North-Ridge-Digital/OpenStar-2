"""Prints a table of string pointers (an array of `char *`) of viz.exe: python -I ida_read_table.py <db.i64> <out.txt> <symbol or hex address> [count]

Used for the `ON[]` object type name table the command handlers answer OBJECT_TYPE GET from."""
import sys

import idapro

idapro.enable_console_messages(False)
db, out, where = sys.argv[1], sys.argv[2], sys.argv[3]
count = int(sys.argv[4]) if len(sys.argv) > 4 else 40
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes, ida_name, idc

ea = int(where, 16) if all(c in "0123456789abcdefABCDEF" for c in where) and len(where) >= 6 else ida_name.get_name_ea(0, where)
with open(out, "w", encoding="utf-8") as fh:
    fh.write("table at %08X (%s)\n" % (ea, ida_name.get_name(ea)))
    for i in range(count):
        ptr = ida_bytes.get_dword(ea + 4 * i)
        s = idc.get_strlit_contents(ptr, -1, 0) if ptr else None
        fh.write("%2d %08X %r\n" % (i, ptr, s.decode("latin1") if s else None))
idapro.close_database(False)
