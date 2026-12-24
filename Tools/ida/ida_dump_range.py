# Headless IDAPython: dump disassembly of address ranges, plus raw data ranges and strings.
# Usage: idat.exe -A -S"ida_dump_range.py <outfile> code:START-END ... data:START-END ... strings" db.i64
import idc, idaapi, idautils, ida_bytes, ida_funcs, ida_auto, ida_pro, ida_lines, ida_nalt
ida_auto.auto_wait()
args = idc.ARGV[1:]
out = open(args[0], "w", encoding="utf-8")
for a in args[1:]:
    if a.startswith("code:"):
        s, e = [int(x, 16) for x in a[5:].split("-")]
        ea = s
        while ea < e and ea != idaapi.BADADDR:
            f = ida_funcs.get_func(ea)
            if f and f.start_ea == ea:
                out.write("\n;---------------- %s @ %08X\n" % (idc.get_func_name(ea), ea))
            out.write("%08X  %s\n" % (ea, ida_lines.tag_remove(idc.generate_disasm_line(ea, 0) or "")))
            n = idc.next_head(ea, e)
            if n == idaapi.BADADDR: break
            ea = n
    elif a.startswith("data:"):
        s, e = [int(x, 16) for x in a[5:].split("-")]
        out.write("\n;DATA %08X-%08X\n" % (s, e))
        b = ida_bytes.get_bytes(s, e - s)
        for i in range(0, len(b), 16):
            out.write("%08X  %s\n" % (s + i, b[i:i+16].hex(" ")))
    elif a == "strings":
        out.write("\n;STRINGS\n")
        for st in idautils.Strings():
            out.write("%08X  %r\n" % (st.ea, str(st)))
    elif a == "segments":
        for sg in idautils.Segments():
            out.write("SEG %s %08X-%08X\n" % (idc.get_segm_name(sg), sg, idc.get_segm_end(sg)))
out.close()
ida_pro.qexit(0)
