# IDA 9.4 script: resolve the KMDF 1.9 function table of tsii_bus.sys and re-export Hex-Rays.
#
#   idat.exe -A -S"ida_annotate_wdf.py <out-stem> <wdk-c-root>" tsii_bus_typed.i64
#
# * Imports the real WDK ntddk.h + wdf.h types through IDA's clang parser.
# * The image carries the KMDF 1.9 stub (WDF_BIND_INFO at 0x21110: size 0x30, version 1.9.7600,
#   FuncCount 0x18C = 396, FuncTable -> 0x21200), so WdfFunctions is an in-image array:
#   slot i is at 0x21200 + 8*i. Names/indices come from wdffuncenum.h (append-only enum).
# * Each slot gets its PFN_WDFxxx type; each out-of-line header wrapper (this is a checked,
#   unoptimised build, so the FORCEINLINE wrappers were emitted as functions) is renamed to the
#   API and typed with the PFN signature minus the leading PWDF_DRIVER_GLOBALS.
# * Then runs Tools/ida/ida_export_pe.py on the annotated database.
import os, re, sys
import idc, idautils, ida_auto, ida_bytes, ida_funcs, ida_name, ida_typeinf, ida_srclang, ida_nalt

STEM = idc.ARGV[1]
WDK = idc.ARGV[2]
HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.path.dirname(os.path.abspath(idc.ARGV[0]))
BIND_INFO, FUNC_TABLE, NUM_FUNCS = 0x21110, 0x21200, 396
# KMDF/GS library stub (FxDriverEntry & co. from wdfdriverentry.lib): its table accesses
# (e.g. slot 0 / 201 in the unload path) are not TWC wrappers.
STUB_RANGE = (0x1C0B0, 0x1C510)

ida_auto.auto_wait()
log = open(STEM + ".annotate.log", "w", encoding="utf-8")

def say(*a):
    print(*a); print(*a, file=log); log.flush()

# ---- 1. types -------------------------------------------------------------------------
inc = [os.path.join(WDK, "Include", "10.0.26100.0", d) for d in ("km", "km/crt", "shared")]
inc.append(os.path.join(WDK, "Include", "wdf", "kmdf", "1.15"))
# specstrings.h & co. live in the SDK package extracted next to the WDK (Tools/build/fetch-wdk.sh)
SDK_SHARED = os.path.normpath(os.path.join(WDK, "..", "..", "microsoft.windows.sdk.cpp", "c", "Include",
                                           "10.0.26100.0", "shared"))
if os.path.isdir(SDK_SHARED):
    inc.append(SDK_SHARED)
argv = ("-target x86_64-pc-windows-msvc -x c -fms-extensions -fms-compatibility -w "
        "-D_AMD64_ -DAMD64 -D_WIN64 -DNTDDI_VERSION=0x06010000 -D_WIN32_WINNT=0x0601 "
        "-DKMDF_VERSION_MAJOR=1 -DKMDF_VERSION_MINOR=15 " + " ".join('-I"%s"' % p for p in inc))
ida_srclang.set_parser_argv("clang", argv)
nerr = ida_srclang.parse_decls_with_parser("clang", None, os.path.join(HERE, "wdf_types.h"), True)
say("clang parse errors:", nerr)

# ---- 2. function table -----------------------------------------------------------------
enum_src = open(os.path.join(WDK, "Include", "wdf", "kmdf", "1.15", "wdffuncenum.h")).read()
api = {int(i): n for n, i in re.findall(r"(\w+)TableIndex\s*=\s*(\d+)", enum_src)}

def set_name(ea, name):
    if not ida_name.set_name(ea, name, ida_name.SN_NOWARN | ida_name.SN_NOCHECK):
        ida_name.set_name(ea, name + "_%X" % ea, ida_name.SN_NOWARN | ida_name.SN_NOCHECK)

set_name(BIND_INFO, "WdfBindInfo")
set_name(FUNC_TABLE, "WdfFunctions")
set_name(0x21E88, "WdfDriverGlobals")
idc.SetType(0x21E88, "PWDF_DRIVER_GLOBALS WdfDriverGlobals;")
set_name(0x21E90, "WdfDriverObject")

def pfn_tinfo(name):
    t = ida_typeinf.tinfo_t()
    return t if t.get_named_type(None, "PFN_" + name.upper()) else None

wrappers = {}
for i in range(NUM_FUNCS):
    ea = FUNC_TABLE + 8 * i
    refs = [x.frm for x in idautils.XrefsTo(ea, 0)]
    if not refs:
        continue
    n = api[i]
    set_name(ea, "pfn" + n)
    t = pfn_tinfo(n)
    if t is not None:
        ida_typeinf.apply_tinfo(ea, t, ida_typeinf.TINFO_DEFINITE)
    for r in refs:
        f = ida_funcs.get_func(r)
        if f is not None and STUB_RANGE[0] <= f.start_ea < STUB_RANGE[1]:
            say("stub use of %s at %#x" % (n, r)); continue
        if f is None or f.end_ea - f.start_ea > 0x80:
            say("non-wrapper use of %s at %#x" % (n, r)); continue
        wrappers[f.start_ea] = n
    say("slot %3d %#x %-45s refs=%s type=%s" % (i, ea, n, ",".join("%#x" % r for r in refs), t is not None))

for fea, n in sorted(wrappers.items()):
    set_name(fea, n)
    t = pfn_tinfo(n)
    if t is None:
        continue
    pt = t.get_pointed_object()
    fd = ida_typeinf.func_type_data_t()
    if not pt.get_func_details(fd):
        continue
    nfd = ida_typeinf.func_type_data_t()
    nfd.rettype = fd.rettype
    nfd.cc = ida_typeinf.CM_CC_FASTCALL
    for k in range(1, fd.size()):
        nfd.push_back(fd[k])
    nt = ida_typeinf.tinfo_t()
    nt.create_func(nfd)
    ok = ida_typeinf.apply_tinfo(fea, nt, ida_typeinf.TINFO_DEFINITE)
    say("wrapper %#x %s typed=%s" % (fea, n, ok))

# ---- 3. extra names (from sym file next to this script, "addr name [type]") -----------------
extra = os.path.join(HERE, "ida_names.txt")
if os.path.exists(extra):
    for line in open(extra, encoding="utf-8"):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split(None, 2)
        ea = int(parts[0], 16)
        set_name(ea, parts[1])
        if len(parts) > 2:
            if not idc.SetType(ea, parts[2]):
                say("SetType failed %#x %s" % (ea, parts[2]))

ida_auto.auto_wait()
idc.save_database(idc.get_idb_path(), 0)
log.close()

# ---- 4. export ------------------------------------------------------------------------------
idc.ARGV = [idc.ARGV[0], STEM]
exec(compile(open(os.path.join(os.path.dirname(HERE), "..", "Tools", "ida", "ida_export_pe.py")).read(),
             "ida_export_pe.py", "exec"))
