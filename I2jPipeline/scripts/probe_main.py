# Probe why Hex-Rays returns None for main (HD @ 0x488e1c; resolved by name). Writes findings to a file.
import ida_auto
import ida_funcs
import ida_hexrays
import ida_idaapi
import idautils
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

f = ida_funcs.get_func(EA)
out.write("func range: %#x..%#x flags=%#x\n" % (f.start_ea, f.end_ea, f.flags))

# functions overlapping the range?
for ea in idautils.Functions(f.start_ea, f.end_ea):
    out.write("function in range: %#x %s\n" % (ea, idc.get_func_name(ea)))

hf = ida_hexrays.hexrays_failure_t()
cf = None
err = None
try:
    cf = ida_hexrays.decompile(EA, hf)
except Exception as e:
    err = repr(e)
out.write("decompile: cf=%s err=%s hf.code=%s hf.str=%r\n" % (
    bool(cf), err, getattr(hf, "code", "?"), getattr(hf, "str", "?")))

if cf is None:
    # retry via decompile_func for a different error path
    hf2 = ida_hexrays.hexrays_failure_t()
    try:
        cf2 = ida_hexrays.decompile_func(f.start_ea, hf2)
        out.write("decompile_func: cf=%s hf.code=%s hf.str=%r\n" % (
            bool(cf2), getattr(hf2, "code", "?"), getattr(hf2, "str", "?")))
        if cf2:
            with open(os.path.join(i2jpaths.raw_dir(_NS.build), "_main_retry.c"), "w", encoding="utf-8") as g:
                g.write(str(cf2))
            out.write("wrote _main_retry.c\n")
    except Exception as e:
        out.write("decompile_func raised: %r\n" % e)
else:
    with open(os.path.join(i2jpaths.raw_dir(_NS.build), "_main_retry.c"), "w", encoding="utf-8") as g:
        g.write(str(cf))
    out.write("wrote _main_retry.c\n")

out.close()
idc.qexit(0)
