import idapro, sys
idapro.open_database(r"build\recon\azul\viz-copy.i64", run_auto_analysis=False)
import ida_hexrays, idc, idautils, ida_funcs
for ea in (0x465250, 0x463280):
    f=ida_funcs.get_func(ea)
    print("=====",hex(ea),idc.get_func_name(ea))
    try: print(str(ida_hexrays.decompile(f))[:3800])
    except Exception as e: print("ERR",e)
idapro.close_database(save=False)
