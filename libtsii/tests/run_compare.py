"""Run tsiitest against the original and the rebuilt DLLs and compare the transcripts.

usage: python -I run_compare.py [--orig DIR] [--rebuilt DIR] [--out FILE]

--orig     directory holding the original libtsii.dll, libtsii-hd.dll, libtsii-jr.dll and the VC10
           debug CRT (msvcr100d.dll, msvcp100d.dll) they import. Default G:\\OS2-stage\\libtsii\\testrun\\orig,
           filled from E:\\Windows\\SysWOW64 if missing (copies; the unit image is never modified).
--rebuilt  directory with the rebuilt DLLs (default ..\\bin\\Release).
Each mode runs in its own process (the libraries keep process-wide state).
"""
import argparse, os, shutil, subprocess, sys, difflib

here = os.path.dirname(os.path.abspath(__file__))
ap = argparse.ArgumentParser()
ap.add_argument("--orig", default=r"G:\OS2-stage\libtsii\testrun\orig")
ap.add_argument("--rebuilt", default=os.path.join(here, "..", "bin", "Release"))
ap.add_argument("--exe", default=os.path.join(here, "tsiitest", "bin", "Release", "tsiitest.exe"))
ap.add_argument("--out", default=None)
a = ap.parse_args()

unit = r"E:\Windows\SysWOW64"
os.makedirs(a.orig, exist_ok=True)
for f in ["libtsii.dll", "libtsii-hd.dll", "libtsii-jr.dll", "msvcr100d.dll", "msvcp100d.dll"]:
    if not os.path.isfile(os.path.join(a.orig, f)):
        shutil.copy2(os.path.join(unit, f), a.orig)

scenarios = ["noconfig", "env-nocard", "setplatform-nocard", "setplatform-bogus-nohd",
             "setplatform-i2xd-nojr", "setplatform-i2hd"]


def run(args, cwd, timeout=120):
    try:
        p = subprocess.run([a.exe] + args, capture_output=True, text=True, timeout=timeout, cwd=cwd)
        out = p.stdout.replace(a.orig, "<dir>").replace(os.path.abspath(a.rebuilt), "<dir>")
        return out.rstrip("\n").splitlines() + ([f"[exit {p.returncode}]"] if p.returncode else [])
    except subprocess.TimeoutExpired:
        return ["[timeout]"]


def both(label, mk):
    o = run(mk(a.orig), here)
    r = run(mk(os.path.abspath(a.rebuilt)), here)
    same = o == r
    return label, same, o, r


rows = []
rows.append(("layout (header only)", True, run(["layout"], here), None))
for dll in ["libtsii.dll", "libtsii-hd.dll", "libtsii-jr.dll"]:
    rows.append(both(f"exports {dll}", lambda d, dll=dll: ["exports", os.path.join(d, dll)]))
rows.append(both("hdinfo libtsii-hd.dll", lambda d: ["hdinfo", os.path.join(d, "libtsii-hd.dll")]))
for s in scenarios:
    rows.append(both(f"dispatch {s}", lambda d, s=s: ["dispatch", d, s]))
for m in ["vitc", "queue", "rpc"]:
    rows.append((f"{m} (original libtsii-jr.dll at PDB addresses vs reconstructed source)", None,
                 run([m, os.path.join(a.orig, "libtsii-jr.dll")], here, timeout=1800), None))

lines = []
for label, same, o, r in rows:
    status = "identical" if same else ("DIFFERENT" if same is False else "in-process comparison")
    lines.append(f"### {label}: {status}")
    lines.append("```")
    lines += o
    if same is False:
        lines.append("--- rebuilt:")
        lines += list(difflib.unified_diff(o, r, "original", "rebuilt", lineterm=""))
    lines.append("```")
    lines.append("")
text = "\n".join(lines) + "\n"
print(text)
if a.out:
    open(a.out, "w", encoding="utf-8").write(text)
bad = [l for l, s, _, _ in rows if s is False]
sys.exit(1 if bad else 0)
