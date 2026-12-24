"""Compare the export table (ordinal, name) of every rebuilt image with its original.

Originals: PROVENANCE.json ("native" and "assemblies" entries with "original").
Rebuilt:   bin/Release/<name>.evp|.dll, bin/Release/managed/<name>.dll, or the newest <name>.<ext> under src/ (managed builds).
usage: python tests/compare_exports.py   -> table; exit 1 on any difference or missing build.
"""
import json, os, sys
import pefile

repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
prov = json.load(open(os.path.join(repo, "PROVENANCE.json")))


def exports(path):
    pe = pefile.PE(path, fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    if not hasattr(pe, "DIRECTORY_ENTRY_EXPORT"):
        return []
    return [(e.ordinal, e.name.decode() if e.name else None) for e in pe.DIRECTORY_ENTRY_EXPORT.symbols]


def rebuilt(name, ext):
    for sub in ("", "managed"):
        p = os.path.join(repo, "bin", "Release", sub, name + ext)
        if os.path.exists(p):
            return p
    best = None
    for d, _, fs in os.walk(os.path.join(repo, "src")):
        if os.sep + "obj" in d:
            continue
        for f in fs:
            if f.lower() == (name + ext).lower():
                q = os.path.join(d, f)
                if best is None or os.path.getmtime(q) > os.path.getmtime(best):
                    best = q
    return best


bad = 0
items = [(n["plugin"], n["original"]) for n in prov["native"]]
items += [(a["assembly"], a["original"]) for a in prov.get("assemblies", []) if a["assembly"] not in dict(items)]
for name, orig in items:
    ext = os.path.splitext(orig)[1]
    new = rebuilt(name, ext)
    eo = exports(orig)
    if not new:
        print("%-30s %3d exports  NOT BUILT" % (name, len(eo)))
        bad += 1
        continue
    en = exports(new)
    if eo == en:
        print("%-30s %3d exports  identical" % (name, len(eo)))
    else:
        bad += 1
        print("%-30s DIFFERENT  missing %s  extra %s" % (name, sorted(set(eo) - set(en)), sorted(set(en) - set(eo))))
print(f"{len(items)} images, {bad} not identical")
sys.exit(1 if bad else 0)
