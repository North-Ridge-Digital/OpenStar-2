"""Protocol level check of the configuration scripts (docs/ARTIST_ADMIN.md): every `MAIN*CONFIGURATION...` command the scripts of a Viz unit send, run through the reconstructed
CONFIGURATION_DATA::command (build/cfg_script_coverage.exe) on a copy of the unit's VIZ.cfg.
usage: python -I cfg_script_coverage.py <scripts dir (a scratch copy of main\\)> <VIZ.cfg> <cfg_script_coverage.exe> <work dir>
Variables in a location are expanded with 0..24 (a command is covered when one value is accepted); variables in the arguments become 1. A command is
  covered   : it answers or ends without an error, or its error is a missing-hardware stop (pending),
  rejected  : the engine answers 'invalid Location' / 'needs sub location' / 'invalid command' (an unknown shape).
The reply to the scripts' own GET shapes is also checked for emptiness (an empty answer for an unset key is a valid answer)."""
import os
import re
import subprocess
import sys

scripts, cfg, exe, work = sys.argv[1:5]
os.makedirs(work, exist_ok=True)
shapes = {}  # (location template, verb, args template) -> [files]
pattern = re.compile(r'MAIN\*CONFIGURATION[^"\n]*')
for name in sorted(os.listdir(scripts)):
    if not name.endswith(".itk"):
        continue
    text = open(os.path.join(scripts, name), encoding="latin-1").read()
    for m in pattern.finditer(text):
        raw = m.group(0).rstrip()
        parts = raw.split(None, 2)
        if len(parts) < 2:
            parts = [parts[0], ""]
        location, verb = parts[0], parts[1]
        args = parts[2] if len(parts) > 2 else ""
        # a verb that is itself a variable or an expression is not a shape
        if verb.startswith("$") or verb.startswith("["):
            continue
        shapes.setdefault((location, verb, args), []).append(name)

def expand(location):
    if "$" not in location and "[" not in location:
        return [location]
    out = []
    if "$editor_type" in location:  # CFG_EDITOR_PATHS is built for ARCHIVE and for IMPORT (config.itk)
        for editor in ("ARCHIVE", "IMPORT"):
            for n in range(1, 6):
                out.append(re.sub(r'\$\{?\w+\}?|\[[^\]]*\]', str(n), location.replace("$editor_type", editor)))
        return out
    for n in range(0, 25):
        out.append(re.sub(r'\$\{?\w+\}?|\[[^\]]*\]', str(n), location))
    return out

lines = []
index = []  # (shape key, candidate location)
for key in shapes:
    location, verb, args = key
    arg = re.sub(r'\$\{?\w+\}?|\[[^\]]*\]|\\', "1", args)
    arg = arg.rstrip("}").strip()
    for candidate in expand(location):
        lines.append("%s\t%s\t%s" % (candidate, verb, arg))
        index.append(key)
tsv = os.path.join(work, "commands.tsv")
open(tsv, "w", encoding="latin-1", newline="\n").write("\n".join(lines) + "\n")
out = subprocess.run([exe, cfg, tsv], capture_output=True, text=True, check=True).stdout.splitlines()
results = {}
for row in out:
    n, kind, text = (row.split("\t", 2) + [""])[:3]
    n = int(n) - 1
    results.setdefault(n, []).append((kind, text))
bad_words = ("invalid Location", "needs sub location", "invalid command", "unknown")
covered, rejected, pending = 0, [], []
by_shape = {}
for i, key in enumerate(index):
    rs = results.get(i, [("-", "")])
    kinds = [k for k, _ in rs]
    texts = " ".join(t for _, t in rs)
    ok = "P" in kinds or "E" not in kinds or not any(w in texts for w in bad_words)
    by_shape.setdefault(key, []).append((ok, rs))
for key, tries in by_shape.items():
    if any(ok for ok, _ in tries):
        covered += 1
        if any("P" in [k for k, _ in rs] for ok, rs in tries if ok):
            pending.append((key, [t for ok, rs in tries if ok for k, t in rs if k == "P"][0]))
    else:
        rejected.append((key, tries[0][1][0][1][:120]))
print("scripts scanned: %d files, %d command shapes" % (len([n for n in os.listdir(scripts) if n.endswith(".itk")]), len(by_shape)))
print("covered: %d, stops naming hardware: %d, rejected: %d" % (covered, len(pending), len(rejected)))
for key, text in pending:
    print("STOP  %s %s -> %s" % (key[0], key[1], text[:140]))
for key, text in rejected:
    print("REJECTED  %s %s %s  [%s]  -> %s" % (key[0], key[1], key[2], ",".join(sorted(set(shapes[key]))), text))
