"""Verify the narration module against the units' own derived data (read-only).

  python narration_verify.py --unit "<unit root>\\Program Files (x86)" --cli build\\videlicet_narration.exe [--docs N]

A "unit base" is the folder holding TWC\\i2 and vizrt\\viz (Program Files (x86) of an i2 drive). Reads only:
  * <base>\\TWC\\i2\\Data\\DAL\\DailyForecast and CurrentObservations (SQLite, opened mode=ro&immutable=1):
    the stored <vocalSeq> of every record, written by the unit's own AudioCodeParser, against the
    module's sequence list for the same vocal code (seqs);
  * <base>\\TWC\\i2\\Data\\DAL\\Derived*VocalClips: the stored vocalClips lengths and audioCodes against
    the module's clip selection;
  * <base>\\TWC\\i2\\Volatile\\RenderControlDocs\\presentation-*.xml: every LocalDaypartCompositeFcstAudio
    audioCode with its vocalClip0..2Length, and every LocalObsAudio (OT<temp>:OX<iconCodeVar>) with its
    lengths, against the module's lengths.
Writes nothing but the optional --json report.
"""
import argparse
import base64
import glob
import json
import os
import re
import sqlite3
import subprocess
import sys
import xml.etree.ElementTree as ET
import zlib


def unpack(xml, comp):
    if not comp:
        return xml if isinstance(xml, str) else xml.decode("utf-8", "replace")
    raw = base64.b64decode(xml)
    return zlib.decompress(raw[4:], -15).decode("utf-8", "replace")


def dal_rows(path):
    c = sqlite3.connect("file:%s?mode=ro&immutable=1" % path.replace("\\", "/"), uri=True)
    for key, comp, xml in c.execute("select key, compressed, xml from datarecords"):
        yield key, unpack(xml, comp)


def batch(cli, managed, audio_root, jobs):
    """jobs: [(kind, code)] -> [json]"""
    if not jobs:
        return []
    text = "".join("%s\t%s\n" % j for j in jobs)
    p = subprocess.run([cli, "batch", "--managed", managed, "--audio-root", audio_root], input=text.encode(),
                       capture_output=True, check=True)
    out = [json.loads(l) for l in p.stdout.decode().splitlines() if l.strip()]
    if len(out) != len(jobs):
        raise RuntimeError("batch answered %d of %d" % (len(out), len(jobs)))
    return out


def stored_seqs(el):
    return [(a.get("code"), [c.get("path") for c in a.findall("audioClip")]) for a in el.findall("audioSeq")]


def mine(res):
    return [(s["code"], s["clips"]) for s in res["seqs"]]


def verify_seqs(cli, base, report):
    managed = os.path.join(base, "TWC", "i2", "Managed")
    audio = os.path.join(base, "vizrt", "viz", "data", "audio")
    dal = os.path.join(base, "TWC", "i2", "Data", "DAL")
    jobs, stored, where = [], [], []
    for key, xml in dal_rows(os.path.join(dal, "DailyForecast")):
        try:
            root = ET.fromstring(xml)
        except ET.ParseError:
            continue
        for vl in root.iter("vocalLocal"):
            code = vl.findtext("vocalCd") or ""
            if not code:
                continue
            jobs.append(("composite", code))
            stored.append(stored_seqs(vl.find("vocalSeq")))
            where.append(("DailyForecast", key, vl.get("locValDay"), vl.get("locValTm")))
    for key, xml in dal_rows(os.path.join(dal, "CurrentObservations")):
        try:
            root = ET.fromstring(xml)
        except ET.ParseError:
            continue
        vs = root.find("vocalSeq")
        code = root.findtext("observation/vocal_key") or ""
        if vs is None or not code:
            continue
        jobs.append(("observation", code))
        stored.append(stored_seqs(vs))
        where.append(("CurrentObservations", key, "", ""))
    results = batch(cli, managed, audio, jobs)
    bad = []
    for job, st, res, w in zip(jobs, stored, results, where):
        if mine(res) != st:
            bad.append({"where": w, "code": job[1], "stored": st, "mine": mine(res)})
    unique = len(set(jobs))
    report["seq_parity"] = {"records": len(jobs), "unique_codes": unique, "mismatches": len(bad), "examples": bad[:5]}
    print("vocalSeq parity: %d records (%d unique codes), %d mismatches" % (len(jobs), unique, len(bad)))
    for b in bad[:3]:
        print("   ", b)


def verify_derived(cli, base, report):
    managed = os.path.join(base, "TWC", "i2", "Managed")
    audio = os.path.join(base, "vizrt", "viz", "data", "audio")
    dal = os.path.join(base, "TWC", "i2", "Data", "DAL")
    kinds = {"DerivedObsVocalClips": "observation", "DerivedDaypartFcstVocalClips": "daypart",
             "DerivedDaypartCompositeFcstVocalClips": "composite", "HeadlineVocalClips": "headline"}
    jobs, rows = [], []
    for table, kind in kinds.items():
        path = os.path.join(dal, table)
        if not os.path.exists(path):
            continue
        for key, xml in dal_rows(path):
            r = ET.fromstring(xml)
            code = r.findtext("vocalCd")
            clips = [(int(v.get("index")), v.get("duration")) for v in r.iter("vocalClip")]
            groups = [[a.text for a in g.findall("audioCode")] for g in r.iter("audioCodes")]
            jobs.append((kind, code))
            rows.append((table, key, clips, groups))
    results = batch(cli, managed, audio, jobs)
    ok = 0
    bad = []
    for (table, key, clips, groups), res in zip(rows, results):
        got = [(c["index"], c["length"]) for c in res["clips"]]
        gg = [c["codes"] for c in res["clips"]]
        if got == clips and gg == groups:
            ok += 1
        else:
            bad.append({"table": table, "key": key, "want": clips, "got": got, "wantGroups": groups, "gotGroups": gg})
    report["derived_rows"] = {"rows": len(rows), "exact": ok, "mismatches": bad}
    print("derived DAL rows: %d, exact (lengths and audioCodes): %d" % (len(rows), ok))
    for b in bad:
        print("   ", b)


def verify_docs(cli, base, limit, report):
    managed = os.path.join(base, "TWC", "i2", "Managed")
    audio = os.path.join(base, "vizrt", "viz", "data", "audio")
    docs = sorted(glob.glob(os.path.join(base, "TWC", "i2", "Volatile", "RenderControlDocs", "presentation-*.xml")))
    if limit:
        docs = docs[:limit]
    jobs, want, src = [], [], []
    seen = set()
    for f in docs:
        text = open(f, encoding="utf-8", errors="ignore").read()
        for m in re.finditer(r"<(LocalDaypartCompositeFcstAudio|LocalObsAudio)>(.*?)</\1>", text, re.S):
            kind, body = m.groups()
            lengths = tuple(re.findall(r"<vocalClip%dLength>([^<]*)</vocalClip%dLength>" % (i, i), body)[0:1] for i in range(3))
            lengths = tuple(x[0] if x else None for x in lengths)
            if kind == "LocalDaypartCompositeFcstAudio":
                code = re.search(r"<audioCode>([^<]*)</audioCode>", body)
                if not code or not code.group(1):
                    continue
                job = ("composite", code.group(1))
            else:
                t = re.search(r"<temp>([^<]*)</temp>", body)
                ic = re.search(r"<iconCodeVar>([^<]*)</iconCodeVar>", body)
                if not t or not ic:
                    continue
                job = ("observation", "OT%s:OX%s" % (t.group(1), ic.group(1)))
            sig = (job, lengths)
            if sig in seen:
                continue
            seen.add(sig)
            jobs.append(job)
            want.append(lengths)
            src.append(os.path.basename(f))
    results = batch(cli, managed, audio, jobs)
    exact = 0
    bad = []
    for job, w, res, s in zip(jobs, want, results, src):
        got = tuple(c["length"] for c in res["clips"])
        got = got + (None,) * (3 - len(got))
        if tuple(w) == got:
            exact += 1
        else:
            bad.append({"doc": s, "job": job, "saved": w, "mine": got, "error": res["error"], "missing": res["missing"][:3]})
    report["doc_lengths"] = {"docs": len(docs), "distinct_records": len(jobs), "exact": exact, "mismatches": len(bad), "examples": bad[:10]}
    print("saved documents: %d docs, %d distinct (code, lengths) records, exact: %d, mismatches: %d" % (len(docs), len(jobs), exact, len(bad)))
    for b in bad[:8]:
        print("   ", b)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True, help="Program Files (x86) folder of the unit drive")
    ap.add_argument("--cli", required=True)
    ap.add_argument("--docs", type=int, default=0, help="limit documents (0 = all)")
    ap.add_argument("--json")
    ap.add_argument("--skip-seqs", action="store_true")
    a = ap.parse_args()
    rep = {"unit": a.unit}
    if not a.skip_seqs:
        verify_seqs(a.cli, a.unit, rep)
    verify_derived(a.cli, a.unit, rep)
    verify_docs(a.cli, a.unit, a.docs, rep)
    if a.json:
        json.dump(rep, open(a.json, "w"), indent=1)
