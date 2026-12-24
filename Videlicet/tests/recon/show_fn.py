"""Print functions from a Hex-Rays dump (ida_decompile_matching.py output) by mangled-name substring or address.

usage: python -I show_fn.py <dump.c> <name-or-address> [...]  [--body]  (--body drops the local variable declarations)
"""
import re
import sys

args = [a for a in sys.argv[2:] if not a.startswith("--")]
body_only = "--body" in sys.argv
lits_only = "--lits" in sys.argv  # only lines holding a string literal (command / location / error text), with line numbers
text = open(sys.argv[1], encoding="utf-8").read()
parts = re.split(r"(?m)^(?=// \S+ @ [0-9A-F]{8} \()", text)
for want in args:
    for part in parts:
        head = part.split("\n", 1)[0]
        if want in head:
            if body_only:
                m = re.search(r"\)\n\{\n((?:  [^\n]*;[^\n]*\n)+)\n", part)
                if m:
                    part = part[: m.start(1)] + part[m.end(1) :]
            if lits_only:
                sys.stdout.write(head + "\n")
                for number, line in enumerate(part.split("\n"), 1):
                    if re.search(r'"[^"]+"', line):
                        sys.stdout.write("%5d: %s\n" % (number, line.strip()))
                sys.stdout.write("\n")
                continue
            sys.stdout.write(part.rstrip() + "\n\n")
