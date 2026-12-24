#!/usr/bin/env python3
"""structcmp.py - compare struct layouts of the hand-written ARM headers against the DWARF.

The ARM programs carry no DWARF for the 3D Crew's code (captest/pciutil: glibc crt only), so the
only DWARF for these structs is the DSP images' (decomp_native/davinci-arm/dsp/*/types.h, written
by coffdwarf2c.py with member offsets and sizes).  For every struct of the given headers that a
types.h also defines, compile offsetof()/sizeof() with arm-linux-gnueabi-gcc and compare.

usage: structcmp.py header.h [header.h ...]     (run in WSL, from the repo root)
"""
import glob, os, re, struct, subprocess, sys, tempfile

DSP = "decomp_native/davinci-arm/dsp"
INC = ["src/ppc/apps/davinci/common", "src/ppc/apps/davinci/include"]   # TWC library headers the clean modules build against
SRE = re.compile(r"^struct (\w+) \{\s*/\* size 0x([0-9a-f]+) \*/\n(.*?)^\};", re.M | re.S)
MRE = re.compile(r"/\* 0x([0-9a-f]+) \*/ .*?(\w+)(?:\[[^\]]*\])*(?: : \d+)?;")


def dwarf_structs():
    out = {}
    for th in sorted(glob.glob(f"{DSP}/*/types.h")):
        img = th.split("/")[-2]
        for m in SRE.finditer(open(th).read()):
            mem = [(n, int(o, 16)) for o, n in MRE.findall(m.group(3))]
            out.setdefault(m.group(1), []).append((img, int(m.group(2), 16), mem))
    return out


def main(headers):
    ds = dwarf_structs()
    hs = {}
    for h in headers:
        for m in re.finditer(r"^(?:typedef )?struct (\w+) \{(.*?)^\}[^;]*;", open(h).read(), re.M | re.S):
            mem = re.findall(r"(\w+)(?:\[[^\]]*\])*\s*;", re.sub(r"/\*.*?\*/|//.*", "", m.group(2), flags=re.S))
            hs[m.group(1)] = (h, mem)
    common = [s for s in hs if s in ds]
    exprs = []
    for s in common:
        exprs.append(f"sizeof(struct {s})")
        exprs += [f"offsetof(struct {s}, {n})" for n in hs[s][1]]
    src = "#include <stddef.h>\n" + "".join(f'#include "{os.path.abspath(h)}"\n' for h in headers)
    src += "const unsigned v[] = {" + ", ".join(exprs) + "};\n"
    with tempfile.TemporaryDirectory() as d:
        open(f"{d}/s.c", "w").write(src)
        subprocess.run(["arm-linux-gnueabi-gcc", "-c", "-O0", *(f"-I{os.path.abspath(i)}" for i in INC), "-o", f"{d}/s.o", f"{d}/s.c"],
                       check=True)
        subprocess.run(["arm-linux-gnueabi-objcopy", "-O", "binary", "-j", ".rodata", f"{d}/s.o", f"{d}/s.bin"],
                       check=True)
        vals = list(struct.unpack(f"<{len(exprs)}I", open(f"{d}/s.bin", "rb").read()[:4 * len(exprs)]))
    bad = 0
    print("| struct | header | ARM size | DWARF image(s) | DWARF size | members compared | result |")
    print("|---|---|---|---|---|---|---|")
    for s in common:
        size = vals.pop(0)
        offs = {n: vals.pop(0) for n in hs[s][1]}
        for img, dsize, dmem in ds[s]:
            dm = dict(dmem)
            diff = [n for n in offs if n in dm and dm[n] != offs[n]]
            miss = [n for n in offs if n not in dm]
            ok = not diff and size == dsize and not miss
            bad += not ok
            res = "identical" if ok else "; ".join(filter(None, [
                f"size {size:#x} vs {dsize:#x}" if size != dsize else "",
                "offsets differ: " + ", ".join(diff) if diff else "",
                "not in DWARF: " + ", ".join(miss) if miss else ""]))
            print(f"| `{s}` | {hs[s][0]} | {size:#x} | {img} | {dsize:#x} | {len(offs)} | {res} |")
    for s in hs:
        if s not in ds:
            print(f"| `{s}` | {hs[s][0]} | - | (none) | - | - | no DWARF definition |")
    return bad


if __name__ == "__main__":
    sys.exit(1 if main(sys.argv[1:]) else 0)
