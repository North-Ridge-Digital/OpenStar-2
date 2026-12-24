"""Differential behaviour test: run each scenario against the original and the rebuilt plugin
inside tests/bin/viz.exe (vizhost) and compare the two traces.

For every native plugin a generated "basic" scenario runs first (registration, instance
creation with defaults, every export once, a changed-callback per parameter, a dump of the
instance block); tests/scenarios/<Plugin>*.scn add plugin-specific cases.

usage: python tests/run_compare.py [Plugin ...]   -> prints a table, writes tests/results/*.txt
exit code 1 when any trace differs or a run fails.
"""
import difflib, glob, json, os, subprocess, sys

here = os.path.dirname(os.path.abspath(__file__))
repo = os.path.dirname(here)
host = os.path.join(here, "bin", "viz.exe")
orig_dir = r"G:\OS2-stage\viz-plugins\orig-745"
rebuilt_dir = os.path.join(repo, "bin", "Release")
results = os.path.join(here, "results")
os.makedirs(results, exist_ok=True)

prov = json.load(open(os.path.join(repo, "PROVENANCE.json")))
natives = [n["plugin"] for n in prov["native"] if n.get("harness", True)]
no_dump = {n["plugin"] for n in prov["native"] if not n.get("basic_dump", True)}
only = set(sys.argv[1:])

# I2RoadLabelManager imports shapelib.dll, which ships next to viz.exe. Without it on PATH both
# builds fail to load identically, which would prove nothing.
viz_dir = r"E:\Program Files (x86)\vizrt\viz"
env = dict(os.environ, PATH=viz_dir + os.pathsep + os.environ.get("PATH", ""))

BASIC = """load
new
call PLUGIN_GUI_STATUS
{changed}
call PLUGIN_EXEC_PER_FIELD
call PLUGIN_EXEC_ACTION 1
call PLUGIN_SAVE
dump
call PLUGIN_CLEANUP_FUNCTION
"""


def run(plugin_path, scn, out):
    p = subprocess.run([host, plugin_path, scn, out], capture_output=True, text=True, timeout=60, env=env)
    return p.returncode, open(out, encoding="latin-1").read() if os.path.exists(out) else p.stdout + p.stderr


rows, failed = [], 0
for P in natives:
    if only and P not in only:
        continue
    orig = os.path.join(orig_dir, P + ".evp")
    new = os.path.join(rebuilt_dir, P + ".evp")
    if not os.path.exists(new):
        rows.append((P, "-", "not built"))
        failed += 1
        continue
    # basic scenario: one changed-callback per registered parameter (count from a first run)
    probe = os.path.join(results, P + ".probe.scn")
    open(probe, "w").write("load\n")
    _, tr = run(orig, probe, os.path.join(results, P + ".probe.txt"))
    nparams = sum(1 for l in tr.splitlines() if l.strip().startswith("evRegisterParameter"))
    basic = os.path.join(results, P + ".basic.scn")
    text = BASIC.format(changed="\n".join(f"changed {i}" for i in range(nparams)))
    if P in no_dump:
        text = text.replace("dump\n", "")
    open(basic, "w").write(text)
    scns = [basic] + sorted(glob.glob(os.path.join(here, "scenarios", P + ".scn")) + glob.glob(os.path.join(here, "scenarios", P + ".*.scn")))
    for scn in scns:
        tag = os.path.splitext(os.path.basename(scn))[0]
        ro, to = run(orig, scn, os.path.join(results, tag + ".orig.txt"))
        rn, tn = run(new, scn, os.path.join(results, tag + ".rebuilt.txt"))
        calls = sum(1 for l in to.splitlines() if l.startswith("  "))
        if ro == rn and to == tn:
            rows.append((P, tag, f"identical ({calls} host calls)"))
        else:
            failed += 1
            d = list(difflib.unified_diff(to.splitlines(), tn.splitlines(), "original", "rebuilt", lineterm="", n=2))
            open(os.path.join(results, tag + ".diff"), "w").write("\n".join(d) + "\n")
            rows.append((P, tag, f"DIFFERENT (exit {ro}/{rn}, {len([l for l in d if l[:1] in '+-'])} diff lines)"))
for r in rows:
    print("%-30s %-40s %s" % r)
print(f"{len(rows)} scenario runs, {failed} not identical")
sys.exit(1 if failed else 0)
