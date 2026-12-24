"""Explain which Azul products the scenario activates, and why the others are inactive (read-only).

usage: python azul_plan_explain.py <unit-root> <hd|sd> <record_index.pkl> [group]
"""
import os
import pickle
import re
import sys
import types
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import azul_playlist_video as A  # noqa: E402

unit_root, expect, pkl = sys.argv[1], sys.argv[2], sys.argv[3]
group = sys.argv[4] if len(sys.argv) > 4 else "Main"
args = types.SimpleNamespace(expect=expect, theme=None, unit_root=unit_root, pool=None, width=None, height=None, aspect=None)
A.configure(args)
idx = pickle.load(open(pkl, "rb"))["idx"]
A.SCENARIO["have_types"] |= {t for (t, k) in idx if k.startswith(A.SCENARIO["location"])}
rules = A.Rules(idx)
root = os.path.join(A.CFG.managed, "Products", A.CFG.group, "Azul", group)


def text(code):
    s = ET.tostring(code, encoding="unicode")
    s = re.sub(r'<Function name="(\w+)"[^>]*>', r"\1(", s)
    s = re.sub(r"</Function>", ")", s)
    s = re.sub(r'<Field name="(\w+)" source="(\w+)"[^>]*/>', r"\2.\1", s)
    s = re.sub(r"<Literal[^>]*><Value>([^<]*)</Value></Literal>", r"'\1'", s)
    return re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", s)).strip()


counts = {"active": 0, "inactive": 0}
for fn in sorted(os.listdir(root)):
    if fn.endswith("_DfltCfg.xml") or not fn.endswith(".xml"):
        continue
    tr = ET.parse(os.path.join(root, fn)).getroot()
    verdict = "no-rule"
    for i, rule in enumerate(tr.iter("Rule")):
        pp, code = rule.find("PlaylistProps"), rule.find("Code")
        if pp is None or code is None:
            continue
        if rules.ev(code):
            verdict = f"rule{i} active={pp.get('active')} prio={pp.get('priority')} dur={pp.get('duration')} :: {text(code)[:90]}"
            break
    counts["active" if "active=true" in verdict else "inactive"] += 1
    print(f"{fn[:-4]:34s} {verdict}")
print(counts, "unevaluated:", sorted(rules.unknown))
