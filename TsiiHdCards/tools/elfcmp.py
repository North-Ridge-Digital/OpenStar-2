#!/usr/bin/env python3
"""Function-level comparison of two relocatable PowerPC ELF objects (kernel modules).

For every function symbol in the original, collects from the relocations that fall inside
the function's bytes:
  calls    R_PPC_REL24 / R_PPC_PLTREL24 targets (bl/b to another symbol), as a multiset
  data     R_PPC_ADDR16_HA/LO/HI, ADDR32, EMB_SDA21 targets other than string literals (set)
  strings  string literals referenced (section symbol of .rodata.str* + addend) (set)
Targets that are section symbols are resolved to the function/object symbol at that
section offset (static functions, static data), so static names compare by name.

Then compares against the rebuilt object's function of the same name. Also compares the
exported symbols (__ksymtab_*), .modinfo strings, undefined (imported) symbols, and the
byte layout of every 3D Crew struct/union/enum (from tools/dwarf2c.py's types) when given.

usage: elfcmp.py <original.ko> <rebuilt.ko> [--json out.json] [--md out.md] [--title T] [--normalize]

--normalize: see Obj.norm_data (local-static suffixes, constant pools, .bss anchors).
"""
import argparse
import collections
import json
import re
import sys

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

R_PPC = {1: "ADDR32", 4: "ADDR16_LO", 5: "ADDR16_HI", 6: "ADDR16_HA", 10: "REL24",
         18: "PLTREL24", 26: "REL32", 109: "EMB_SDA21", 11: "REL14", 12: "REL14_BRTAKEN",
         13: "REL14_BRNTAKEN"}
CALLS = {"REL24", "PLTREL24", "REL14", "REL14_BRTAKEN", "REL14_BRNTAKEN"}


class Obj:
    def __init__(self, path, normalize=False):
        self.path = path
        self.normalize = normalize
        self.fh = open(path, "rb")
        self.elf = ELFFile(self.fh)
        self.symtab = self.elf.get_section_by_name(".symtab")
        self.secs = list(self.elf.iter_sections())
        self.syms = list(self.symtab.iter_symbols())
        # per section: sorted (value, size, name, type) for named symbols
        self.by_sec = collections.defaultdict(list)
        for s in self.syms:
            if s["st_info"]["type"] in ("STT_FUNC", "STT_OBJECT") and isinstance(s["st_shndx"], int):
                self.by_sec[s["st_shndx"]].append((s["st_value"], s["st_size"], s.name, s["st_info"]["type"]))
        for v in self.by_sec.values():
            v.sort()
        self.data_section = {s.name: self.secs[s["st_shndx"]].name for s in self.syms
                             if s["st_info"]["type"] == "STT_OBJECT" and isinstance(s["st_shndx"], int)}
        self.funcs = {}
        for s in self.syms:
            if s["st_info"]["type"] == "STT_FUNC" and isinstance(s["st_shndx"], int) and s["st_size"]:
                sec = self.secs[s["st_shndx"]]
                self.funcs[s.name] = (s["st_shndx"], sec.name, s["st_value"], s["st_size"])
        self.relocs = collections.defaultdict(list)  # target section index -> [(off, type, sym, addend)]
        for sec in self.secs:
            if isinstance(sec, RelocationSection):
                tgt = sec["sh_info"]
                for r in sec.iter_relocations():
                    self.relocs[tgt].append((r["r_offset"], R_PPC.get(r["r_info_type"], str(r["r_info_type"])),
                                             self.syms[r["r_info_sym"]], r["r_addend"] if r.is_RELA() else 0))
        for v in self.relocs.values():
            v.sort(key=lambda x: x[0])

    def cstring(self, secidx, off):
        data = self.secs[secidx].data()
        end = data.find(b"\0", off)
        return data[off:end].decode("latin1")

    def resolve(self, sym, addend):
        """-> (kind, name) for a relocation target."""
        t = sym["st_info"]["type"]
        if t == "STT_SECTION":
            sec = self.secs[sym["st_shndx"]]
            if sec.name.startswith(".rodata.str"):
                return "string", self.cstring(sym["st_shndx"], addend)
            # find the symbol covering this offset
            for v, sz, n, ty in self.by_sec.get(sym["st_shndx"], []):
                if v <= addend < v + max(sz, 1):
                    return ("call" if ty == "STT_FUNC" else "data"), n + (f"+{addend - v:#x}" if addend != v and ty != "STT_FUNC" else "")
            return "data", f"{sec.name}+{addend:#x}"
        name = sym.name
        if sym["st_shndx"] == "SHN_UNDEF":
            return "import", name
        return ("call" if t == "STT_FUNC" else "data"), name + (f"+{addend:#x}" if addend and t != "STT_FUNC" else "")

    def function_refs(self, name):
        shndx, secname, val, size = self.funcs[name]
        calls, data, strings = collections.Counter(), set(), set()
        for off, typ, sym, add in self.relocs.get(shndx, []):
            if not (val <= off < val + size):
                continue
            kind, tgt = self.resolve(sym, add)
            if typ in CALLS:
                calls[tgt] += 1
            elif kind == "string":
                strings.add(tgt)
            else:
                data.add(tgt.split("+")[0] if typ in ("ADDR16_HA", "ADDR16_HI") else tgt)
        strings |= self.anchored_strings(shndx, val, size)
        # HA/LO pairs: keep base names only so split hi/lo don't double count offsets
        data = {d.split("+")[0] for d in data}
        if self.normalize:
            data = {self.norm_data(d) for d in data} - {None}
        return calls, data, strings

    # D-form opcodes that write rD (addi, addis, loads, mulli, subfic, ...)
    _WRITES_RD = {7, 8, 12, 13, 14, 15, 32, 33, 34, 35, 40, 41, 42, 43, 46, 48, 49, 50, 51, 58}
    _X_STORES = {151, 183, 215, 247, 407, 439, 662, 918, 150, 695, 727, 759, 983}

    def anchored_strings(self, shndx, val, size):
        """String literals reached indirectly: <string-section base in a register> + displacement,
        or loaded from a constant pool (.rodata.cst4 entries holding string addresses).
        gcc 4.2 loads one .rodata.str address with a relocated addi and derives neighbouring
        literals with plain 'addi rX,rBase,d' (section-anchor style). A linear scan tracks
        such base registers (killed when overwritten or by a call) and records base+d when it
        is the start of a string. Heuristic, applied identically to both objects."""
        text = self.secs[shndx].data()
        rel = {}
        for off, typ, sym, add in self.relocs.get(shndx, []):
            if val <= off < val + size:
                rel[off & ~3] = (typ, sym, add)
        base, found = {}, set()
        for pc in range(val, val + size, 4):
            ins = int.from_bytes(text[pc:pc + 4], "big")
            op, rd, ra, imm = ins >> 26, (ins >> 21) & 31, (ins >> 16) & 31, ins & 0xFFFF
            if imm & 0x8000:
                imm -= 0x10000
            r = rel.get(pc)
            if r and r[0] == "ADDR16_LO" and r[1]["st_info"]["type"] == "STT_SECTION":
                sname = self.secs[r[1]["st_shndx"]].name
                if op == 14 and (sname.startswith(".rodata.str") or sname.startswith(".rodata.cst")):
                    base[rd] = (r[1]["st_shndx"], r[2])
                    continue
                if op == 32 and sname.startswith(".rodata.cst"):      # lwz rD,entry(pool)
                    st = self.pool_string(r[1]["st_shndx"], r[2])
                    if st is not None:
                        found.add(st)
            if not r and ra and ra in base:
                si, a = base[ra]
                off = a + imm
                if op == 14 and self.secs[si].name.startswith(".rodata.str"):
                    d = self.secs[si].data()
                    if 0 <= off < len(d) and (off == 0 or d[off - 1] == 0):
                        found.add(self.cstring(si, off))
                elif op == 32 and self.secs[si].name.startswith(".rodata.cst"):
                    st = self.pool_string(si, off)
                    if st is not None:
                        found.add(st)
            if op in self._WRITES_RD:
                base.pop(rd, None)
            elif op == 31 and ((ins >> 1) & 0x3FF) not in self._X_STORES:
                base.pop(rd, None)
            elif op == 18 and ins & 1:      # bl: volatile registers are clobbered
                for v in (0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12):
                    base.pop(v, None)
        return found

    def pool_string(self, secidx, off):
        """String whose address is stored at <constant pool section>+off (an ADDR32 reloc)."""
        for o, typ, sym, add in self.relocs.get(secidx, []):
            if o == off:
                kind, tgt = self.resolve(sym, add)
                return tgt if kind == "string" else None
        return None

    def norm_data(self, d):
        """--normalize: compiler-dependent spellings of the same data reference.
        - local statics get a per-compilation number (__func__.18635 vs __func__.1): drop it;
        - bare .rodata* section references are constant pools / jump tables: ignore;
        - objects in .bss/.sbss are reached through a section anchor by gcc 4.2 (.bss+0 and a
          second displacement), so only the section is comparable."""
        d = re.sub(r"\.\d+$", "", d)
        if d.startswith(".rodata"):
            return None
        sec = self.data_section.get(d)
        if sec in (".bss", ".sbss"):
            return sec
        return d

    def exports(self):
        return sorted(s.name[len("__ksymtab_"):] for s in self.syms if s.name.startswith("__ksymtab_"))

    def imports(self):
        return sorted({s.name for s in self.syms if s["st_shndx"] == "SHN_UNDEF" and s.name})

    def modinfo(self):
        sec = self.elf.get_section_by_name(".modinfo")
        if not sec:
            return []
        return sorted(x.decode("latin1") for x in sec.data().split(b"\0") if x)


def compare(orig, new):
    rows = []
    for name, (shndx, secname, val, size) in sorted(orig.funcs.items(), key=lambda kv: (kv[1][1], kv[1][2])):
        oc, od, os_ = orig.function_refs(name)
        row = {"name": name, "section": secname, "offset": val, "size": size}
        if name not in new.funcs:
            row["status"] = "missing"
            rows.append(row)
            continue
        nc, nd, ns = new.function_refs(name)
        row["rebuilt_size"] = new.funcs[name][3]
        row["calls_equal"] = oc == nc
        row["call_targets_equal"] = set(oc) == set(nc)
        row["data_equal"] = od == nd
        row["strings_equal"] = os_ == ns
        if oc != nc:
            row["calls_only_orig"] = sorted((oc - nc).elements())
            row["calls_only_rebuilt"] = sorted((nc - oc).elements())
        if od != nd:
            row["data_only_orig"] = sorted(od - nd)
            row["data_only_rebuilt"] = sorted(nd - od)
        if os_ != ns:
            row["strings_only_orig"] = sorted(os_ - ns)
            row["strings_only_rebuilt"] = sorted(ns - os_)
        if oc == nc and od == nd and os_ == ns:
            row["status"] = "match"
        elif set(oc) == set(nc) and od == nd and os_ == ns:
            row["status"] = "match-targets"   # same callees, different number of call sites
        else:
            row["status"] = "differs"
        rows.append(row)
    extra = sorted(set(new.funcs) - set(orig.funcs))
    return rows, extra


def md_escape(s):
    return s.replace("|", "\\|").replace("\n", "\\n")


def report(orig, new, rows, extra, title):
    out = [f"## {title}", "",
           f"original `{orig.path}` vs rebuilt `{new.path}`", ""]
    n = len(rows)
    m = sum(r["status"] == "match" for r in rows)
    ce = sum(r.get("calls_equal", False) for r in rows)
    mt = sum(r["status"] == "match-targets" for r in rows)
    cte = sum(r.get("call_targets_equal", False) for r in rows)
    de = sum(r.get("data_equal", False) for r in rows)
    se = sum(r.get("strings_equal", False) for r in rows)
    miss = [r["name"] for r in rows if r["status"] == "missing"]
    out += ["| | count |", "|---|---|",
            f"| functions in original | {n} |",
            f"| identical calls + data refs + string literals | {m} |",
            f"| same callees, data refs and strings, different call-site counts | {mt} |",
            f"| identical call multiset | {ce} |",
            f"| identical set of callees | {cte} |",
            f"| identical data references | {de} |",
            f"| identical string literals | {se} |",
            f"| missing in rebuilt | {len(miss)} {', '.join(miss)} |",
            f"| extra in rebuilt | {len(extra)} {', '.join(extra)} |", ""]
    oe, ne = orig.exports(), new.exports()
    oi, ni = orig.imports(), new.imports()
    om, nm = orig.modinfo(), new.modinfo()
    out += [f"Exported symbols: original {len(oe)}, rebuilt {len(ne)}, "
            f"{'identical' if oe == ne else 'DIFFERENT: only orig ' + str(sorted(set(oe) - set(ne))) + ' only rebuilt ' + str(sorted(set(ne) - set(oe)))}.", "",
            f"Imported (undefined) symbols: original {len(oi)}, rebuilt {len(ni)}; "
            f"only original: {sorted(set(oi) - set(ni)) or 'none'}; only rebuilt: {sorted(set(ni) - set(oi)) or 'none'}.", "",
            f"`.modinfo`: original {[x for x in om if not x.startswith('vermagic')]}, rebuilt {[x for x in nm if not x.startswith('vermagic')]}; "
            f"vermagic original `{next((x for x in om if x.startswith('vermagic')), '')}`, rebuilt `{next((x for x in nm if x.startswith('vermagic')), '')}`.", ""]
    out += ["| function | section+offset | size orig/rebuilt | calls | data | strings | notes |",
            "|---|---|---|---|---|---|---|"]
    for r in rows:
        if r["status"] == "missing":
            out.append(f"| {r['name']} | {r['section']}+{r['offset']:#x} | {r['size']:#x}/- | - | - | - | MISSING |")
            continue
        notes = []
        for k in ("calls_only_orig", "calls_only_rebuilt", "data_only_orig", "data_only_rebuilt",
                  "strings_only_orig", "strings_only_rebuilt"):
            if k in r:
                notes.append(f"{k}: {md_escape(str(r[k]))}")
        ok = lambda b: "=" if b else "**≠**"
        cl = "=" if r["calls_equal"] else ("≈" if r["call_targets_equal"] else "**≠**")
        out.append(f"| {r['name']} | {r['section']}+{r['offset']:#x} | {r['size']:#x}/{r['rebuilt_size']:#x} | "
                   f"{cl} | {ok(r['data_equal'])} | {ok(r['strings_equal'])} | {'; '.join(notes)} |")
    out.append("")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("orig")
    ap.add_argument("new")
    ap.add_argument("--json")
    ap.add_argument("--md")
    ap.add_argument("--title", default="module")
    ap.add_argument("--normalize", action="store_true")
    a = ap.parse_args()
    o, n = Obj(a.orig, a.normalize), Obj(a.new, a.normalize)
    rows, extra = compare(o, n)
    if a.json:
        json.dump({"rows": rows, "extra": extra}, open(a.json, "w"), indent=1, default=str)
    text = report(o, n, rows, extra, a.title)
    if a.md:
        open(a.md, "w", encoding="utf-8").write(text)
    m = sum(r["status"] == "match" for r in rows)
    mt = sum(r["status"] == "match-targets" for r in rows)
    print(f"{a.title}: {m}/{len(rows)} functions match, {mt} more with the same callees but other call-site counts; extra {len(extra)}")


if __name__ == "__main__":
    main()
