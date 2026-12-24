# Probe v2: identify hexrays failure code -12 and try recovery routes for main.
import ida_auto
import ida_funcs
import ida_hexrays
import idaapi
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

# 1) name the error code
try:
    names = [n for n in dir(ida_hexrays) if n.startswith("MERR")]
    out.write("MERR constants: %s\n" % {n: getattr(ida_hexrays, n) for n in names})
except Exception as e:
    out.write("MERR scan err: %r\n" % e)

hf = ida_hexrays.hexrays_failure_t()
cf = ida_hexrays.decompile(EA, hf)
try:
    out.write("hf.desc() = %r\n" % hf.desc())
except Exception as e:
    out.write("hf.desc err: %r\n" % e)

# 2) function flags decode
f = ida_funcs.get_func(EA)
out.write("func flags = %#x  (noret=%s fuzzy_sp=%s)\n" % (
    f.flags, bool(f.flags & 0x0001), bool(f.flags & 0x0010)))

# 3) retry after dirty + reanalyze
try:
    ida_hexrays.mark_cfunc_dirty(EA)
    ida_funcs.reanalyze_function(f)
    ida_auto.auto_wait()
    hf2 = ida_hexrays.hexrays_failure_t()
    cf2 = ida_hexrays.decompile(EA, hf2)
    out.write("retry: cf=%s code=%s desc=%r\n" % (
        bool(cf2), getattr(hf2, "code", "?"), hf2.desc() if not cf2 else ""))
    if cf2:
        with open(os.path.join(i2jpaths.raw_dir(_NS.build), "_main_retry.c"), "w", encoding="utf-8") as g:
            g.write(str(cf2))
        out.write("wrote _main_retry.c\n")
except Exception as e:
    out.write("retry raised: %r\n" % e)

out.close()
idc.qexit(0)
