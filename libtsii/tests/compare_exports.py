"""Compare `dumpbin /exports` of the original and rebuilt DLLs (ordinal + decorated name).

usage: python -I compare_exports.py [--orig DIR] [--rebuilt DIR] [--out FILE]
dumpbin is located through vswhere (newest VS with the VC tools); nothing is hard-coded.
"""
import argparse, glob, os, re, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
ap = argparse.ArgumentParser()
ap.add_argument("--orig", default=r"E:\Windows\SysWOW64")
ap.add_argument("--rebuilt", default=os.path.join(here, "..", "bin", "Release"))
ap.add_argument("--out", default=None)
a = ap.parse_args()

vswhere = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
                       "Microsoft Visual Studio", "Installer", "vswhere.exe")
vs = subprocess.run([vswhere, "-latest", "-products", "*", "-requires",
                     "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                    capture_output=True, text=True).stdout.strip()
if not vs:  # an instance still being modified is reported only with -all
    vs = subprocess.run([vswhere, "-all", "-products", "*", "-property", "installationPath"],
                        capture_output=True, text=True).stdout.strip().splitlines()[0]
dumpbin = sorted(glob.glob(os.path.join(vs, "VC", "Tools", "MSVC", "*", "bin", "Hostx64", "x86", "dumpbin.exe")))[-1]


def exports(path):
    out = subprocess.run([dumpbin, "/nologo", "/exports", path], capture_output=True, text=True).stdout
    rows = {}
    for line in out.splitlines():
        m = re.match(r"^\s+(\d+)\s+[0-9A-F]+\s+[0-9A-F]{8}\s+(\S+)", line)
        if m:
            rows[m.group(2)] = int(m.group(1))
    return rows


lines = []
ok = True
for dll in ["libtsii.dll", "libtsii-hd.dll", "libtsii-jr.dll"]:
    o = exports(os.path.join(a.orig, dll))
    r = exports(os.path.join(a.rebuilt, dll))
    missing = sorted(set(o) - set(r))
    extra = sorted(set(r) - set(o))
    moved = sorted(n for n in set(o) & set(r) if o[n] != r[n])
    lines.append(f"### {dll}: original {len(o)} exports, rebuilt {len(r)}; "
                 f"missing {len(missing)}, extra {len(extra)}, ordinal differences {len(moved)}")
    for n in missing:
        lines.append(f"- missing @{o[n]} {n}")
    for n in extra:
        lines.append(f"- extra   @{r[n]} {n}")
    for n in moved:
        lines.append(f"- ordinal {n}: original @{o[n]}, rebuilt @{r[n]}")
    lines.append("")
    ok = ok and not (missing or extra or moved)
text = "\n".join(lines)
print(text)
if a.out:
    open(a.out, "w", encoding="utf-8").write(text + "\n")
sys.exit(0 if ok else 1)
