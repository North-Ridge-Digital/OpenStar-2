"""IDA batch evidence pass; not part of the C++ runtime.

Run with idat -A -S".../ida_datapool.py output.c" on a workspace DB.
"""
import ida_auto
import ida_hexrays
import ida_loader
import ida_pro
import idc
import idautils
import ida_bytes
import ida_funcs
import traceback

result = 1
try:
    ida_auto.auto_wait()
    if not ida_hexrays.init_hexrays_plugin():
        raise RuntimeError("Hex-Rays decompiler is unavailable for this database")
    addresses = [0x1000B880, 0x1000B9C0, 0x1000BAA0, 0x1000C200,
                 0x1000C410, 0x1000C4E0, 0x1000DBA0, 0x1000DC60,
                 0x10011060, 0x10011EC0, 0x10016CC0]
    if len(idc.ARGV)>4 and idc.ARGV[2]=="--named-pointer-functions":
        tables=[ea for ea,name in idautils.Names() if idc.ARGV[3] in name]
        if len(tables)!=1:
            raise RuntimeError(f"Expected one pointer table, found {tables}")
        addresses=[ida_bytes.get_dword(tables[0]+int(offset,0)) for offset in idc.ARGV[4:]]
    elif len(idc.ARGV)>3 and idc.ARGV[2]=="--named-functions":
        addresses=[ea for ea,name in idautils.Names()
                   if idc.ARGV[3] in name and ida_funcs.get_func(ea) is not None]
        if not addresses:
            raise RuntimeError("No matching functions")
    elif len(idc.ARGV)>2 and idc.ARGV[2]=="--handler-vtable":
        tables=[ea for ea,name in idautils.Names() if "IDataHandlerImpl" in name and name.startswith("??_7")]
        if len(tables)!=1:
            raise RuntimeError(f"Expected one handler vtable, found {tables}")
        addresses=[ida_bytes.get_dword(tables[0]+offset) for offset in (4,8,12)]
    elif len(idc.ARGV)>4 and idc.ARGV[2]=="--named-vtable":
        tables=[ea for ea,name in idautils.Names() if idc.ARGV[3] in name and name.startswith("??_7")]
        if len(tables)!=1:
            raise RuntimeError(f"Expected one matching vtable, found {tables}")
        addresses=[ida_bytes.get_dword(tables[0]+int(offset,0)) for offset in idc.ARGV[4:]]
    elif len(idc.ARGV)>2 and idc.ARGV[2] in ("--assembly", "--pointer-string"):
        addresses=[int(address,16) for address in idc.ARGV[3:]]
    elif len(idc.ARGV)>2:
        addresses=[int(address,16) for address in idc.ARGV[2:]]
    # Optional companion list lets a long initial analysis collect additional
    # explicitly selected functions without reopening/reanalysing the database.
    import os
    extra_addresses = idc.ARGV[1] + ".addresses"
    if os.path.isfile(extra_addresses):
        with open(extra_addresses, encoding="utf-8") as extra:
            addresses.extend(int(line.strip(), 16) for line in extra if line.strip())
    with open(idc.ARGV[1], "w", encoding="utf-8") as output:
        for address in addresses:
            if len(idc.ARGV)>2 and idc.ARGV[2]=="--pointer-string":
                pointer=ida_bytes.get_dword(address)
                output.write(f"{address:08x} -> {pointer:08x}: {idc.get_strlit_contents(pointer)!r}\n")
                output.write(f"raw bytes: {ida_bytes.get_bytes(pointer,16)!r}\n")
                continue
            output.write(f"// {idc.get_func_name(address)} @ {address:08x}\n")
            if len(idc.ARGV)>2 and idc.ARGV[2]=="--assembly":
                function=ida_funcs.get_func(address)
                if function is None:
                    raise RuntimeError(f"No function at {address:08x}")
                for ea in idautils.FuncItems(function.start_ea):
                    output.write(f"{ea:08x}: {idc.generate_disasm_line(ea, 0)}\n")
                continue
            function = ida_hexrays.decompile(address)
            if function is None:
                raise RuntimeError(f"Decompile failed at {address:08x}")
            output.write(str(function) + "\n\n")
    ida_loader.save_database(idc.get_idb_path(), 0)
    result = 0
except Exception:
    traceback.print_exc()
finally:
    ida_pro.qexit(result)
