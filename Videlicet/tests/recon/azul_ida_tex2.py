import idapro, sys
idapro.open_database(r"build\recon\azul\viz-copy.i64", run_auto_analysis=False)
import ida_hexrays, idc, idautils, ida_funcs, ida_name
names=[n for a,n in idautils.Names() if "calculate_matrix@TEXTURE" in n or "Set_map_pos" in n or "set_map_pos" in n.lower()]
print(names[:10])
for n in names[:3]:
    ea=ida_name.get_name_ea(0,n)
    f=ida_funcs.get_func(ea)
    print("=====",n,hex(ea))
    try: print(str(ida_hexrays.decompile(f))[:3500])
    except Exception as e: print("ERR",e)
idapro.close_database(save=False)
