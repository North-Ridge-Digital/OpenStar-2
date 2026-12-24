"""Compare an original tsii_*.sys 1.0.9 with its rebuilt counterpart and write <driver>/VERIFY.md.

    python tools/verify.py <driver> <stage-dir>

<stage-dir>/<driver>/ holds (tools/verify.sh produces them):
  orig_facts.json, rebuilt_facts.json    tools/ida_facts.py dumps (both loaded with their PDB)
  pdb_funcs.tsv, rebuilt_funcs.tsv       out/tools/pdbinfo.exe <pdb> funcs
  pdb_types.txt, rebuilt_types.txt       out/tools/pdbinfo.exe <pdb> types

Functions are matched by name (the original PDB names them all). Each function the 3D Crew
wrote (its PDB source file is one of theirs) is compared on
  * calls: kernel/NDIS imports, KMDF wrappers, other driver functions, table calls ([+disp]),
    as a multiset and in code order;
  * string literals referenced (multiset);
  * immediate constants (multiset);
  * the decorated (linker) name, which for C++ functions encodes the full signature.
WDK header inlines (wdf*.h, wdm.h, ntstrsafe.h, ndis.h) are listed separately: they come from
WDK 7600 in the original and WDK 10 here. CRT/KMDF-stub/GS library code is not compared.
Struct/enum layouts are compared for every type declared in the repository's headers.
"""
import collections
import glob
import json
import os
import re
import struct
import sys

import pefile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CREW_SOURCES = re.compile(r"\\(tsii_[\w]+\.(cpp|c|h)|nuiouser\.h)$", re.I)
HEADER_INLINE = re.compile(r"\\(wdf\w*\.h|wdm\.h|ntddk\.h|ntstrsafe\.h|ndis\.h)$", re.I)
WDK_RENAMES = {"KzRaiseIrql": "KfRaiseIrql", "KzLowerIrql": "KfLowerIrql",
               "KzInitializeSpinLock": "KeInitializeSpinLock"}  # WDK 10 x86 header inline names
LIBRARY_CALLS = re.compile(r"^(__security_check_cookie|__report_rangecheckfailure|_?_?SEH_prolog4|_?_?SEH_epilog4|__chkstk|_RTC_)")
DISPATCHERS = {"bus": "TsiiBusEvtIoDeviceControl", "encoder": "TsiiEncoderEvtIoDeviceControl",
               "ndis": "MPQueryInformation"}
TITLES = {"bus": "tsii_bus.sys", "encoder": "tsii_encoder.sys", "ndis": "tsii_ndis.sys"}


def load_funcs_tsv(path):
    """rva -> (name, first, last, file)"""
    out = {}
    for line in open(path, encoding="utf-8", errors="replace"):
        p = line.rstrip("\n").split("\t")
        if len(p) < 6:
            continue
        out[int(p[0], 16)] = (p[2], p[3], p[4], p[5])
    return out


def classify(facts, tsv, base):
    """short name -> (class, function facts, source file)"""
    res = {}
    for name, f in facts["functions"].items():
        rva = f["ea"] - base
        src = tsv.get(rva, ("", "", "", ""))[3]
        if CREW_SOURCES.search(src):
            k = "crew"
        elif HEADER_INLINE.search(src):
            k = "inline"
        else:
            k = "library"
        key = f["short"]
        if key in res and res[key][0] == "crew":
            continue
        res[key] = (k, dict(f, decorated=name), src)
    return res


def norm_calls(calls):
    return [WDK_RENAMES.get(c, c) for c in calls if not LIBRARY_CALLS.match(c)]


def parse_types(path):
    types, cur = {}, None
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.rstrip("\n")
        if line.startswith(("struct ", "enum ")):
            kind, rest = line.split(" ", 1)
            name, size = rest.rsplit(" ", 1)
            cur = (kind, name)
            types.setdefault(cur, []).append([int(size), []])
        elif cur and line.startswith("  "):
            types[cur][-1][1].append(line.strip())
    return types


def repo_type_names():
    names = set()
    for p in glob.glob(os.path.join(ROOT, "**", "*.h"), recursive=True):
        if os.sep + "out" + os.sep in p:
            continue
        s = open(p, encoding="latin-1").read()
        names |= set(re.findall(r"\b(?:struct|enum|class|union)\s+(\w+)", s))
        names |= set(re.findall(r"}\s*(\w+)\s*[,;]", s))
    return names


def imports(pe):
    out = {}
    for d in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        out[d.dll.decode().lower()] = sorted(i.name.decode() if i.name else "#%d" % i.ordinal for i in d.imports)
    return out


def kmdf_bind(pe):
    base = pe.OPTIONAL_HEADER.ImageBase
    name = "KmdfLibrary".encode("utf-16-le")
    for sec in pe.sections:
        raw = sec.get_data()
        off = raw.find(name)
        if off < 0:
            continue
        va = base + sec.VirtualAddress + off
        for s2 in pe.sections:
            r2 = s2.get_data()
            p = r2.find(struct.pack("<I", va))
            if p >= 4:
                size, _, major, minor, build, count = struct.unpack_from("<IIIIII", r2, p - 4)
                if 0 < major < 3:
                    return "%d.%d.%d (FuncCount %d)" % (major, minor, build, count)
    return "not found"


def md_list(xs, n=6):
    xs = list(xs)
    s = ", ".join("`%s`" % x.replace("|", "\\|").replace("\n", "\\n")[:40] for x in xs[:n])
    return s + (" ..." if len(xs) > n else "")


def main():
    drv, stage = sys.argv[1], sys.argv[2]
    d = os.path.join(stage, drv)
    of = json.load(open(os.path.join(d, "orig_facts.json")))
    nf = json.load(open(os.path.join(d, "rebuilt_facts.json")))
    orig_sys = os.path.join(d, "tsii_%s.sys" % drv)
    new_sys = os.path.join(ROOT, "out", "tsii_%s" % drv, "tsii_%s.sys" % drv)
    ope, npe = pefile.PE(orig_sys), pefile.PE(new_sys)
    oc = classify(of, load_funcs_tsv(os.path.join(d, "pdb_funcs.tsv")), ope.OPTIONAL_HEADER.ImageBase)
    nc = classify(nf, load_funcs_tsv(os.path.join(d, "rebuilt_funcs.tsv")), npe.OPTIONAL_HEADER.ImageBase)

    rows, inl = [], []
    t = collections.Counter()
    for key, (k, o, src) in sorted(oc.items(), key=lambda kv: kv[1][1]["ea"]):
        if k == "library":
            continue
        n = nc.get(key)
        if k == "inline":
            inl.append((o["ea"], key, "present" if n else "inlined/absent"))
            t["inline"] += 1
            continue
        t["crew"] += 1
        file = src.rsplit("\\", 1)[-1]
        if n is None:
            rows.append((o["ea"], key, file, "**MISSING**", "", "", ""))
            t["missing"] += 1
            continue
        n = n[1]
        oc_, nc_ = norm_calls(o["calls"]), norm_calls(n["calls"])
        cm = collections.Counter(oc_) - collections.Counter(nc_)
        cp = collections.Counter(nc_) - collections.Counter(oc_)
        sm = collections.Counter(o["strings"]) - collections.Counter(n["strings"])
        sp = collections.Counter(n["strings"]) - collections.Counter(o["strings"])
        km = collections.Counter(o["consts"]) - collections.Counter(n["consts"])
        kp = collections.Counter(n["consts"]) - collections.Counter(o["consts"])
        calls_ok = not cm and not cp
        res = []
        if calls_ok:
            t["calls"] += 1
            if oc_ == nc_:
                t["order"] += 1
                res.append("calls =")
            else:
                res.append("calls = (order differs)")
        else:
            res.append("**calls differ**")
        if not sm and not sp:
            t["strings"] += 1
        else:
            res.append("**strings differ**")
        if not km and not kp:
            t["consts"] += 1
        else:
            res.append("consts differ")
        if o["decorated"] == n["decorated"]:
            t["decorated"] += 1
        else:
            res.append("name `%s` vs `%s`" % (o["decorated"], n["decorated"]))
        if calls_ok and not sm and not sp:
            t["match"] += 1
        diff = "; ".join(["-%s x%d" % kv for kv in sorted(cm.items())] + ["+%s x%d" % kv for kv in sorted(cp.items())])
        sd = ("-" + md_list(sm) if sm else "") + (" +" + md_list(sp) if sp else "")
        kd = ("-" + " ".join(sorted(km)) if km else "") + (" +" + " ".join(sorted(kp)) if kp else "")
        rows.append((o["ea"], key, file, ", ".join(res), diff, sd, kd[:120]))

    extra = sorted(k for k, v in nc.items() if v[0] == "crew" and k not in oc)

    # IOCTL / OID dispatch
    oi, ni = of.get("ioctls", {}), nf.get("ioctls", {})
    same_io = sum(1 for k in oi if ni.get(k) == oi[k])

    # types
    otypes = parse_types(os.path.join(d, "pdb_types.txt"))
    ntypes = parse_types(os.path.join(d, "rebuilt_types.txt"))
    mine = repo_type_names()
    trows = []
    tt = collections.Counter()
    for (kind, name), lays in sorted(otypes.items(), key=lambda kv: kv[0][1]):
        if name not in mine and name.lstrip("_") not in mine:
            continue
        lay = lays[0]
        if lay[0] == 0 and not lay[1]:
            continue          # forward declaration only
        tt["types"] += 1
        nl = ntypes.get((kind, name))
        if not nl:
            trows.append((name, lay[0], "-", "not in rebuilt PDB"))
            tt["absent"] += 1
            continue
        match = any(x[0] == lay[0] and x[1] == lay[1] for x in nl)
        if match:
            tt["same"] += 1
            trows.append((name, lay[0], nl[0][0], "identical"))
        else:
            n0 = nl[0]
            ofs = set(lay[1]) ^ set(n0[1])
            trows.append((name, lay[0], n0[0], "**differs**: " + md_list(sorted(ofs), 4)))
            tt["diff"] += 1

    out = open(os.path.join(ROOT, drv, "VERIFY.md"), "w", encoding="utf-8", newline="\n")
    p = lambda *a: print(*a, file=out)
    p("<!-- manual -->")
    p("# %s verification: original 1.0.9 vs rebuilt" % TITLES[drv])
    p("")
    p("Generated by `tools/verify.py` (run `tools/verify.sh`). Both images are loaded in IDA 9.4")
    p("with their PDBs (`tools/ida_facts.py`); functions are matched by their PDB name and")
    p("classified by the source file the PDB records for them. See the script header for the")
    p("rules; `docs/VERIFY_METHOD.md` explains the normalisations.")
    p("")
    p("| | count |")
    p("|---|---|")
    p("| functions in the 3D Crew's source files (original PDB) | %d |" % t["crew"])
    p("| ... missing from the rebuilt driver | %d |" % t["missing"])
    p("| ... same calls (multiset) | %d |" % t["calls"])
    p("| ... same calls in the same code order | %d |" % t["order"])
    p("| ... same string literals | %d |" % t["strings"])
    p("| ... same immediate constants | %d |" % t["consts"])
    p("| ... same decorated name (C++ signature / stdcall argument size) | %d |" % t["decorated"])
    p("| **... same calls and strings** | **%d** |" % t["match"])
    p("| functions only in the rebuilt driver | %d %s |" % (len(extra), md_list(extra, 10)))
    p("| WDK header inlines in the original (not compared) | %d |" % t["inline"])
    p("| driver struct/enum types compared | %d (identical %d, differ %d, absent %d) |" % (
        tt["types"], tt["same"], tt["diff"], tt["absent"]))
    p("| %s codes in the original dispatcher | %d (same handler in rebuilt: %d) |" % (
        "OID" if drv == "ndis" else "IOCTL", len(oi), same_io))
    p("")
    p("## %s dispatch (%s)" % ("OID" if drv == "ndis" else "IOCTL", DISPATCHERS[drv]))
    p("")
    p("Each code the dispatcher tests, with the first call made by the code that handles it.")
    p("")
    p("| code | original | rebuilt |")
    p("|---|---|---|")
    for k in sorted(set(oi) | set(ni), key=lambda x: int(x, 16)):
        p("| %s | %s | %s%s |" % (k, oi.get(k), ni.get(k), "" if oi.get(k) == ni.get(k) else " **DIFFERENT**"))
    p("")
    p("## PE comparison")
    p("")
    oim, nim = imports(ope), imports(npe)
    p("| | original | rebuilt |")
    p("|---|---|---|")
    p("| file size | %d | %d |" % (len(ope.__data__), len(npe.__data__)))
    p("| machine / subsystem | %#x / %d | %#x / %d |" % (ope.FILE_HEADER.Machine, ope.OPTIONAL_HEADER.Subsystem,
                                                         npe.FILE_HEADER.Machine, npe.OPTIONAL_HEADER.Subsystem))
    p("| image base | %#x | %#x |" % (ope.OPTIONAL_HEADER.ImageBase, npe.OPTIONAL_HEADER.ImageBase))
    p("| sections | %s | %s |" % (" ".join(s.Name.rstrip(b"\0").decode() for s in ope.sections),
                                 " ".join(s.Name.rstrip(b"\0").decode() for s in npe.sections)))
    p("| KMDF bind | %s | %s |" % (kmdf_bind(ope), kmdf_bind(npe)))
    p("")
    for dll in sorted(set(oim) | set(nim)):
        a, b = set(oim.get(dll, [])), set(nim.get(dll, []))
        p("* **%s**: %d common; only original: %s; only rebuilt: %s" % (
            dll, len(a & b), ", ".join(sorted(a - b)) or "-", ", ".join(sorted(b - a)) or "-"))
    p("")
    p("## Types (PDB layouts)")
    p("")
    p("Every struct/class/union/enum named in this repository's headers that the original PDB")
    p("describes; layout = size plus (offset, name, size, type) of every member.")
    p("")
    p("| type | original size | rebuilt size | result |")
    p("|---|---|---|---|")
    for r in trows:
        p("| %s | %s | %s | %s |" % r)
    p("")
    p("## Per function")
    p("")
    p("| address | function | source file | result | call differences (-original, +rebuilt) | string differences | constant differences |")
    p("|---|---|---|---|---|---|---|")
    for r in rows:
        p("| %#x | %s | %s | %s | %s | %s | %s |" % r)
    p("")
    p("## WDK header inlines")
    p("")
    p("Out-of-line copies of WDK header FORCEINLINE functions in the original (checked build).")
    p("")
    p("| address | function | rebuilt |")
    p("|---|---|---|")
    for r in inl:
        p("| %#x | %s | %s |" % r)
    out.close()
    print("verify.py: %s: crew %d, same calls+strings %d, missing %d, types %d/%d, codes %d/%d" % (
        drv, t["crew"], t["match"], t["missing"], tt["same"], tt["types"], same_io, len(oi)))


if __name__ == "__main__":
    main()
