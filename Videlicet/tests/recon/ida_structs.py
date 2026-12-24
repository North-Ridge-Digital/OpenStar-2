# Prints PDB-typed structs of a plugin: python ida_structs.py <plugin.evp> <out.txt> <TypeName> [...]
import sys
import idapro
idapro.enable_console_messages(False)
rc = idapro.open_database(sys.argv[1], run_auto_analysis=False)
import ida_typeinf
out = open(sys.argv[2], "w")
til = ida_typeinf.get_idati()
for name in sys.argv[3:]:
    tif = ida_typeinf.tinfo_t()
    if not tif.get_named_type(til, name):
        out.write("// %s: not found\n" % name)
        continue
    udt = ida_typeinf.udt_type_data_t()
    if not tif.get_udt_details(udt):
        out.write("// %s: no udt (%s)\n" % (name, tif.dstr()))
        continue
    out.write("struct %s size=%d\n" % (name, tif.get_size()))
    for m in udt:
        out.write("  +%04X %s : %s\n" % (m.offset // 8, m.name, m.type.dstr()))
idapro.close_database(False)
