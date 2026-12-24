#!/usr/bin/env python3
"""Check (and optionally fix) that every assert() in the reconstructed dispatcher sources sits
on the line number the original binary records for it.

The original __assert_fail calls carry (expression, file, line, function); the table
tools/assert_lines.txt lists them as   file | expression | line   (from IDA, see VERIFY.md).
--fix inserts blank lines before the `/* @0x...` marker of the function that holds an
assert when the assert is above its target line (it never deletes lines; an assert that is
below its target is reported and has to be fixed by hand).

usage: assert_lines.py [--fix] <src_dir>
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))


def load_table():
    rows = []
    for ln in open(os.path.join(HERE, "assert_lines.txt"), encoding="utf-8"):
        ln = ln.rstrip("\n")
        if not ln.strip() or ln.startswith("#"):
            continue
        f, expr, line = [x.strip() for x in ln.split("|")]
        rows.append((f, expr, int(line, 0)))
    return rows


def main():
    fix = "--fix" in sys.argv
    src = [a for a in sys.argv[1:] if a != "--fix"][0]
    rows = load_table()
    bad = 0
    for fname in sorted({r[0] for r in rows}):
        path = os.path.join(src, fname)
        want = [(e, l) for f, e, l in rows if f == fname]
        changed = True
        while changed:
            changed = False
            lines = open(path, encoding="utf-8").read().split("\n")
            used = set()
            for expr, target in sorted(want, key=lambda x: x[1]):
                pat = "assert(" + expr + ");"
                hits = [i for i, l in enumerate(lines) if pat in l.replace("NULL", "__null") and i not in used]
                if not hits:
                    print(f"{fname}: assert({expr}) not found")
                    bad += 1
                    continue
                i = hits[0]
                used.add(i)
                cur = i + 1
                if cur == target:
                    continue
                if cur < target and fix:
                    m = i
                    while m >= 0 and not lines[m].lstrip().startswith("/* @0x"):
                        m -= 1
                    lines[m:m] = [""] * (target - cur)
                    open(path, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
                    changed = True
                    break
                print(f"{fname}:{cur}: assert({expr}) expected at line {target}")
                bad += 1
            if changed:
                bad = 0
    ok = len(rows) - bad
    print(f"[assert_lines] {ok}/{len(rows)} asserts on their original line")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
