"""Run smoke.ps1 (32-bit PowerShell) against the original and the rebuilt libtsiinet and diff.

usage: python -I compare.py [--orig DIR] [--rebuilt DIR] [--out FILE]
--orig defaults to G:\\OS2-stage\\libtsii\\netrun\\orig, filled with copies of the original
libtsiinet.dll (E:\\Program Files (x86)\\TWC\\i2), libtsii*.dll and the VC10 debug CRT
(E:\\Windows\\SysWOW64). Nothing on E: is modified.
"""
import argparse, difflib, os, shutil, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
ap = argparse.ArgumentParser()
ap.add_argument("--orig", default=r"G:\OS2-stage\libtsii\netrun\orig")
ap.add_argument("--rebuilt", default=os.path.join(here, "..", "src", "libtsiinet", "bin", "Release"))
ap.add_argument("--out")
a = ap.parse_args()
os.makedirs(a.orig, exist_ok=True)
for src in [r"E:\Program Files (x86)\TWC\i2\libtsiinet.dll"] + [os.path.join(r"E:\Windows\SysWOW64", f) for f in
            ["libtsii.dll", "libtsii-hd.dll", "libtsii-jr.dll", "msvcr100d.dll", "msvcp100d.dll"]]:
    if not os.path.isfile(os.path.join(a.orig, os.path.basename(src))):
        shutil.copy2(src, a.orig)
ps = os.path.join(os.environ["SystemRoot"], "SysWOW64", "WindowsPowerShell", "v1.0", "powershell.exe")
cases = ["bad-permission", "bad-inputsource", "nocard-board", "hd-board", "hd-boardinfo", "hd-switcher-ctor", "enums"]


def run(d):
    out = []
    for c in cases:
        p = subprocess.run([ps, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", os.path.join(here, "smoke.ps1"),
                            "-Dir", os.path.abspath(d), "-Case", c], capture_output=True, text=True, timeout=120)
        out += p.stdout.strip().splitlines()
    return out


o, r = run(a.orig), run(a.rebuilt)
text = "\n".join(o) + "\n\n" + ("rebuilt: identical\n" if o == r else
        "rebuilt differs:\n" + "\n".join(difflib.unified_diff(o, r, "original", "rebuilt", lineterm="")) + "\n")
print(text)
if a.out:
    open(a.out, "w", encoding="utf-8").write(text)
sys.exit(0 if o == r else 1)
