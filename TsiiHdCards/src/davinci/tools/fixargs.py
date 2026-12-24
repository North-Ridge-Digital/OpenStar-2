#!/usr/bin/env python3
"""Restore the __FILE__/__LINE__ arguments Hex-Rays dropped from calls of the TWC debug
allocator's free functions (TWCFree(ptr, file, line), TWCCMEMFree(ptr, file, line)).

IDA typed those functions with one parameter, so the drafts read "TWCFree(p)".  The original
machine code still loads r1 = "<module>.c" (literal pool) and r2 = line before every
"bl/b TWCFree".  For each draft function (address banner "@ 0x<start>..0x<end>") the call
sites of the original are listed in address order and matched, in order, to the draft's
calls; the function is only edited when the counts agree.

usage (WSL): fixargs.py ORIG_ELF FILE.c ...      (edits in place, prints a summary)
"""
import re, struct, subprocess, sys

FUNCS = ("TWCFree", "TWCCMEMFree")


def load(path):
    d = open(path, "rb").read()
    shoff, = struct.unpack_from("<I", d, 0x20)
    es, n, sx = struct.unpack_from("<HHH", d, 0x2E)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * es) for i in range(n)]
    return d, secs


def word(d, secs, a):
    for s in secs:
        if s[1] == 1 and s[3] <= a < s[3] + s[5]:
            return struct.unpack_from("<I", d, s[4] + a - s[3])[0]
    return None


def cstr(d, secs, a):
    for s in secs:
        if s[1] == 1 and s[3] <= a < s[3] + s[5]:
            o = s[4] + a - s[3]
            return d[o:d.index(b"\0", o)].decode("latin1")
    return None


def call_sites(elf, names_by_addr):
    """[(addr, callee, file, line)] for bl/b to the FUNCS"""
    d, secs = load(elf)
    out = subprocess.run(["arm-linux-gnueabi-objdump", "-d", "--no-show-raw-insn", "-j", ".text", elf],
                         capture_output=True, text=True).stdout
    ins = []
    for ln in out.splitlines():
        m = re.match(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$", ln)
        if m:
            ins.append((int(m.group(1), 16), m.group(2), m.group(3)))
    targets = {a: n for a, n in names_by_addr.items() if n in FUNCS}
    res = []
    for i, (a, mn, ops) in enumerate(ins):
        if mn not in ("bl", "b", "bne", "beq", "blne", "bleq"):
            continue
        m = re.match(r"([0-9a-f]+)", ops)
        if not m or int(m.group(1), 16) not in targets:
            continue
        f, line = None, None
        for b, mn2, ops2 in reversed(ins[max(0, i - 10):i]):
            if f is None and re.match(r"ldr(\w\w)?$", mn2) and ops2.startswith("r1, [pc"):
                pm = re.search(r"@ ([0-9a-f]+)", ops2)
                w = word(d, secs, int(pm.group(1), 16)) if pm else None
                f = cstr(d, secs, w) if w else None
            if line is None and re.match(r"mov(\w\w)?$", mn2) and ops2.startswith("r2, #"):
                line = int(ops2.split("#")[1].split()[0])
            if line is None and re.match(r"ldr(\w\w)?$", mn2) and ops2.startswith("r2, [pc"):
                pm = re.search(r"@ ([0-9a-f]+)", ops2)
                line = word(d, secs, int(pm.group(1), 16)) if pm else None
        res.append((a, targets[int(m.group(1), 16)], f, line))
    return res


def main():
    elf, files = sys.argv[1], sys.argv[2:]
    # names of the FUNCS in the original: symbol table, else the draft banners
    names = {}
    for p in files:
        for m in re.finditer(r"\* (\w+)\s+@ 0x([0-9a-f]+)\.\.", open(p, encoding="utf-8").read()):
            names[int(m.group(2), 16)] = m.group(1)
    sym = subprocess.run(["arm-linux-gnueabi-nm", elf], capture_output=True, text=True).stdout
    for ln in sym.splitlines():
        p = ln.split()
        if len(p) == 3 and p[2] in FUNCS:
            names[int(p[0], 16)] = p[2]
    sites = call_sites(elf, names)
    tot = done = 0
    for p in files:
        t = open(p, encoding="utf-8").read()
        parts = re.split(r"(?m)^(?=/\* =+\n \* \w+\s+@ 0x)", t)
        out = []
        for part in parts:
            m = re.match(r"/\* =+\n \* (\w+)\s+@ 0x([0-9a-f]+)\.\.0x([0-9a-f]+)", part)
            if not m:
                out.append(part); continue
            lo, hi = int(m.group(2), 16), int(m.group(3), 16)
            orig = [s for s in sites if lo <= s[0] < hi]
            calls = list(re.finditer(r"\b(TWCFree|TWCCMEMFree)\(((?:[^()]|\([^()]*\))*)\)", part))
            one = [c for c in calls if "," not in re.sub(r"\([^()]*\)", "", c.group(2))]
            tot += len(one)
            if not one or len(calls) != len(orig) or any(c.group(1) != o[1] for c, o in zip(calls, orig)):
                out.append(part); continue
            new, last = [], 0
            for c, o in zip(calls, orig):
                if c in one and o[2] and o[3] is not None:
                    new.append(part[last:c.end(2)] + f', "{o[2]}", {o[3]}')
                    last = c.end(2)
                    done += 1
            new.append(part[last:])
            out.append("".join(new))
        open(p, "w", encoding="utf-8", newline="\n").write("".join(out))
    print(f"{done}/{tot} one-argument calls completed with file/line")


if __name__ == "__main__":
    main()
