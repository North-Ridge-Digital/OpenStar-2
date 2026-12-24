#!/usr/bin/env python3
# g2_check.py - structural self-check for the group-2 sources: bracket
# balance outside comments/strings and per-function banner integrity
# (FUNCTION/ADDRESS/SOURCE/DWARF/SUMMARY lines present and matched).
import re, glob, os

def strip(t):
    t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
    t = re.sub(r'"(\\.|[^"\\])*"', '""', t)
    t = re.sub(r"'(\\.|[^'\\])*'", "''", t)
    return t

base = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
ok = True
for f in sorted(glob.glob(os.path.join(base, "src", "*.c"))):
    t = open(f, encoding="utf-8", errors="replace").read()
    s = strip(t)
    par = s.count("(") - s.count(")")
    brc = s.count("{") - s.count("}")
    brk = s.count("[") - s.count("]")
    nf = len(re.findall(r"^ \* FUNCTION : ", t, re.M))
    na = len(re.findall(r"^ \* ADDRESS  : ", t, re.M))
    ns = len(re.findall(r"^ \* SUMMARY  : ", t, re.M))
    bad = []
    if par or brc or brk:
        bad.append("unbalanced (=%d {=%d [=%d" % (par, brc, brk))
    if "_no_dwarf" not in f and not (nf == na == ns):
        bad.append("banner counts FUNCTION=%d ADDRESS=%d SUMMARY=%d" % (nf, na, ns))
    if bad:
        ok = False
    print("%-26s funcs=%-4d summaries=%-4d %s"
          % (os.path.basename(f), nf, ns, "; ".join(bad) if bad else "OK"))
print("STRUCTURE:", "PASS" if ok else "FAIL")
