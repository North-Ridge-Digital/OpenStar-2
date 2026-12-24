"""Finds exact string literals of viz.exe (also those shorter than the five characters idautils.Strings() lists) and the functions that reference them.

usage: python -I ida_find_literal.py <db.i64> <out.txt> <literal> [<literal> ...]    (opened without auto analysis; use a COPY)
A literal counts when the byte before it is a NUL (the start of a string) and it is NUL terminated."""
import sys

import idapro

idapro.enable_console_messages(False)
if idapro.open_database(sys.argv[1], run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes, ida_funcs, ida_name, ida_segment, idautils

with open(sys.argv[2], "w", encoding="utf-8") as out:
    for lit in sys.argv[3:]:
        pat = b"\x00" + lit.encode() + b"\x00"
        seg = ida_segment.get_first_seg()
        while seg:
            data = ida_bytes.get_bytes(seg.start_ea, seg.end_ea - seg.start_ea) or b""
            at = data.find(pat)
            while at != -1:
                ea = seg.start_ea + at + 1
                refs = list(idautils.XrefsTo(ea))
                out.write("literal %r at %08X (%s), %d refs\n" % (lit, ea, ida_segment.get_segm_name(seg), len(refs)))
                for x in refs:
                    fn = ida_funcs.get_func(x.frm)
                    out.write("   %08X in %s @ %08X\n" % (x.frm, ida_name.get_name(fn.start_ea) if fn else "?", fn.start_ea if fn else 0))
                at = data.find(pat, at + 1)
            seg = ida_segment.get_next_seg(seg.start_ea)
idapro.close_database(False)
