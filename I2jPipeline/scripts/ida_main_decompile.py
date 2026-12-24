# Run: idat -A -S"<repo>\scripts\ida_main_decompile.py --build hd|jr" <copy of db.i64>
#
# Hex-Rays failed on main (error -12 "call analysis failed", COV-G1) because
# IDA's stack-pointer analysis records a bogus +364 (0x16C) delta after the
# cdecl call to g_malloc0 near the top of main (HD 0x488e9d): from there on
# the frame is believed to be 0x10 deep, so the 8 stack arguments of
# TwcVizGstClient_PipelineInit (HD 0x489059) do not fit.  The fix is the
# normal one for MinGW code: every call to a cdecl callee leaves ESP unchanged
# (GCC addresses outgoing args with mov [esp+N]), every call to a stdcall
# "_X@N" import pops N.  This script sets those user stack points in main
# only.  It also applies the GLib 2.32 / GStreamer 1.0.7 prototypes of the
# library functions main calls, and the real return types of the twc_*_new
# constructors (IDA had them all as "TwcBarAvBin *()"), from
# scripts/ida_main_protos.h (extracted from the SDK headers, see make_sdk.sh).
# Without them Hex-Rays drops arguments (gst_pad_link with one argument,
# gst_object_unref with two).  Then it decompiles and writes
# decomp_raw/<build>/_main_hexrays.c (untouched Hex-Rays text).
# Run it on a COPY of the database (it adds user stack points).
import ida_auto
import ida_hexrays
import ida_funcs
import ida_name
import idautils
import idc
import os
import re
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402
_NS, _ = i2jpaths.common_args(i2jpaths.ida_argv())

ida_auto.auto_wait()
EA = ida_name.get_name_ea(idc.BADADDR, "main")
f = ida_funcs.get_func(EA)
fixed = []
for h in list(idautils.FuncItems(EA)):
    if idc.print_insn_mnem(h) != "call":
        continue
    nxt = idc.next_head(h, f.end_ea)
    d = idc.get_sp_delta(nxt)
    m = re.search(r"@(\d+)$", idc.print_operand(h, 0))
    want = int(m.group(1)) if m else 0
    if d != want:
        fixed.append((h, idc.print_operand(h, 0), d, want))
        idc.add_user_stkpnt(nxt, want)
applied = 0
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "ida_main_protos.h")):
    line = line.strip()
    m = re.search(r"\b(\w+)\s*\(", line)
    if not m or line.startswith("//"):
        continue
    n = m.group(1)
    for cand in ("_" + n, n, "__imp__" + n):
        ea = ida_name.get_name_ea(idc.BADADDR, cand)
        if ea == idc.BADADDR:
            continue
        decl = re.sub(r"\b%s\s*\(" % n, ("(*%s)(" if cand.startswith("__imp__") else "%s(") % cand, line, 1)
        if idc.SetType(ea, decl):
            applied += 1
ida_auto.auto_wait()
ida_hexrays.init_hexrays_plugin()
hf = ida_hexrays.hexrays_failure_t()
ida_hexrays.mark_cfunc_dirty(EA)
cf = ida_hexrays.decompile(EA, hf)
raw = i2jpaths.raw_dir(_NS.build)
with open(os.path.join(raw, "_main_hexrays.c"), "w", encoding="utf-8") as g:
    g.write("/* main @ 0x%08x .. 0x%08x -- Hex-Rays 9.4, %s build\n" % (EA, f.end_ea, _NS.build))
    g.write(" * SOURCE: ../I2jPipeline/I2JPipeline.c:4218\n")
    g.write(" * Produced by scripts/ida_main_decompile.py after correcting the IDA stack\n")
    g.write(" * points below (cdecl call -> delta 0, stdcall _X@N -> N):\n")
    for h, n, d, w in fixed:
        g.write(" *   after call at 0x%x %s: IDA delta %s -> %d\n" % (h, n, d, w))
    g.write(" * %d library/constructor prototypes applied from scripts/ida_main_protos.h\n" % applied)
    if cf:
        g.write(" * STATUS: ok.  Untouched output; never edited. */\n")
        g.write(str(cf))
    else:
        g.write(" * STATUS: FAILED code=%d %s at 0x%x */\n" % (hf.code, hf.desc(), hf.errea))
idc.qexit(0)
