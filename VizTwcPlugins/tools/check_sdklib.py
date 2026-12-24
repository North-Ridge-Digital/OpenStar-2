"""Check that the SDK's evPluginLib.lib is the library TWC linked: compare every evPluginLib
function found (by its PDB name) in an original plugin with the same function in the vendored
lib's COFF objects, byte for byte, with relocation fields masked.

usage: python tools/check_sdklib.py <evPluginLib.lib> <plugin.evp> <decomp_native/<P>/<P>.json>
"""
import json, struct, sys
import pefile


def ar_members(data):
    pos = 8
    while pos + 60 <= len(data):
        hdr = data[pos:pos + 60]
        size = int(hdr[48:58].decode().strip())
        name = hdr[0:16].decode("latin-1").strip()
        yield name, data[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)


def coff_functions(obj):
    """-> {mangled name: (bytes, set(masked offsets))} for functions in code sections."""
    if len(obj) < 20:
        return {}
    machine, nsec, _, symptr, nsym, opt, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    if machine != 0x14C or symptr == 0:
        return {}
    secs = []
    for i in range(nsec):
        o = 20 + opt + 40 * i
        name, vsize, va, rawsize, rawptr, relptr, _, nrel, _, ch = struct.unpack_from("<8sIIIIIIHHI", obj, o)
        raw = obj[rawptr:rawptr + rawsize] if rawptr else b""
        rel = set()
        for r in range(nrel):
            ro, _, _ = struct.unpack_from("<IIH", obj, relptr + 10 * r)
            rel.update(range(ro, ro + 4))
        secs.append((name, raw, rel, ch))
    strtab = symptr + 18 * nsym
    syms, i = [], 0
    while i < nsym:
        o = symptr + 18 * i
        nm = obj[o:o + 8]
        if nm[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", nm, 4)[0]
            nm = obj[strtab + off:obj.index(b"\0", strtab + off)]
        else:
            nm = nm.rstrip(b"\0")
        value, secno, typ, cls, naux = struct.unpack_from("<IhHBB", obj, o + 8)
        if secno > 0 and (typ >> 4) == 2:   # function
            syms.append((secno, value, nm.decode("latin-1")))
        i += 1 + naux
    out = {}
    for secno, value, nm in syms:
        name, raw, rel, ch = secs[secno - 1]
        ends = sorted(v for s, v, _ in syms if s == secno and v > value) + [len(raw)]
        end = ends[0]
        out[nm] = (raw[value:end], {x - value for x in rel if value <= x < end})
    return out


lib, plugin, js = sys.argv[1:4]
funcs = {}
for name, data in ar_members(open(lib, "rb").read()):
    funcs.update(coff_functions(data))
# IDA's JSON carries demangled names: demangle the lib's names with llvm-undname (WSL).
import subprocess
mangled = [n for n in funcs if n.startswith("?")]
r = subprocess.run(["wsl", "-d", "trivalent", "--", "llvm-undname-19"], input="\n".join(mangled) + "\n",
                   capture_output=True, text=True)
dem = [l for l in r.stdout.splitlines() if l.strip()]
pairs = [(dem[k + 1].strip(), dem[k].strip()) for k in range(0, len(dem) - 1, 2)]
for d_, m_ in pairs:
    if m_ in funcs:
        funcs[d_] = funcs[m_]
for n in [n for n in funcs if not n.startswith("?")]:
    funcs[n.lstrip("_")] = funcs[n]
pe = pefile.PE(plugin)
base = pe.OPTIONAL_HEADER.ImageBase
d = json.load(open(js))
same = differ = 0
for f in d["functions"]:
    nm = f["demangled"]
    cands = [nm, nm.lstrip("_")]
    hit = next((funcs[c] for c in cands if c in funcs), None)
    if not hit:
        continue
    code, mask = hit
    size = f["end"] - f["start"]
    mine = pe.get_data(f["start"] - base, size)
    n = min(len(code.rstrip(b"\xcc")), size)
    # the lib function may carry trailing padding; the plugin's IDA range may stop earlier
    ok = all(mine[k] == code[k] for k in range(n) if k not in mask)
    if ok:
        same += 1
    else:
        differ += 1
        print("DIFF", f["demangled"])
print(f"{same} evPluginLib functions identical (relocations masked), {differ} different")
