#!/usr/bin/env python3
"""Run every card-free comparison of original vs rebuilt binaries.

usage: python -I tests/run_card_free_tests.py --built <dir of tests/wrappers/build_mingw_verify.sh>
           --harness <dir of tests/native/build_tests.sh>
           [--hd-dir <HD I2JrPipeline dir>] [--jr-exe <Jr I2jPipeline.exe>]
           [--udp <original UdpMcTester.exe>]

Steps (each prints PASS/FAIL/SKIP):
  1. export tables of the four wrapper DLLs (names, ordinals, forwarder arity)
  2. TwcNielsenApi behaviour transcript, original vs rebuilt (api_harness nielsen)
  3. vendor library identification through the original DLLs
     (udc_query / enc_query / MFXInit(SOFTWARE)); recorded, not compared
  4. VITC <-> serial timecode conversions of HD and Jr I2JPipeline.exe vs
     src/TwcVitc.c (vitc_harness; addresses from .ida/<build>/cu_manifest.json,
     functions checked with capstone to be free of absolute address operands
     and calls outside themselves, so they can run from a relocated mapping)
  5. UdpMcTester / I2jPipelineUtil argument handling (tests/helpers)
Original binaries are only read and executed; nothing is written next to them.
"""
import argparse
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(REPO, "scripts"))
import i2jpaths  # noqa: E402

VITC_FUNCS = ["vitcToSerialTc", "vitcToNextValidSerialTc", "serialTcToVitc"]


def sh(cmd, **kw):
    p = subprocess.run(cmd, capture_output=True, timeout=kw.pop("timeout", 600), **kw)
    return p.returncode, p.stdout.decode("latin-1").replace("\r\n", "\n") + p.stderr.decode("latin-1")


def fn_addrs(build, names):
    m = json.load(open(os.path.join(i2jpaths.meta_dir(build), "cu_manifest.json"), encoding="utf-8"))
    out = {}
    for cu in m["cus"]:
        for f in cu.get("functions", []):
            if f["name"] in names and f.get("low_pc"):
                out[f["name"]] = (f["low_pc"], f["high_pc"])
    return out


def position_independent(exe, lo, hi, allowed):
    """True if [lo,hi) has no absolute memory operands and only branches into allowed ranges."""
    import capstone
    import pefile
    pe = pefile.PE(exe, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for i in md.disasm(pe.get_data(lo - base, hi - lo), lo):
        if "ptr [0x" in i.op_str:
            return False
        if i.mnemonic.startswith("j") or i.mnemonic == "call":
            if not i.op_str.startswith("0x"):
                return False
            t = int(i.op_str, 16)
            if not any(a <= t < b for a, b in allowed):
                return False
    return True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--built", required=True)
    ap.add_argument("--harness", required=True)
    ap.add_argument("--hd-dir", default=os.path.dirname(i2jpaths.KNOWN_BINARIES["hd"]))
    ap.add_argument("--jr-exe", default=i2jpaths.KNOWN_BINARIES["jr"])
    ap.add_argument("--udp", default=r"E:\Program Files (x86)\TWC\UdpMcTester\UdpMcTester.exe")
    a = ap.parse_args()
    results = []

    def step(name, ok, text):
        results.append((name, ok))
        print("=" * 78)
        print("[%s] %s" % ({True: "PASS", False: "FAIL", None: "INFO"}[ok], name))
        print(text.rstrip())

    rc, out = sh([sys.executable, "-I", os.path.join(HERE, "wrappers", "compare_exports.py"),
                  "--orig", a.hd_dir, "--new", a.built])
    step("wrapper export tables (names, ordinals, arity)", rc == 0, out)

    h = os.path.join(a.harness, "api_harness.exe")
    r1 = sh([h, a.hd_dir, "nielsen"])
    r2 = sh([h, a.built, "nielsen"])
    step("TwcNielsenApi behaviour transcript", r1 == r2 and r1[0] == 0,
         r1[1] if r1 == r2 else "ORIGINAL:\n%s\nREBUILT:\n%s" % (r1[1], r2[1]))

    for what in ("dolby-query", "msdk-query"):
        rc, out = sh([h, a.hd_dir, what])
        step("vendor identification (original DLLs): " + what, None, out)

    vh = os.path.join(a.harness, "vitc_harness.exe")
    for build, exe in (("hd", os.path.join(a.hd_dir, "I2JPipeline.exe")), ("jr", a.jr_exe)):
        if not os.path.exists(exe):
            step("VITC conversions %s" % build, None, "SKIP: %s not found" % exe)
            continue
        ad = fn_addrs(build, set(VITC_FUNCS) | {"vitcToSerialTcNoChecks"})
        allowed = list(ad.values())
        pic = all(position_independent(exe, lo, hi, allowed) for lo, hi in ad.values())
        rc, out = sh([vh, exe] + ["%x" % ad[n][0] for n in VITC_FUNCS])
        step("VITC conversions %s (%s)" % (build, ", ".join("%s@0x%x" % (n, ad[n][0]) for n in VITC_FUNCS)),
             rc == 0 and pic, ("position-independent: %s\n" % pic) + out)

    if os.path.exists(a.udp):
        rc, out = sh([sys.executable, "-I", os.path.join(HERE, "helpers", "run_helper_tests.py"),
                      "--orig-udp", a.udp, "--orig-util", os.path.join(a.hd_dir, "I2jPipelineUtil.exe"),
                      "--new-dir", a.built])
        step("helper programs argument handling", rc == 0, out)

    print("=" * 78)
    for n, ok in results:
        print("%-5s %s" % ({True: "PASS", False: "FAIL", None: "INFO"}[ok], n))
    return 1 if any(ok is False for _, ok in results) else 0


if __name__ == "__main__":
    sys.exit(main())
