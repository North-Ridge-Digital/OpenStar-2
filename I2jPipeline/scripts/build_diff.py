#!/usr/bin/env python3
"""Compare two builds of I2JPipeline.exe per DWARF compilation unit.

usage: python -I build_diff.py --hd <hd exe> --jr <jr exe> [--out docs/build_diff_hd_jr.md]

Inputs: the two binaries (read-only) and their DWARF harvests in
.ida/hd/ and .ida/jr/ (scripts/dwarf_parse.py).  Output: a Markdown report
(default docs/build_diff_hd_jr.md) with

  * PE header / section / import-table differences,
  * the CU list (added/removed CUs),
  * per CU: functions added/removed, and functions whose machine code differs
    after normalisation (capstone disassembly; call/jump targets and
    absolute operands replaced by the symbol they point at -- DWARF function,
    DWARF global, or the string literal at that address -- so pure layout
    shifts between the builds do not count as changes),
  * for each changed function the string literals / callees only one build
    references (that is what usually explains the change),
  * DWARF type differences (structs/unions/enums/typedefs by name+decl_file),
  * string-literal differences of .rdata/.data and the build banners.

Needs: capstone (pip), no IDA.
"""
import argparse
import collections
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402

try:
    import capstone
except ImportError:  # pragma: no cover
    sys.exit("capstone is required: pip install capstone")


class Image:
    def __init__(self, path, meta):
        self.path = path
        self.data = open(path, "rb").read()
        d = self.data
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        self.timestamp = struct.unpack_from("<I", d, pe + 8)[0]
        nsec = struct.unpack_from("<H", d, pe + 6)[0]
        optsz = struct.unpack_from("<H", d, pe + 20)[0]
        opt = pe + 24
        self.base = struct.unpack_from("<I", d, opt + 28)[0]
        self.size_of_image = struct.unpack_from("<I", d, opt + 56)[0]
        self.sections = []
        so = opt + optsz
        for i in range(nsec):
            name = d[so + 40 * i: so + 40 * i + 8].rstrip(b"\0").decode()
            vsz, va, rsz, raw = struct.unpack_from("<IIII", d, so + 40 * i + 8)
            self.sections.append((name, va, vsz, raw, rsz))
        m = json.load(open(os.path.join(meta, "cu_manifest.json"), encoding="utf-8"))
        g = json.load(open(os.path.join(meta, "dwarf_globals.json"), encoding="utf-8"))
        self.manifest = m
        self.funcs = {}          # (cu, name) -> (lo, hi)
        self.addr_name = {}
        for cu in m["cus"]:
            for f in cu["functions"]:
                lo, hi = f.get("low_pc"), f.get("high_pc")
                if lo is None or hi is None:
                    continue
                if hi < lo:          # DWARF4-style length
                    hi = lo + hi
                self.funcs[(cu["cu_name"], f["name"])] = (lo, hi)
                self.addr_name[lo] = "fn:" + f["name"]
        for v in g:
            if v.get("addr") and v.get("name"):
                self.addr_name.setdefault(v["addr"], "var:" + v["name"])
        # import thunks: "jmp dword ptr [IAT slot]" stubs -> "imp:<name>"
        self.iat = {}
        try:
            import pefile
            pe = pefile.PE(path, fast_load=True)
            pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
            for e in pe.DIRECTORY_ENTRY_IMPORT:
                for i in e.imports:
                    self.iat[i.address] = (i.name or b"#%d" % i.ordinal).decode()
        except Exception:
            pass
        for va, nm in self.iat.items():
            self.addr_name[va] = "imp:" + nm
        for name, sva, vsz, raw, rsz in self.sections:
            if name == ".text":
                blob = d[raw:raw + rsz]
                for mt in re.finditer(re.escape(b"\xff\x25"), blob):
                    slot = struct.unpack_from("<I", blob, mt.start() + 2)[0]
                    if slot in self.iat:
                        self.addr_name.setdefault(self.base + sva + mt.start(), "imp:" + self.iat[slot])

    def off(self, va):
        rva = va - self.base
        for name, sva, vsz, raw, rsz in self.sections:
            if sva <= rva < sva + max(vsz, rsz):
                o = raw + (rva - sva)
                return o if rva - sva < rsz else None
        return None

    def section_of(self, va):
        rva = va - self.base
        for name, sva, vsz, raw, rsz in self.sections:
            if sva <= rva < sva + max(vsz, rsz):
                return name
        return None

    def cstr(self, va, limit=200):
        o = self.off(va)
        if o is None:
            return None
        end = self.data.find(b"\0", o, o + limit)
        if end <= o:
            return None
        s = self.data[o:end]
        if all(32 <= c < 127 or c in (9, 10, 13) for c in s) and len(s) >= 2:
            return s.decode("ascii")
        return None

    def bytes(self, lo, hi):
        o = self.off(lo)
        return self.data[o:o + (hi - lo)]

    def symbol(self, va):
        if va in self.addr_name:
            return self.addr_name[va]
        sec = self.section_of(va)
        if sec in (".rdata", ".data"):
            o = self.off(va)
            if o is not None and o + 4 <= len(self.data):
                ptr = struct.unpack_from("<I", self.data, o)[0]
                if self.section_of(ptr) == ".text":
                    return "table"            # switch jump table / code pointer array
            s = self.cstr(va)
            if s is not None and len(s) >= 4:
                return "str:" + json.dumps(s)
        if sec is None:
            return None
        return "text" if sec == ".text" else "data"   # unnamed object (layout-only)


_md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_md.detail = False
_HEX = re.compile(r"0x[0-9a-f]+")


def normalise(img, lo, hi):
    """List of normalised instruction strings + referenced symbols."""
    code = img.bytes(lo, hi)
    out, refs = [], set()
    end = img.base + img.size_of_image
    for ins in _md.disasm(code, lo):
        ops = ins.op_str

        def rep(mt):
            v = int(mt.group(0), 16)
            if lo <= v < hi:
                return "L%+d" % (v - lo)          # intra-function target
            if img.base <= v < end:
                s = img.symbol(v)
                if s:
                    refs.add(s)
                    return "<%s>" % s
                return "<addr>"
            return mt.group(0)
        ops = _HEX.sub(rep, ops)
        out.append(ins.mnemonic + " " + ops)
    return out, refs


def strings_of(img):
    out = collections.Counter()
    for name, sva, vsz, raw, rsz in img.sections:
        if name in (".rdata", ".data"):
            for mt in re.finditer(rb"[\x20-\x7e\t\r\n]{4,}", img.data[raw:raw + rsz]):
                out[mt.group().decode()] += 1
    return out


def imports(img):
    try:
        import pefile
    except ImportError:
        return {}
    pe = pefile.PE(img.path)
    d = {}
    for e in pe.DIRECTORY_ENTRY_IMPORT:
        d[e.dll.decode()] = sorted((i.name or b"#%d" % i.ordinal).decode() for i in e.imports)
    return d


def type_keys(meta):
    t = json.load(open(os.path.join(meta, "dwarf_types.json"), encoding="utf-8"))
    st = collections.defaultdict(set)
    for s in t["structs"]:
        if s["name"]:
            st[(s["kind"], s["name"], s["decl_file"])].add(
                (s["byte_size"], tuple((m["name"], m["data_member_location"]) for m in s["members"])))
    en = collections.defaultdict(set)
    for e in t["enums"]:
        en[(e["name"], e["decl_file"])].add(tuple((v["name"], v["value"]) for v in e["values"]))
    td = {(x["name"], x["decl_file"]) for x in t["typedefs"] if x["name"]}
    return st, en, td


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--hd", help="HD build exe (default: I2J_BINARY_HD or evidence path)")
    ap.add_argument("--jr", help="Jr build exe")
    ap.add_argument("--out", default=i2jpaths.repo("docs", "build_diff_hd_jr.md"))
    ap.add_argument("--builds", nargs=2, default=("hd", "jr"), metavar=("A", "B"),
                    help="compare two other harvested builds (.ida/<A>, .ida/<B>; "
                         "--hd takes A's exe, --jr B's); the report labels them A and B")
    args = ap.parse_args()
    BA, BB = args.builds
    H = Image(i2jpaths.binary_path(args.hd or os.environ.get("I2J_BINARY_HD"), BA), i2jpaths.meta_dir(BA))
    J = Image(i2jpaths.binary_path(args.jr or os.environ.get("I2J_BINARY_JR"), BB), i2jpaths.meta_dir(BB))
    L = []
    w = L.append
    w("# I2JPipeline.exe build diff: hd vs jr (generated)\n")
    w("Generated by `scripts/build_diff.py`; do not edit. Interpretation: `docs/BUILDS.md`.\n")
    w("| | hd | jr |\n|---|---|---|")
    w("| file size | %d | %d |" % (len(H.data), len(J.data)))
    w("| PE timestamp | 0x%08x | 0x%08x (+%d s) |" % (H.timestamp, J.timestamp, J.timestamp - H.timestamp))
    hs = {s[0]: s for s in H.sections}
    js = {s[0]: s for s in J.sections}
    for n in sorted(set(hs) | set(js), key=lambda n: (hs.get(n) or js.get(n))[1]):
        w("| %s vsize | %s | %s |" % (n, hs[n][2] if n in hs else "-", js[n][2] if n in js else "-"))
    w("")

    # ---- banners
    hstr, jstr = strings_of(H), strings_of(J)
    w("## Version strings\n")
    for s in sorted(set(hstr) | set(jstr)):
        if s.startswith("Built ") or re.match(r"^\d+\.\d+\.\d+ \d\d/\d\d/\d{4}", s):
            w("* `%r` hd=%d jr=%d" % (s, hstr.get(s, 0), jstr.get(s, 0)))
    w("")

    # ---- imports
    w("## Import differences\n")
    hi, ji = imports(H), imports(J)
    for dll in sorted(set(hi) | set(ji), key=str.lower):
        x, y = set(hi.get(dll, [])), set(ji.get(dll, []))
        if x != y:
            w("* **%s**: hd-only %s; jr-only %s" % (dll, sorted(x - y) or "-", sorted(y - x) or "-"))
    w("")

    # ---- CUs
    hcu = collections.defaultdict(list)
    jcu = collections.defaultdict(list)
    for (cu, n) in H.funcs:
        hcu[cu].append(n)
    for (cu, n) in J.funcs:
        jcu[cu].append(n)
    w("## Compilation units\n")
    w("hd: %d CUs, jr: %d CUs (DWARF; plus the no-DWARF CRT/thunk group).\n" % (
        len(H.manifest["cus"]), len(J.manifest["cus"])))
    for cu in sorted(set(jcu) - set(hcu)):
        w("* jr-only CU `%s`: %d functions" % (cu, len(jcu[cu])))
    for cu in sorted(set(hcu) - set(jcu)):
        w("* hd-only CU `%s`: %d functions" % (cu, len(hcu[cu])))
    w("")
    w("## Functions per CU (normalised machine-code comparison)\n")
    nsame = nchg = 0
    for cu in sorted(set(hcu) & set(jcu)):
        hn, jn = set(hcu[cu]), set(jcu[cu])
        rows = []
        for n in sorted(jn - hn):
            lo, hi_ = J.funcs[(cu, n)]
            rows.append("  * jr-only `%s` (%d bytes)" % (n, hi_ - lo))
        for n in sorted(hn - jn):
            lo, hi_ = H.funcs[(cu, n)]
            rows.append("  * hd-only `%s` (%d bytes)" % (n, hi_ - lo))
        for n in sorted(hn & jn):
            a, ar = normalise(H, *H.funcs[(cu, n)])
            b, br = normalise(J, *J.funcs[(cu, n)])
            if a == b:
                nsame += 1
                continue
            nchg += 1
            ha, hb = H.funcs[(cu, n)], J.funcs[(cu, n)]
            extra = []
            if br - ar:
                extra.append("jr-only refs: " + ", ".join(sorted(br - ar)))
            if ar - br:
                extra.append("hd-only refs: " + ", ".join(sorted(ar - br)))
            rows.append("  * changed `%s`: %d -> %d bytes, %d -> %d insns%s" % (
                n, ha[1] - ha[0], hb[1] - hb[0], len(a), len(b),
                ("; " + "; ".join(extra)) if extra else ""))
        if rows:
            w("* `%s`" % cu)
            L.extend(rows)
    w("\nIdentical after normalisation: %d functions; changed: %d.\n" % (nsame, nchg))

    # ---- types
    w("## DWARF type differences\n")
    hst, hen, htd = type_keys(i2jpaths.meta_dir(BA))
    jst, jen, jtd = type_keys(i2jpaths.meta_dir(BB))
    for k in sorted(set(jst) - set(hst), key=str):
        w("* jr-only %s `%s` (%s), size %s" % (k[0].replace("_type", ""), k[1], k[2], sorted(x[0] for x in jst[k])))
    for k in sorted(set(hst) - set(jst), key=str):
        w("* hd-only %s `%s` (%s)" % (k[0], k[1], k[2]))
    for k in sorted(set(hst) & set(jst), key=str):
        if hst[k] != jst[k]:
            w("* layout differs: %s `%s` (%s)" % (k[0], k[1], k[2]))
    jo = collections.Counter(f for (_, f) in jen if (_, f) not in hen)
    for f, c in sorted(jo.items(), key=str):
        w("* jr-only enum(s) declared in `%s`: %d" % (f, c))
    for k in sorted(set(hen) & set(jen), key=str):
        if hen[k] != jen[k]:
            w("* enum set differs at `%s` (%s) (merged anonymous enums of one file)" % (k[0], k[1]))
    jtd_only = collections.Counter(f for (_, f) in jtd - htd)
    for f, c in sorted(jtd_only.items(), key=str):
        w("* jr-only typedef(s) declared in `%s`: %d" % (f, c))
    for k in sorted(htd - jtd, key=str):
        w("* hd-only typedef `%s` (%s)" % k)
    w("")

    # ---- strings
    w("## String literals (.rdata/.data) present in one build only\n")
    for s in sorted(set(hstr) - set(jstr)):
        w("* hd: `%r`" % s)
    for s in sorted(set(jstr) - set(hstr)):
        w("* jr: `%r`" % s)
    if (BA, BB) != ("hd", "jr"):
        # the templates above say hd/jr: relabel their structural words only,
        # in one pass (A may itself be "jr")
        lab = {"hd": BA, "jr": BB}
        rx = re.compile(r"\b(hd|jr)(?=-only\b)|^(?:\* )(hd|jr)(?=: `)|(?<= )(hd|jr)(?==\d)"
                        r"|^(hd|jr)(?=: \d+ CUs)|(?<=CUs, )(jr)(?=: )|(?<=^\| \| )(hd)(?= \| jr \|$)"
                        r"|(?<=^\| \| hd \| )(jr)(?= \|$)|(?<=build diff: )(hd)(?= vs)|(?<=build diff: hd vs )(jr)\b",
                        re.M)
        for i, line in enumerate(L):
            L[i] = rx.sub(lambda m: m.group(0).replace(next(g for g in m.groups() if g), lab[next(g for g in m.groups() if g)]), line)
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print("wrote %s (identical %d, changed %d)" % (args.out, nsame, nchg))


if __name__ == "__main__":
    main()
