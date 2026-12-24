"""Export projection tables and PDB type layouts from the workspace vizGeo DB."""
import ida_auto, ida_bytes, ida_pro, ida_typeinf, idc
ida_auto.auto_wait()
with open(idc.ARGV[1], 'w', encoding='utf-8') as out:
    for name in ('vizGeoGTiffInterface', 'GTIFDefn'):
        t = ida_typeinf.tinfo_t()
        if t.get_named_type(None, name):
            members = ida_typeinf.udt_type_data_t()
            t.get_udt_details(members)
            out.write('%s size=%s\n' % (name, t.get_size()))
            for m in members:
                out.write('  %d %s %s\n' % (m.offset // 8, m.name, m.type))
    # PDB tables are arrays of pointers to the original PROJ text definitions.
    for name, address, size in [('ellipsoids', 0x100ac0d8, 0x510), ('units', 0x100ad200, 0x160)]:
        out.write('\n%s\n' % name)
        for offset in range(0, size, 4):
            p = ida_bytes.get_dword(address + offset)
            out.write('%08x -> %08x %r\n' % (address + offset, p, idc.get_strlit_contents(p)))
ida_pro.qexit(0)
