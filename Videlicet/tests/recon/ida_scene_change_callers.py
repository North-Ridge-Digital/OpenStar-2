"""idalib helper: list the callers of OBJECTBASE::set_changed (5E1F90) / set_changed_local (601DD0) and decompile chosen
functions, to find which scene mutations bump the scene change counter that RENDER_TEXTURE::do_redraw (63CA60) compares
for ON_CHANGE dynamic images (docs/DYNAMIC_IMAGE_STORAGE.md).

usage: python ida_scene_change_callers.py <copy-of-viz.i64> [--find SUBSTR ...] [--xrefs ADDR ...] [--decompile ADDR ...]
Always run on a COPY of the database (opening one writes to it).
"""
import sys

import idapro  # noqa: E402  (must be the first idalib import)
import ida_funcs
import ida_hexrays
import ida_name
import idautils
import idc


def main():
    db = sys.argv[1]
    idapro.open_database(db, run_auto_analysis=False)
    mode = None
    for arg in sys.argv[2:]:
        if arg in ("--xrefs", "--decompile", "--find"):
            mode = arg
            continue
        if mode == "--find":
            for ea, name in idautils.Names():
                if arg in name:
                    print(f"{ea:X} {name}")
            continue
        ea = int(arg, 16)
        if mode == "--xrefs":
            callers = {}
            for x in idautils.XrefsTo(ea):
                f = ida_funcs.get_func(x.frm)
                if f:
                    callers.setdefault(f.start_ea, []).append(x.frm)
            print(f"== callers of {ea:X} ({ida_name.get_name(ea)}): {len(callers)} functions")
            for start, sites in sorted(callers.items()):
                print(f"  {start:X} {ida_name.get_name(start)} sites={len(sites)}")
        elif mode == "--decompile":
            f = ida_funcs.get_func(ea)
            print(f"== {ea:X} {ida_name.get_name(ea)}")
            try:
                print(str(ida_hexrays.decompile(f)))
            except Exception as e:  # noqa: BLE001
                print("decompile failed:", e)
    idapro.close_database(save=False)


main()
