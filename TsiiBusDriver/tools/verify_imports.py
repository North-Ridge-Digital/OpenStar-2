"""PE-level comparison of the rebuilt TSII_BUS.sys with the original (imports, KMDF binding).

    python tools/verify_imports.py <rebuilt.sys> [original.sys]    -> markdown on stdout

The original defaults to the path in PROVENANCE.json.
"""
import json
import os
import struct
import sys

import pefile

HERE = os.path.dirname(os.path.abspath(__file__))


def imports(pe):
    out = {}
    for d in getattr(pe, "DIRECTORY_ENTRY_IMPORT", []):
        out[d.dll.decode().lower()] = sorted(i.name.decode() if i.name else "#%d" % i.ordinal for i in d.imports)
    return out


def kmdf_bind(pe):
    """WDF_BIND_INFO {ULONG Size; PWCHAR Component; ULONG Major, Minor, Build; ULONG FuncCount; ...}"""
    base = pe.OPTIONAL_HEADER.ImageBase
    data = pe.__data__
    name = "KmdfLibrary".encode("utf-16-le")
    for sec in pe.sections:
        raw = sec.get_data()
        off = raw.find(name)
        while off >= 0:
            va = base + sec.VirtualAddress + off
            needle = struct.pack("<Q", va)
            for s2 in pe.sections:
                r2 = s2.get_data()
                p = r2.find(needle)
                if p >= 8:
                    size, = struct.unpack_from("<I", r2, p - 8)
                    major, minor, build, count = struct.unpack_from("<IIII", r2, p + 8)
                    if 0 < major < 3 and size < 0x100:
                        return "%d.%d (FuncCount %d)" % (major, minor, count)
            off = raw.find(name, off + 2)
    return "not found"


def main():
    rebuilt = sys.argv[1]
    if len(sys.argv) > 2:
        original = sys.argv[2]
    else:
        prov = json.load(open(os.path.join(HERE, "..", "PROVENANCE.json")))
        original = prov["assemblies"][0]["original"]
    o, n = pefile.PE(original, fast_load=False), pefile.PE(rebuilt, fast_load=False)
    oi, ni = imports(o), imports(n)
    print("")
    print("## PE comparison")
    print("")
    print("| | original | rebuilt |")
    print("|---|---|---|")
    print("| file size | %d | %d |" % (len(o.__data__), len(n.__data__)))
    print("| machine / subsystem | %#x / %d | %#x / %d |" % (o.FILE_HEADER.Machine, o.OPTIONAL_HEADER.Subsystem,
                                                         n.FILE_HEADER.Machine, n.OPTIONAL_HEADER.Subsystem))
    print("| image base | %#x | %#x |" % (o.OPTIONAL_HEADER.ImageBase, n.OPTIONAL_HEADER.ImageBase))
    print("| sections | %s | %s |" % (" ".join(s.Name.rstrip(b"\0").decode() for s in o.sections),
                                     " ".join(s.Name.rstrip(b"\0").decode() for s in n.sections)))
    print("| KMDF bind version | %s | %s |" % (kmdf_bind(o), kmdf_bind(n)))
    print("")
    print("### Imports")
    print("")
    for dll in sorted(set(oi) | set(ni)):
        a, b = set(oi.get(dll, [])), set(ni.get(dll, []))
        print("* **%s**: %d common; only original: %s; only rebuilt: %s" % (
            dll, len(a & b), ", ".join(sorted(a - b)) or "-", ", ".join(sorted(b - a)) or "-"))


if __name__ == "__main__":
    main()
