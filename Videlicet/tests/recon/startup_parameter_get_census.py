"""Count how the engine answered the `BUILT_IN*<KIND>*<plugin>*PARAMETER GET` requests of a Viz Artist UI session (a run log of tools/artist-tcl/run_scene.ps1, -VerboseTraffic).

usage: python -I startup_parameter_get_census.py <run .err log>
The UI asks once per plugin at startup (the container editor, the geometry / shader / device editors build their generated editors from the answers). A line
`[artist] > <n> { ... }` is an answer, `[artist] > <n> ERROR <n ...PARAMETER GET > : ...` an error (the text after `:` says why).
"""
import collections
import re
import sys

asked = {}
answers = {}
for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = re.match(r"\[artist\] < (-?\d+) (BUILT_IN\*(\w+)\*(.+?)\*PARAMETER GET)\s*$", line)
    if m:
        asked[m.group(1)] = (m.group(3), m.group(4))
        continue
    m = re.match(r"\[artist\] > (-?\d+) (.*)$", line)
    if m and m.group(1) in asked and m.group(1) not in answers:
        answers[m.group(1)] = m.group(2)
ok = collections.Counter()
bad = collections.Counter()
reasons = collections.Counter()
names = collections.defaultdict(list)
for n, (kind, name) in asked.items():
    a = answers.get(n, "")
    if a.startswith("ERROR"):
        bad[kind] += 1
        why = a.split(" : ", 1)[-1][:90]
        reasons[re.sub(r"BUILT_IN\*\w+\*\S+\*PARAMETER GET", "<...>", why)] += 1
        names[why[:40]].append(name)
    else:
        ok[kind] += 1
print("asked %d: answered %d (%s), errors %d (%s)" % (len(asked), sum(ok.values()), dict(ok), sum(bad.values()), dict(bad)))
for r, c in reasons.most_common():
    print("  %3d  %s" % (c, r))
for k, v in names.items():
    print("  %s: %s" % (k, ", ".join(sorted(v)[:60])))
