# IDA (9.x) headless: prepare the tsii.x database.
#  1. create the functions IDA's auto-analysis missed (main at 0x10008204 and the small
#     gaps between functions that start with a stack-frame prologue);
#  2. if a names file is given, apply "0xADDR mangled_or_plain_name" lines (lines starting
#     with '#' ignored) so the next Hex-Rays export carries the recovered names.
#
# Run: idat -A -L<log> -S"ida_tsii_apply.py [names.txt]" <db.i64>
import ida_auto, ida_funcs, ida_bytes, ida_name, ida_pro, ida_segment, idautils, idc

EXTRA = [0x10008204, 0x1003f824, 0x1003fd1c]   # main (from the __libc_start_main start_addresses block) and two unreferenced optimised leaf functions


def gaps():
    s = ida_segment.get_segm_by_name(".text")
    prev = s.start_ea
    out = []
    for ea in idautils.Functions(s.start_ea, s.end_ea):
        f = ida_funcs.get_func(ea)
        if ea > prev + 4:
            out.append(prev)
        prev = max(prev, f.end_ea)
    return out


def main():
    ida_auto.auto_wait()
    made = 0
    for ea in EXTRA:
        if not ida_funcs.get_func(ea):
            ida_bytes.del_items(ea, 0, 4)
            idc.create_insn(ea)
            made += bool(ida_funcs.add_func(ea))
    ida_auto.auto_wait()
    for _ in range(3):
        for ea in gaps():
            w = ida_bytes.get_dword(ea)
            if (w >> 16) == 0x9421:          # stwu r1,-N(r1)
                idc.create_insn(ea)
                made += bool(ida_funcs.add_func(ea))
        ida_auto.auto_wait()
    print("[tsii_apply] created %d functions" % made)
    if len(idc.ARGV) > 1:
        n = 0
        for line in open(idc.ARGV[1], encoding="utf-8"):
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            a, name = line.split(None, 1)
            ea = int(a, 16)
            if not ida_funcs.get_func(ea):
                idc.create_insn(ea)
                ida_funcs.add_func(ea)
            if ida_name.set_name(ea, name.split()[0], ida_name.SN_NOWARN | ida_name.SN_NOCHECK | ida_name.SN_FORCE):
                n += 1
        print("[tsii_apply] named %d" % n)
    ida_auto.auto_wait()


try:
    main()
finally:
    ida_pro.qexit(0)
