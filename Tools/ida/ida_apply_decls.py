# Apply C function prototypes from a header (one declaration per line, struct prelude allowed)
# to the imported functions of the open database, then optionally run another script
# (normally ida_export_pe.py) so Hex-Rays output uses the real argument types (floats, pointers).
# Useful when imports come from an EXE whose prototypes IDA cannot know (viz.exe plugin API).
#
# Run: idat.exe -A -S"ida_apply_decls.py <header.h> [<next-script.py> <next args...>]" <db.i64>
import os, sys
import ida_auto, ida_hexrays, ida_nalt, ida_typeinf, idc, ida_pro


def import_eas():
    res = {}
    for i in range(ida_nalt.get_import_module_qty()):
        def cb(ea, name, ordinal):
            if name:
                res[name] = ea
            return True
        ida_nalt.enum_import_names(i, cb)
    return res


def main():
    hdr = idc.ARGV[1]
    ida_auto.auto_wait()
    til = ida_typeinf.get_idati()
    lines = open(hdr, encoding="latin-1").read().splitlines()
    prelude = "\n".join(l for l in lines if l.startswith(("struct ", "typedef ")))
    ida_typeinf.parse_decls(til, prelude, None, ida_typeinf.HTI_DCL)
    imps = import_eas()
    applied = failed = 0
    for l in lines:
        if l.startswith(("struct ", "typedef ")) or not l.strip():
            continue
        tif = ida_typeinf.tinfo_t()
        name = ida_typeinf.parse_decl(tif, til, l, ida_typeinf.PT_SIL)
        if not name:
            failed += 1
            continue
        for cand in (name, name.lstrip("_"), "_" + name):
            if cand in imps:
                if ida_typeinf.apply_tinfo(imps[cand], tif, ida_typeinf.TINFO_DEFINITE):
                    applied += 1
                break
    print(f"[ida_apply_decls] applied {applied} prototypes to imports ({failed} declarations not parsed)")
    ida_auto.auto_wait()
    if len(idc.ARGV) > 2:
        nxt = idc.ARGV[2]
        sys.argv = [nxt] + idc.ARGV[3:]
        idc.ARGV = sys.argv
        with open(nxt, encoding="utf-8") as fh:
            exec(compile(fh.read(), nxt, "exec"), {"__name__": "__main__", "__file__": nxt})
    else:
        ida_pro.qexit(0)


main()
