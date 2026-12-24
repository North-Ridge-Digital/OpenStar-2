"""Batch queries against a COPY of the viz.exe IDA database (idalib), one open for many queries.

usage: python -I ida_batch.py <db.i64> <out.txt> <query> [<query> ...]
queries: dec:ADDR (Hex-Rays), asm:ADDR (disassembly of the function), xref:ADDR (callers), vt:NAME (vtable slots of the class whose ??_7 name contains NAME),
         bytes:ADDR:N (hex dump), sym:NAME:N (address of NAME and N doubles), dbl:ADDR / flt:ADDR (read a double / float constant)
"""
import struct
import sys

import idapro

idapro.enable_console_messages(False)
db, out = sys.argv[1], sys.argv[2]
if idapro.open_database(db, run_auto_analysis=False) != 0:
    print("open failed")
    sys.exit(1)
import ida_bytes, ida_funcs, ida_hexrays, ida_name, idautils, idc

ida_hexrays.init_hexrays_plugin()
with open(out, "w", encoding="utf-8") as f:
    for q in sys.argv[3:]:
        kind, _, a = q.partition(":")
        if kind == "dec":
            ea = int(a, 16)
            start = ida_funcs.get_func_start(ea) if hasattr(ida_funcs, "get_func_start") else None
            fn = ida_funcs.get_func(ea)
            if not fn:
                f.write("// no function at %08X\n\n" % ea); continue
            try:
                f.write("// %s @ %08X\n%s\n\n" % (ida_name.get_name(fn.start_ea), fn.start_ea, ida_hexrays.decompile(fn.start_ea)))
            except Exception as e:
                f.write("// %08X decompile failed %s\n\n" % (ea, e))
        elif kind == "asm":
            ea = int(a, 16)
            fn = ida_funcs.get_func(ea)
            f.write("// asm %s @ %08X\n" % (ida_name.get_name(fn.start_ea), fn.start_ea))
            for x in idautils.FuncItems(fn.start_ea):
                f.write("%08X  %s\n" % (x, idc.generate_disasm_line(x, 0)))
            f.write("\n")
        elif kind == "xref":
            ea = int(a, 16)
            f.write("// xrefs to %08X (%s)\n" % (ea, ida_name.get_name(ea)))
            for x in idautils.XrefsTo(ea):
                fn = ida_funcs.get_func(x.frm)
                f.write("  %08X in %s\n" % (x.frm, ida_name.get_name(fn.start_ea) if fn else "?"))
            f.write("\n")
        elif kind == "vt":
            for ea, nm in idautils.Names():
                if nm.startswith("??_7") and a in nm:
                    f.write("vtable %s @ %08X\n" % (nm, ea))
                    for i in range(64):
                        t = ida_bytes.get_dword(ea + 4 * i)
                        if not ida_funcs.get_func(t):
                            if i > 0: break
                            continue
                        f.write("  [%2d] +%02X %08X %s\n" % (i, 4 * i, t, ida_name.get_name(t)))
            f.write("\n")
        elif kind == "bytes":
            ea, _, n = a.partition(":")
            ea = int(ea, 16)
            f.write("bytes %08X: %s\n" % (ea, ida_bytes.get_bytes(ea, int(n)).hex()))
        elif kind == "sym":  # sym:NAME[:N] address of a name and the next N doubles
            nm, _, n = a.partition(":")
            ea = ida_name.get_name_ea(0, nm)
            f.write("sym %s @ %08X\n" % (nm, ea))
            for i in range(int(n or 0)):
                f.write("  [%d] %r\n" % (i, struct.unpack("<d", ida_bytes.get_bytes(ea + 8 * i, 8))[0]))
        elif kind == "strtab":  # strtab:ADDR:N the N string pointers at ADDR (index, text)
            ea, _, n = a.partition(":")
            ea = int(ea, 16)
            for i in range(int(n)):
                p = ida_bytes.get_dword(ea + 4 * i)
                s = ida_bytes.get_strlit_contents(p, -1, 0) if p else None
                f.write("[%d] %08X %s\n" % (i, p, s.decode("latin-1") if s else ""))
        elif kind == "find":  # find:SUBSTR names containing the text (address, name)
            for ea, nm in idautils.Names():
                if a in nm:
                    f.write("%08X %s\n" % (ea, nm))
        elif kind == "dbl":
            f.write("dbl %s = %r\n" % (a, struct.unpack("<d", ida_bytes.get_bytes(int(a, 16), 8))[0]))
        elif kind == "flt":
            f.write("flt %s = %r\n" % (a, struct.unpack("<f", ida_bytes.get_bytes(int(a, 16), 4))[0]))
idapro.close_database(False)
