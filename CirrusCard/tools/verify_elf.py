#!/usr/bin/env python3
"""Per-function comparison of an original (stripped) ARM ELF and its rebuild.

Both binaries are exported with tools/ida_export_arm.py (the rebuild keeps its symbols).
Functions are paired through the address markers in the reconstructed source: every
function definition is preceded by a comment line of the form

    /* @0x0000E0D4 */                  or   /* @0x11F84 @0x123B0  (C1/C2 constructors) */

and the name on the following definition line (``ret name(`` or ``ret Class::name(``).

For each pair the script compares
  * callees: imports (PLT/extern names) and internal functions (original sub_XXXX are
    translated to the reconstructed name through the address map),
  * string literals referenced by the function.
Output: a Markdown table (stdout or --out), plus a summary line.

usage: verify_elf.py --orig out/X.json --rebuilt out/X.rebuilt.json --src src/X [--src more] [--out f.md]
"""
import argparse, json, os, re, sys

MARK = re.compile(r"/\*\s*((?:@0x[0-9A-Fa-f]+\s*)+)[^*]*\*/")
DEF = re.compile(r"([A-Za-z_~][\w:~]*)\s*\(")
NOISE = {"__aeabi_unwind_cpp_pr0", "__aeabi_unwind_cpp_pr1", "__gxx_personality_v0",
         "__cxa_end_cleanup", "_Unwind_Resume", "__stack_chk_fail"}


def source_map(dirs):
    """address -> reconstructed name, from the @0x markers."""
    amap = {}
    for d in dirs:
        for root, _, files in os.walk(d):
            for fn in files:
                if not fn.endswith((".c", ".cpp", ".h", ".S")):
                    continue
                lines = open(os.path.join(root, fn), encoding="utf-8", errors="replace").read().splitlines()
                for i, ln in enumerate(lines):
                    m = MARK.search(ln)
                    if not m:
                        continue
                    addrs = [int(a, 16) for a in re.findall(r"@(0x[0-9A-Fa-f]+)", m.group(1))]
                    # definition: first identifier followed by '(' in the next lines
                    text = " ".join(lines[i + 1:i + 4])
                    text = re.sub(r"\b(static|inline|virtual|const|unsigned|signed|struct|extern|volatile)\b", " ", text)
                    names = [n for n in DEF.findall(text) if n not in ("if", "while", "for", "switch", "sizeof", "return")]
                    if not names:
                        continue
                    for a in addrs:
                        amap[a] = names[0]
    return amap


_DEM = {}


def demangle(names):
    """Batch-demangle Itanium names with c++filt (cached); others pass through."""
    todo = sorted({n for n in names if n and n.lstrip(".").startswith("_Z") and n not in _DEM})
    if todo:
        import subprocess
        try:
            out = subprocess.run(["c++filt"], input="\n".join(n.lstrip(".") for n in todo),
                                 capture_output=True, text=True).stdout.splitlines()
        except OSError:
            out = todo
        for k, v in zip(todo, out):
            _DEM[k] = v
    return _DEM


def norm(name):
    """Mangled/demangled/long name -> 'Class::method' / 'func' with template arguments and
    parameters dropped (std::_Rb_tree<...>::_M_erase(...) -> std::_Rb_tree::_M_erase)."""
    if not name:
        return name
    name = name.lstrip(".")
    if name.startswith("j_"):
        name = name[2:]
    name = _DEM.get(name, name)
    while True:
        n2 = re.sub(r"<[^<>]*>", "", name)
        if n2 == name:
            break
        name = n2
    n = re.sub(r"\(.*$", "", name).replace("operator<< ", "operator<<").strip()
    n = n.split(" ")[-1]
    return n


def load(path):
    d = json.load(open(path, encoding="utf-8"))
    return {f["start"]: f for f in d["functions"]}


def demangle_map(funcs):
    return {f["name"]: norm(f["name"]) for f in funcs.values()}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--orig", required=True)
    ap.add_argument("--rebuilt", required=True)
    ap.add_argument("--src", action="append", required=True)
    ap.add_argument("--out")
    ap.add_argument("--alias", help="file of '<hex address> <name>' lines naming library/template "
                    "instances that are unnamed (sub_XXXX) in the stripped original")
    ap.add_argument("--title", default="")
    a = ap.parse_args()

    amap = source_map(a.src)
    orig = load(a.orig)
    reb = load(a.rebuilt)
    alias = {}
    if a.alias:
        for ln in open(a.alias, encoding="utf-8"):
            ln = ln.split("#")[0].strip()
            if ln:
                ad, nm = ln.split(None, 1)
                alias[int(ad, 16)] = nm.strip()
    demangle([f["name"] for f in list(orig.values()) + list(reb.values())] +
             [c for f in list(orig.values()) + list(reb.values()) for c in f["callees"]] +
             list(alias.values()))
    orig_by_name = {f["name"]: addr for addr, f in orig.items()}
    reb_by_norm = {}
    for f in reb.values():
        if f["thunk"]:
            continue
        reb_by_norm.setdefault(norm(f["name"]), []).append(f)

    def orig_callees(f):
        out = set()
        for c in f["callees"]:
            if c in orig_by_name and orig_by_name[c] in amap:
                out.add(amap[orig_by_name[c]])
            elif c in orig_by_name and orig_by_name[c] in alias:
                out.add(norm(alias[orig_by_name[c]]))
            elif c.startswith("sub_") or c.startswith("0x"):
                out.add("?" + c)
            else:
                out.add(norm(c))
        return out - NOISE

    def reb_callees(f):
        return {norm(c) for c in f["callees"]} - NOISE

    rows, ok, diff, missing = [], 0, 0, 0
    for addr in sorted(amap):
        name = amap[addr]
        of = orig.get(addr)
        if of is None:
            rows.append((addr, name, "no function at this address in the original", "", ""))
            missing += 1
            continue
        cands = reb_by_norm.get(norm(name), [])
        if not cands:
            # C++ ctor/dtor variants and static functions may carry a decorated long name
            cands = [f for k, v in reb_by_norm.items() if k.endswith("::" + name.split("::")[-1]) for f in v]
        if not cands:
            rows.append((addr, name, "not found in rebuilt binary", "", ""))
            missing += 1
            continue
        oc, os_ = orig_callees(of), set(of["strings"])
        best = min(cands, key=lambda f: len(reb_callees(f) ^ oc) + len(set(f["strings"]) ^ os_))
        rc, rs = reb_callees(best), set(best["strings"])
        dc = sorted(("-" + x) for x in oc - rc) + sorted(("+" + x) for x in rc - oc)
        ds = sorted(("-" + repr(x)) for x in os_ - rs) + sorted(("+" + repr(x)) for x in rs - os_)
        if not dc and not ds:
            ok += 1
            rows.append((addr, name, "identical", f"{len(oc)}", f"{len(os_)}"))
        else:
            diff += 1
            rows.append((addr, name, "DIFF", " ".join(dc) or "same", " ".join(ds) or "same"))

    covered = set(amap)
    uncovered = [f for addr, f in sorted(orig.items())
                 if addr not in covered and addr not in alias and not f["thunk"] and f["segment"] not in (".plt", "extern", ".init", ".fini")]
    lines = []
    if a.title:
        lines.append(f"### {a.title}\n")
    lines.append(f"Functions mapped: {len(amap)}; identical callees+strings: {ok}; different: {diff}; "
                 f"unmatched: {missing}; original functions without a marker: {len(uncovered)}\n")
    lines.append("| address | function | result | callees | strings |")
    lines.append("|---|---|---|---|---|")
    for addr, name, res, c, s in rows:
        lines.append(f"| {addr:#07x} | `{name}` | {res} | {c} | {s} |")
    if uncovered:
        lines.append("")
        lines.append("Original functions without a marker (runtime/CRT/compiler-generated unless listed in the README): "
                     + ", ".join(f"`{f['name']}`@{f['start']:#x}" for f in uncovered))
    text = "\n".join(lines) + "\n"
    if a.out:
        open(a.out, "w", encoding="utf-8").write(text)
    else:
        sys.stdout.write(text)
    print(f"[verify_elf] {os.path.basename(a.orig)}: mapped {len(amap)}, identical {ok}, diff {diff}, "
          f"unmatched {missing}, unmarked {len(uncovered)}", file=sys.stderr)


if __name__ == "__main__":
    main()
