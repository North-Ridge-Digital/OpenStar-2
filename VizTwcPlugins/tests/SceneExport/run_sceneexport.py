"""Differential tests for the scene-export family (see README.md in this directory).

1. vizhost: tests/SceneExport/scenarios/<Plugin>.<name>.scn run against the original and the
   rebuilt I2SceneExport.evp / I2PathRename.evp. The C++/CLI plugins need ISceneExport.dll and
   SharpSceneExport.dll in the application base, so each side runs in its own copy of
   tests/bin/viz.exe under G:\\OS2-stage\\sceneexport-test\\vizhost\\<side>\\ next to the matching
   managed pair (original pair from G:\\OS2-stage\\viz-plugins\\orig-745, rebuilt from bin\\Release\\managed).
   The gcroot<I2SceneExporter^> slot of the instance dump holds a GC handle value and is masked.
2. SharpSceneExportCompare: the same harness exe runs once beside the original and once beside the
   rebuilt ISceneExport.dll/SharpSceneExport.dll against an in-memory fake scene; the files it
   writes (SceneRefs/SceneLayout/SceneDataGraph after two saves, SceneDump, SceneDump (Full))
   and its call trace are compared after masking the Export element's timestamp/user/host and the output directory.

usage: python tests/SceneExport/run_sceneexport.py      (exit 1 when anything differs)
Needs bin/Release/{I2SceneExport,I2PathRename}.evp, bin/Release/managed/*.dll, tests/bin/viz.exe
and the dotnet SDK. Scratch output goes to G:\\OS2-stage\\sceneexport-test; result diffs to
tests/SceneExport/results/.
"""
import difflib, glob, os, re, shutil, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(os.path.dirname(here))
stage = r"G:\OS2-stage\sceneexport-test"
orig_dir = r"G:\OS2-stage\viz-plugins\orig-745"
results = os.path.join(here, "results")
os.makedirs(results, exist_ok=True)

SIDES = {
    "orig": {"evp": orig_dir, "managed": orig_dir},
    "rebuilt": {"evp": os.path.join(repo, "bin", "Release"), "managed": os.path.join(repo, "bin", "Release", "managed")},
}
MANAGED = ["ISceneExport.dll", "SharpSceneExport.dll"]
# offset of gcroot<I2SceneExporter^> in the instance block (I2SceneExport.h / I2PathRename.h)
GCROOT = {"I2SceneExport": 544, "I2PathRename": 536}

rows, failed = [], 0


def side_dir(kind, side):
    d = os.path.join(stage, kind, side)
    if os.path.isdir(d):
        shutil.rmtree(d)
    os.makedirs(d)
    for name in MANAGED:
        shutil.copy(os.path.join(SIDES[side]["managed"], name), d)
    return d


def compare(tag, a, b):
    global failed
    if a == b:
        rows.append((tag, "identical"))
        return
    failed += 1
    d = list(difflib.unified_diff(a.splitlines(), b.splitlines(), "original", "rebuilt", lineterm="", n=2))
    open(os.path.join(results, tag + ".diff"), "w", encoding="utf-8").write("\n".join(d) + "\n")
    rows.append((tag, "DIFFERENT (%d diff lines)" % len([l for l in d if l[:1] in "+-"])))


# ---------------------------------------------------------------- 1. vizhost
hosts = {}
for side in SIDES:
    d = side_dir("vizhost", side)
    shutil.copy(os.path.join(repo, "tests", "bin", "viz.exe"), d)
    hosts[side] = d

for scn in sorted(glob.glob(os.path.join(here, "scenarios", "*.scn"))):
    tag = os.path.splitext(os.path.basename(scn))[0]
    plugin = tag.split(".")[0]
    traces = {}
    for side in SIDES:
        out = os.path.join(results, tag + "." + side + ".txt")
        p = subprocess.run([os.path.join(hosts[side], "viz.exe"), os.path.join(SIDES[side]["evp"], plugin + ".evp"), scn, out],
                           cwd=hosts[side], capture_output=True, text=True, timeout=120)
        text = open(out, encoding="latin-1").read() if os.path.exists(out) else p.stdout + p.stderr
        off = 2 * GCROOT[plugin]
        text = re.sub(r"^(> dump )(\S+)$", lambda m: m.group(1) + m.group(2)[:off] + "gggggggg" + m.group(2)[off + 8:], text, flags=re.M)
        traces[side] = "exit %d\n" % p.returncode + text
    compare("vizhost." + tag, traces["orig"], traces["rebuilt"])

# ---------------------------------------------------------------- 2. SharpSceneExport
proj = os.path.join(here, "SharpSceneExportCompare", "SharpSceneExportCompare.csproj")
b = subprocess.run(["dotnet", "build", proj, "-c", "Release", "-nologo", "-v:q"], capture_output=True, text=True)
if b.returncode != 0:
    print(b.stdout + b.stderr)
    sys.exit(1)
build = os.path.join(stage, "build")
outs = {}
for side in SIDES:
    d = side_dir("harness", side)
    for f in glob.glob(os.path.join(build, "SharpSceneExportCompare.*")):
        shutil.copy(f, d)
    out = os.path.join(stage, "out", side)
    if os.path.isdir(out):
        shutil.rmtree(out)
    p = subprocess.run([os.path.join(d, "SharpSceneExportCompare.exe"), out], capture_output=True, text=True, timeout=300)
    files = {}
    for f in sorted(os.listdir(out)):
        t = open(os.path.join(out, f), encoding="utf-8-sig").read()
        t = t.replace(out, "<OUT>")
        t = re.sub(r'(timestamp|user|host)="[^"]*"', r'\1="<masked>"', t)
        files[f] = t
    files["exit"] = str(p.returncode) + "\n" + p.stdout + p.stderr
    outs[side] = files

names = sorted(set(outs["orig"]) | set(outs["rebuilt"]))
for f in names:
    compare("harness." + f, outs["orig"].get(f, "<missing>"), outs["rebuilt"].get(f, "<missing>"))
    open(os.path.join(results, "harness." + f + ".orig.txt"), "w", encoding="utf-8").write(outs["orig"].get(f, "<missing>"))

for r in rows:
    print("%-55s %s" % r)
print("%d comparisons, %d not identical" % (len(rows), failed))
sys.exit(1 if failed else 0)
