# Run: idat -A -S"<repo>\scripts\probe_main3.py --build hd|jr" <db.i64>
# Probe v3: try clearing FUNC_FUZZY_SP / FUNC_NORET on main and re-decompile.
import ida_auto
import ida_funcs
import ida_hexrays
import idc
import ida_name
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402
_NS, _ = i2jpaths.common_args(i2jpaths.ida_argv())

ida_auto.auto_wait()
out = open(os.path.join(i2jpaths.meta_dir(_NS.build), "probe_main.txt"), "w")
EA = ida_name.get_name_ea(idc.BADADDR, "main")  # HD: 0x488e1c


def try_decompile(tag):
    hf = ida_hexrays.hexrays_failure_t()
    ida_hexrays.mark_cfunc_dirty(EA)
    cf = ida_hexrays.decompile(EA, hf)
    out.write("%s: cf=%s code=%s desc=%r\n" % (
        tag, bool(cf), getattr(hf, "code", "?"), hf.desc() if not cf else ""))
    return cf


f = ida_funcs.get_func(EA)
f.flags &= ~0x0010  # FUNC_FUZZY_SP
ida_funcs.update_func(f)
cf = try_decompile("fuzzy_sp cleared")

if cf is None:
    f = ida_funcs.get_func(EA)
    f.flags &= ~0x0001  # FUNC_NORET
    ida_funcs.update_func(f)
    cf = try_decompile("fuzzy_sp+noret cleared")

if cf is None:
    f = ida_funcs.get_func(EA)
    f.flags |= 0x0001 | 0x0010
    ida_funcs.update_func(f)
    out.write("flags restored\n")
else:
    with open(os.path.join(i2jpaths.raw_dir(_NS.build), "_main_retry.c"), "w", encoding="utf-8") as g:
        g.write("/* FUNCTION : main @ 0x%08x -- recovered after clearing FUNC_FUZZY_SP/FUNC_NORET\n"
                " * SOURCE : ../I2jPipeline/I2JPipeline.c:4218 (CU ../I2jPipeline/I2JPipeline.c)\n"
                " * STATUS : ok (hexrays, flag workaround) */\n" % EA)
        g.write(str(cf))
    out.write("wrote _main_retry.c (%d bytes)\n" % len(str(cf)))

out.close()
idc.qexit(0)
