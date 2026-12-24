#!/usr/bin/env python3
"""Compare argument handling of the original and rebuilt helper programs.

usage: python -I run_helper_tests.py --orig-udp <UdpMcTester.exe> --new-dir <dir with rebuilt exes>
                                     [--orig-util <I2jPipelineUtil.exe>]

Only argument combinations that end before any datagram is sent are used
(usage errors, unknown interface name, zero rate, missing stream file).  The
"stream" case opens a UDP socket and sets IP_MULTICAST_IF/TTL and REALTIME
priority for a moment, then fails on the missing file; nothing is sent.
I2jPipelineUtil is run only with unknown arguments and --wait (never
--ins-pc / --uns-pc, which call lodctr/unlodctr).  The original needs
MSVCR100D.dll (VS2010 debug CRT); when it cannot start, only the rebuilt one
is recorded.
"""
import argparse
import os
import subprocess
import sys

UDP_CASES = [
    [],
    ["-port"],
    ["-port", "1234"],
    ["-bogus", "1", "t", "239.1.1.1", "10.0.0.1"],
    ["-report", "0", "t", "239.1.1.1", "10.0.0.1"],
    ["x", "239.1.1.1", "10.0.0.1"],
    ["t", "239.1.1.1"],
    ["t", "239.1.1.1", "NoSuchInterfaceName"],
    ["r", "239.1.1.1", "NoSuchInterfaceName"],
    ["t", "239.1.1.1", "10.0.0.1", "0"],
    ["-ttl", "5", "-src", "10.0.0.9", "t", "239.1.1.1", "10.0.0.1", "0"],
    ["s", "239.1.1.1", "10.0.0.1", "1", "Z:\\no\\such\\file.ts"],
]
UTIL_CASES = [[], ["foo"], ["--INS-PC", "-x", "--wait"]]


def run(exe, args, stdin=b""):
    try:
        p = subprocess.run([exe] + args, input=stdin, capture_output=True, timeout=20)
    except OSError as e:
        return None, "cannot start: %s" % e
    out = p.stdout.decode("latin-1").replace("\r\n", "\n")
    return p.returncode, out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--orig-udp", required=True)
    ap.add_argument("--orig-util")
    ap.add_argument("--new-dir", required=True)
    a = ap.parse_args()
    fails = 0
    print("== UdpMcTester")
    for args in UDP_CASES:
        r1 = run(a.orig_udp, args)
        r2 = run(os.path.join(a.new_dir, "UdpMcTester.exe"), args)
        same = r1 == r2
        fails += not same
        print("%-5s %-60s rc=%s" % ("SAME" if same else "DIFF", " ".join(args) or "(no args)", r1[0]))
        if not same:
            print("   orig: %r\n   new : %r" % (r1, r2))
        else:
            for line in r1[1].splitlines():
                print("      | " + line)
    print("== I2jPipelineUtil")
    for args in UTIL_CASES:
        r2 = run(os.path.join(a.new_dir, "I2jPipelineUtil.exe"), args)
        r1 = run(a.orig_util, args) if a.orig_util else (None, "not run")
        if r1[0] is None or (r1[0] & 0xFFFFFFFF) == 0xC0000135:   # STATUS_DLL_NOT_FOUND
            tag = "NEW "
        else:
            tag = "SAME" if r1 == r2 else "DIFF"
            fails += tag == "DIFF"
        print("%-5s %-60s rc=%s" % (tag, " ".join(args) or "(no args)", r2[0]))
        for line in r2[1].splitlines():
            print("      | " + line)
        if tag == "NEW ":
            print("      (original not runnable here: %s)" % (r1[1] if r1[0] is None else "rc=0x%X" % (r1[0] & 0xFFFFFFFF)))
        if tag == "DIFF":
            print("   orig: %r" % (r1,))
    print("helper differences: %d" % fails)
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
