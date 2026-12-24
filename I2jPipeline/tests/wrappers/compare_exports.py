#!/usr/bin/env python3
"""Compare export tables (name, ordinal, forwarder arity) of original and rebuilt DLLs.

usage: python -I compare_exports.py --orig <dir with original DLLs> --new <dir with rebuilt DLLs>
       [--names TwcMSDKApi,TwcDolbyDecoderApi,...] [--json out.json]

Checks, per DLL:
  * export names and ordinals identical (dumpbin /exports equivalent, via pefile);
  * ordinal base and number of names;
  * for the pure forwarders (MSDK, Dolby): number of stack arguments each export
    passes on, from the push sequence of the original Debug-built body and, for the
    rebuilt DLL, from the C prototype in the wrapper header (count of commas).
Exit code 0 when every compared table matches.
"""
import argparse
import json
import os
import re
import sys

import pefile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
DEFAULT = ["TwcMSDKApi", "TwcDolbyDecoderApi", "TwcDolbyEncoderApi", "TwcNielsenApi"]


def exports(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    d = pe.DIRECTORY_ENTRY_EXPORT
    return d.struct.Base, [(s.ordinal, (s.name or b"").decode()) for s in d.symbols]


def original_arity(path):
    """stack args forwarded by each MSVC /Od forwarder body (push [ebp+N] count)."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    out = {}
    for s in pe.DIRECTORY_ENTRY_EXPORT.symbols:
        va = base + s.address
        ins = next(md.disasm(pe.get_data(va - base, 5), va))
        if ins.mnemonic == "jmp" and ins.op_str.startswith("0x"):
            va = int(ins.op_str, 16)
        n = 0
        for ins in md.disasm(pe.get_data(va - base, 0x200), va):
            if ins.mnemonic == "mov" and re.search(r"\[ebp \+ (0x[0-9a-f]+|[0-9]+)\]$", ins.op_str):
                n += 1
            if ins.mnemonic == "call":
                break
        out[s.name.decode()] = n
    return out


def header_arity(hdr):
    txt = open(hdr, encoding="utf-8").read()
    txt = re.sub(r"/\*.*?\*/", "", txt, flags=re.S)
    out = {}
    for m in re.finditer(r"\b(Twc\w+)\s*\(([^;{]*)\)\s*;", txt):
        params = m.group(2).strip()
        out[m.group(1)] = 0 if params in ("", "void") else params.count(",") + 1
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--orig", required=True)
    ap.add_argument("--new", required=True)
    ap.add_argument("--names", default=",".join(DEFAULT))
    ap.add_argument("--json")
    a = ap.parse_args()
    ok = True
    report = {}
    for n in a.names.split(","):
        o = os.path.join(a.orig, n + ".dll")
        r = os.path.join(a.new, n + ".dll")
        ob, oe = exports(o)
        nb, ne = exports(r)
        same = (ob, oe) == (nb, ne)
        rec = {"orig_base": ob, "new_base": nb, "count": [len(oe), len(ne)], "names_ordinals_equal": same}
        if not same:
            rec["only_orig"] = sorted(set(oe) - set(ne))
            rec["only_new"] = sorted(set(ne) - set(oe))
        if n != "TwcNielsenApi":
            oa = original_arity(o)
            ha = header_arity(os.path.join(ROOT, "wrappers", n, n + ".h"))
            bad = {k: (oa[k], ha.get(k)) for k in oa if oa[k] != ha.get(k)}
            rec["arity_mismatch"] = bad
            same = same and not bad
        ok = ok and same
        report[n] = rec
        print("%-20s exports %3d/%3d  base %d/%d  names+ordinals %s%s" % (
            n, len(oe), len(ne), ob, nb, "MATCH" if rec["names_ordinals_equal"] else "DIFF",
            "" if n == "TwcNielsenApi" else ("  arity MATCH" if not rec["arity_mismatch"] else
                                              "  arity DIFF %s" % rec["arity_mismatch"])))
    if a.json:
        with open(a.json, "w", encoding="utf-8") as f:
            json.dump(report, f, indent=1)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
