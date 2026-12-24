# IDA/IDAPython/Hex-Rays smoke test. Run: idat.exe -A -S<this> any_small_binary
import sys
import idaapi
import ida_ida
import ida_hexrays
import idc
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

out = open(i2jpaths.repo(".ida", "smoke_test_result.txt"), "w")
try:
    out.write("python_version=%s\n" % sys.version)
    out.write("ida_kernel_version=%s\n" % idaapi.get_kernel_version())
    out.write("idapython_version=%s\n" % (getattr(idaapi, 'IDAPYTHON_VERSION', 'unknown'),))
    ok = ida_hexrays.init_hexrays_plugin()
    out.write("hexrays_available=%s\n" % bool(ok))
    if ok:
        out.write("hexrays_version=%s\n" % ida_hexrays.get_hexrays_version())
    out.write("SMOKE_TEST_PASS\n")
except Exception as e:
    out.write("SMOKE_TEST_FAIL: %r\n" % e)
finally:
    out.close()
    idc.qexit(0)
