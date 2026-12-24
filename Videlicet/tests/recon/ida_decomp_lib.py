# usage: python ida_decomp_lib.py <db.i64> <out.c> <addr-or-mangled-name-substring>...   (idalib; open a COPY of the database)
import sys
import idapro
idapro.open_database(sys.argv[1], run_auto_analysis=True)
import ida_hexrays, ida_funcs, ida_name, idautils
ida_hexrays.init_hexrays_plugin()
names = None
def resolve(a):
    global names
    try:
        return [int(a, 16)] if all(c in "0123456789abcdefABCDEF" for c in a) and len(a) >= 6 else _by_name(a)
    except ValueError:
        return _by_name(a)
def _by_name(a):
    global names
    if names is None:
        names = list(idautils.Names())
    return [ea for ea, n in names if a in n and ida_funcs.get_func(ea)]
with open(sys.argv[2], "w", encoding="utf-8") as f:
    for a in sys.argv[3:]:
        for ea in resolve(a):
            fn = ida_funcs.get_func(ea)
            if not fn:
                f.write(f"// no function at {ea:08X}\n\n"); continue
            try:
                f.write(f"// {ida_name.get_name(fn.start_ea)} @ {fn.start_ea:08X}\n{ida_hexrays.decompile(fn.start_ea)}\n\n")
            except Exception as e:
                f.write(f"// {fn.start_ea:08X} failed {e}\n\n")
idapro.close_database(save=False)
