import ida_auto, ida_pro, ida_hexrays, ida_funcs, ida_name, idc
ida_auto.auto_wait()
ida_hexrays.init_hexrays_plugin()
with open(idc.ARGV[1], "w", encoding="utf-8") as f:
    for a in idc.ARGV[2:]:
        ea = int(a, 16)
        fn = ida_funcs.get_func(ea)
        if not fn:
            f.write(f"// no function at {ea:08X}\n\n"); continue
        name = ida_name.get_name(fn.start_ea)
        try:
            f.write(f"// {name} @ {fn.start_ea:08X}\n{ida_hexrays.decompile(fn.start_ea)}\n\n")
        except Exception as e:
            f.write(f"// {name} @ {fn.start_ea:08X} decompile failed: {e}\n\n")
ida_pro.qexit(0)
