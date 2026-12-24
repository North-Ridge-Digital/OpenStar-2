"""Decompile a plugin's PLUGIN_EXEC_ACTION (the push-button handler) and its direct callees.

usage: python ida_exec_action.py <out.txt> <plugin.evp> [<plugin.evp> ...]
Each .evp must be a COPY (a PDB next to it gives names). Callees from the plugin's own code are decompiled
one level deep (library/CRT callees are listed by name only).
"""
import sys

import idapro

idapro.enable_console_messages(False)
out = open(sys.argv[1], 'w', encoding='utf-8')
for path in sys.argv[2:]:
    out.write('=' * 100 + '\n// %s\n' % path)
    out.flush()
    try:
        if idapro.open_database(path, run_auto_analysis=True) != 0:
            out.write('open failed\n')
            continue
        import ida_funcs
        import ida_hexrays
        import ida_name
        import idautils
        ida_hexrays.init_hexrays_plugin()
        targets = [ea for ea, n in idautils.Names() if n.lstrip('_').startswith('PLUGIN_EXEC_ACTION') and not n.endswith('SEH')]
        if not targets:
            out.write('no PLUGIN_EXEC_ACTION export\n')
        for ea in targets:
            fn = ida_funcs.get_func(ea)
            out.write('// PLUGIN_EXEC_ACTION @ %08X\n' % ea)
            try:
                text = str(ida_hexrays.decompile(ea))
            except Exception as e:
                out.write('decompile failed %s\n' % e)
                continue
            out.write(text + '\n')
            callees = []
            for head in idautils.FuncItems(fn.start_ea):
                for x in idautils.XrefsFrom(head, 0):
                    if x.type in (16, 17):  # call near / far
                        c = ida_funcs.get_func(x.to)
                        if c and c.start_ea not in callees and c.start_ea != fn.start_ea:
                            callees.append(c.start_ea)
            for c in callees[:14]:
                name = ida_name.demangle_name(ida_name.get_name(c), 0) or ida_name.get_name(c)
                out.write('\n// callee %08X %s\n' % (c, name))
                if name.startswith(('std::', 'boost::', '_')) or 'std::' in name:
                    continue
                try:
                    out.write(str(ida_hexrays.decompile(c)) + '\n')
                except Exception as e:
                    out.write('decompile failed %s\n' % e)
        idapro.close_database(False)
    except Exception as e:
        out.write('error %r\n' % (e,))
        try:
            idapro.close_database(False)
        except Exception:
            pass
    out.flush()
out.close()
