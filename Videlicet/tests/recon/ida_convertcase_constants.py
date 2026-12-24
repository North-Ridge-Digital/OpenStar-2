import ida_auto, ida_pro, ida_nalt, ida_bytes, idc
ida_auto.auto_wait()
with open(idc.ARGV[1], "w", encoding="utf-8") as out:
    out.write(f"Locale @ 1001A178: {idc.get_strlit_contents(0x1001A178)!r}\n")
    out.write(f"Locale raw bytes: {ida_bytes.get_bytes(0x1001A178, 16)!r}\n")
    out.write(f"utf8_readchar countbit @ 100251B8: {ida_bytes.get_bytes(0x100251B8, 8)!r}\n")
    for module in range(ida_nalt.get_import_module_qty()):
        name = ida_nalt.get_import_module_name(module)
        def visit(ea, symbol, ordinal):
            if symbol and any(part in symbol for part in ("toupper", "tolower", "setlocale")):
                out.write(f"{name} {ea:08x} {symbol}\n")
            return True
        ida_nalt.enum_import_names(module, visit)
ida_pro.qexit(0)
