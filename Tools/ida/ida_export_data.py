# Headless export of the named data items of a native PE image (globals from the PDB or
# exports): address, segment, name, IDA type, size, and the value decoded as a C string,
# a pointer to a C string, or raw bytes. Complements ida_export_pe.py, whose .c output has
# only functions, so reconstructions can cite string tables, defaults and vtables.
#
# Run on an existing database:
#   idat.exe -A -S"ida_export_data.py <out.json>" <db.i64>
import json, sys
import ida_auto, ida_bytes, ida_nalt, ida_name, ida_pro, ida_segment, ida_typeinf, idautils, idc


def cstr(ea, limit=65536):
    s = idc.get_strlit_contents(ea, -1, ida_nalt.STRTYPE_C)
    if s is None:
        return None
    try:
        return s.decode("latin-1")[:limit]
    except Exception:
        return None


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else idc.ARGV[1]
    ida_auto.auto_wait()
    items = []
    for ea, name in idautils.Names():
        if idc.get_func_attr(ea, idc.FUNCATTR_START) == ea:
            continue
        seg = ida_segment.getseg(ea)
        segname = ida_segment.get_segm_name(seg) if seg else ""
        if segname in (".text",) and not idc.is_data(idc.get_full_flags(ea)):
            continue
        size = ida_bytes.get_item_size(ea)
        t = ida_typeinf.tinfo_t()
        tname = str(t) if ida_nalt.get_tinfo(t, ea) else ""
        rec = {"ea": ea, "seg": segname, "name": name,
               "demangled": idc.demangle_name(name, idc.get_inf_attr(idc.INF_SHORT_DN)) or name,
               "type": tname, "size": size}
        s = cstr(ea)
        if s is not None and len(s) > 0 and idc.is_strlit(idc.get_full_flags(ea)):
            rec["string"] = s
        elif size == 4:
            p = ida_bytes.get_dword(ea)
            rec["dword"] = p
            ps = cstr(p) if ida_segment.getseg(p) else None
            if ps:
                rec["points_to_string"] = ps
        if "string" not in rec:
            n = min(size, 512)
            rec["bytes"] = ida_bytes.get_bytes(ea, n).hex() if n > 0 else ""
        items.append(rec)
    with open(out, "w", encoding="utf-8") as fh:
        json.dump({"input": ida_nalt.get_input_file_path(), "items": items}, fh, indent=1)
    print(f"[ida_export_data] {len(items)} items -> {out}")


try:
    main()
finally:
    ida_pro.qexit(0)
