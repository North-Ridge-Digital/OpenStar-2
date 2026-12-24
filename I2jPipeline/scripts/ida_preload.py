# IDA pre-load pass: open I2JPipeline.exe (DWARF auto-import), wait for analysis,
# record stats, let idat auto-save the database to the -o path.
#
# Run (database outside the repo, e.g. G:\OS2-stage\ida\i2jpipeline-<build>\):
#   idat -A -c -o<stage>\i2jpipeline-<build>.i64 -S"<repo>\scripts\ida_preload.py --build <build>" <binary>
# Writes .ida/<build>/ida_preload_stats.json in the repo.
import json
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402
import ida_auto
import idaapi
import ida_nalt
import ida_name
import idautils
import ida_typeinf
import idc

ida_auto.auto_wait()

stats = {}
try:
    stats["ida_kernel_version"] = idaapi.get_kernel_version()
except Exception:
    pass
try:
    stats["imagebase"] = hex(ida_nalt.get_imagebase())
except Exception:
    pass
try:
    stats["nfuncs"] = sum(1 for _ in idautils.Functions())
except Exception:
    pass
try:
    stats["til_ordinals"] = ida_typeinf.get_ordinal_count(ida_typeinf.get_idati())
except Exception as e:
    stats["til_ordinals"] = "err %r" % e
try:
    ok = idaapi.init_hexrays_plugin()
    stats["hexrays"] = bool(ok)
    if ok:
        stats["hexrays_version"] = idaapi.get_hexrays_version()
except Exception as e:
    stats["hexrays"] = "err %r" % e
try:
    names = [ida_name.get_name(ea) for ea in idautils.Functions()]
    probes = ["twc_ts_pgm_mgr_dump", "twc_dby_dec_class_init", "main",
              "twc_dby_dec_set_property", "twc_dby_dec_set_drc_mode"]
    stats["probe_hits"] = {p: any(p == n for n in names) for p in probes}
except Exception as e:
    stats["probe_hits"] = "err %r" % e

_ns, _ = i2jpaths.common_args(i2jpaths.ida_argv())
try:
    stats["input_file"] = ida_nalt.get_input_file_path()
    stats["input_sha256"] = ida_nalt.retrieve_input_file_sha256().hex()
except Exception:
    pass
os.makedirs(i2jpaths.meta_dir(_ns.build), exist_ok=True)
with open(os.path.join(i2jpaths.meta_dir(_ns.build), "ida_preload_stats.json"), "w") as f:
    json.dump(stats, f, indent=1)
idc.qexit(0)
