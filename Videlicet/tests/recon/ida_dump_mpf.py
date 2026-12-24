"""Dumps the evFile type table `mpf` (20 byte entries: three magic dwords, a reserved dword, a name pointer) of viz.exe.
usage: python -I ida_dump_mpf.py <db.i64> <out.txt> [count]"""
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
count = int(sys.argv[3]) if len(sys.argv) > 3 else 16
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes, idc

base = 0x00B2D020
with open(out, "w", encoding="utf-8") as fh:
    for i in range(count):
        e = base + 20 * i
        d = [ida_bytes.get_dword(e + 4 * k) for k in range(5)]
        s = idc.get_strlit_contents(d[4], -1, 0) if d[4] else None
        fh.write("%2d %08X: %08X %08X %08X %08X name=%08X %r\n" % (i, e, d[0], d[1], d[2], d[3], d[4], s.decode("latin1") if s else None))
idapro.close_database(False)
