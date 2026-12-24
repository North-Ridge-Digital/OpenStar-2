"""Tally drop-in gaps from i2_rendercontrol_replay.py runs.

usage: python i2_replay_tally.py <run-dir> [<run-dir> ...]
Each run dir holds transcript.jsonl (from the replay) and serve.log (serve's
stderr with --verbose). Prints command-family counts and every distinct error,
pending, stored-without-callback and controller-side failure, most frequent first.
"""
import collections
import json
import os
import re
import sys


def template(cmd):
    c = re.sub(r"^T\d\d:\d\d:\d\d:\d\d ", "T<tc> ", cmd)
    c = re.sub(r"SCENE\*[^\s*]+", "SCENE*<s>", c)
    c = re.sub(r"\*TREE\*[^\s*]+", "*TREE*<p>", c)
    c = re.sub(r"GEOM\*#\d+", "GEOM*#<n>", c)
    c = re.sub(r"\$[^\s*]+", "$<ev>", c)
    c = re.sub(r"#\d+", "#<n>", c)
    c = re.sub(r"(\b(SET|ADD|DELETE)\b).*$", r"\1 <v>", c)
    c = re.sub(r"\b\d+(\.\d+)?\b", "N", c)
    return c.strip()


def message(text):
    t = re.sub(r"<[^<>]*>", "<..>", text)
    t = re.sub(r"SCENE\*[^\s*]+", "SCENE*<s>", t)
    t = re.sub(r"\b\d+(\.\d+)?\b", "N", t)
    return t.strip()


def main():
    families = collections.Counter()
    gaps = collections.Counter()
    examples = {}
    for run in sys.argv[1:]:
        tr = os.path.join(run, "transcript.jsonl")
        for line in open(tr, encoding="utf-8"):
            rec = json.loads(line)
            if rec["k"] == "pair":
                c, a = rec["x"]["c"], rec["x"]["a"]
                fam = template(c)
                families[fam] += 1
                if "ERROR" in a:
                    key = ("answer-error", fam, message(a.split(":", 1)[-1] if " : " in a else a))
                    gaps[key] += 1
                    examples.setdefault(key, f"{c}  =>  {a}")
            elif rec["k"] == "ctl-error":
                key = ("controller", "", message(rec["x"]))
                gaps[key] += 1
                examples.setdefault(key, rec["x"])
        log = os.path.join(run, "serve.log")
        if not os.path.exists(log):
            continue
        for line in open(log, encoding="utf-8", errors="replace"):
            line = line.rstrip("\n")
            if not line.startswith("[videlicet] "):
                continue
            body = line[len("[videlicet] "):]
            m = re.match(r"^(error|pending:.*?) <(.*)>(.*)$", body)
            if m:
                kind = "serve-error" if m[1] == "error" else "serve-pending"
                key = (kind, template(m[2]), message(m[1] + m[3]))
            elif "without" in body and "callback" in body:
                key = ("serve-stored", "", message(body))
            elif body.startswith("load: "):
                key = ("serve-load", "", message(body))
            else:
                key = ("serve-log", "", message(body))
            gaps[key] += 1
            examples.setdefault(key, body)
    print("== command families sent by the controller port ==")
    for fam, n in families.most_common():
        print(f"{n:6d}  {fam}")
    print("\n== gaps (most frequent first) ==")
    for key, n in gaps.most_common():
        kind, fam, msg = key
        print(f"{n:6d}  [{kind}] {fam}  {msg}")
        print(f"        e.g. {examples[key][:300]}")


if __name__ == "__main__":
    main()
