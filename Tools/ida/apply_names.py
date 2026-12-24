# IDAPython (headless): apply names from match_symbols.py output to the open database, then save.
# Run: idat.exe -A -S"apply_names.py <matches.json>" <db.i64>
# Names that collide are suffixed; existing user names are kept. A repeatable comment records
# the source build address so every carried name stays traceable.
import json
import ida_auto, ida_name, ida_pro, idc

try:
    ida_auto.auto_wait()
    matches = json.load(open(idc.ARGV[1]))
    applied = 0
    for m in matches:
        ea = m["target"]
        cur = ida_name.get_name(ea)
        if cur and not cur.startswith("sub_"):
            continue
        if ida_name.set_name(ea, m["name"], ida_name.SN_NOWARN | ida_name.SN_NOCHECK | ida_name.SN_FORCE):
            applied += 1
        idc.set_func_cmt(ea, f"name from PC build {m['source']:#x} (match level {m['level']})", 1)
    print(f"[apply_names] applied {applied} of {len(matches)}")
    idc.save_database(idc.get_idb_path(), 0)
finally:
    ida_pro.qexit(0)
