#!/usr/bin/env python3
"""Regression check: the Artist-template probe of completion_metrics.py is order independent.

Runs completion_metrics.py twice on the same unit, once in its own template order and once shuffled with a fixed seed (--shuffle-seed), each in a
work directory of its own, and compares the class of every template and the verdict of every Artist script. Any state a template leaves behind
(a camera switched to EXTERNAL, a layer's object, a saved scene) must not reach another template: the probe resets to its start state after every
template that is not a read (Probe.reset). Exit status 1 and the differences when the two runs disagree.

usage: probe_order_check.py --work <dir> [--seed 12345] [--cache <dir with plugins.json, probe_controller*.*, scripts.json, sweeps.json, save, save_sd>]
                            -- <the completion_metrics.py arguments other than --out / --work / --shuffle-seed>
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CACHED = ["plugins.json", "probe_controller.json", "probe_controller_trace.tsv", "scripts.json", "sweeps.json", "save", "save_sd"]


def verdicts(md_path):
    md = open(md_path, encoding="utf-8").read()
    out = {}
    for line in md.split("### 2a.")[1].split("\n## ")[0].splitlines():
        m = re.match(r"\| `(.+?)\.itk` \| ([^|]+) \|", line)
        if m:
            out[m.group(1)] = m.group(2).strip()
    return out


def run(work, cache, seed, rest):
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work)
    for name in CACHED if cache else []:
        src = os.path.join(cache, name)
        if os.path.isdir(src):
            shutil.copytree(src, os.path.join(work, name))
        elif os.path.isfile(src):
            shutil.copy2(src, work)
    cmd = [sys.executable, "-I", os.path.join(HERE, "completion_metrics.py"), "--out", os.path.join(work, "COMPLETION_METRICS.md"), "--work", work] + rest
    if seed is not None:
        cmd += ["--shuffle-seed", str(seed)]
    subprocess.run(cmd, check=True)
    probe = json.load(open(os.path.join(work, "probe_artist.json"), encoding="utf-8"))
    return {t: r.get("class") for t, r in probe["results"].items()}, verdicts(os.path.join(work, "COMPLETION_METRICS.md")), probe.get("resets")


def main():
    argv = sys.argv[1:]
    rest = argv[argv.index("--") + 1:] if "--" in argv else []
    own = argv[:argv.index("--")] if "--" in argv else argv
    ap = argparse.ArgumentParser()
    ap.add_argument("--work", required=True)
    ap.add_argument("--seed", type=int, default=12345)
    ap.add_argument("--cache")
    a = ap.parse_args(own)
    classes_a, scripts_a, resets_a = run(os.path.join(a.work, "ordered"), a.cache, None, rest)
    classes_b, scripts_b, resets_b = run(os.path.join(a.work, "shuffled"), a.cache, a.seed, rest)
    template_diff = sorted(t for t in set(classes_a) | set(classes_b) if classes_a.get(t) != classes_b.get(t))
    script_diff = sorted(s for s in set(scripts_a) | set(scripts_b) if scripts_a.get(s) != scripts_b.get(s))
    print("templates: %d, differing classes: %d; scripts: %d, differing verdicts: %d; resets %s / %s"
          % (len(classes_a), len(template_diff), len(scripts_a), len(script_diff), resets_a, resets_b))
    for t in template_diff:
        print("  template %r: %s (ordered) vs %s (shuffled, seed %d)" % (t, classes_a.get(t), classes_b.get(t), a.seed))
    for s in script_diff:
        print("  script %s: %s vs %s" % (s, scripts_a.get(s), scripts_b.get(s)))
    return 1 if script_diff or template_diff else 0


if __name__ == "__main__":
    sys.exit(main())
