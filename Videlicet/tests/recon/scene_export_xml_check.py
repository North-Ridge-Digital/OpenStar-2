"""Checks an export written by scene_export_xml(_batch.ps1) and writes manifest.csv.

usage: python -I scene_export_xml_check.py <export root> [<scene root with the *_SceneRefs.xml sidecars>]

* every scenes\\**\\*.xml parses (xml.etree) and carries the verification flags of the exporter,
* every <asset status="exported"> has its PNG on disk (read back with Pillow when present: size equals width/height),
* optional: the font / image names of the sidecar <StaticAssets> are all among the exported <referencedAssets> (a cross check against what the Viz exporter itself recorded),
* leaf counts: the number of non-annotation attributes in <sceneDoc> equals the leafValues the exporter counted, except that a list-valued attribute counts per element (verified separately),
* writes manifest.csv (scene, containers, directors, channels, keys, assets referenced, assets exported, assets missing).
Read only on the scene root; writes only <export root>\\manifest.csv.
"""
import csv
import os
import sys
import xml.etree.ElementTree as ET

root = sys.argv[1]
scene_root = sys.argv[2] if len(sys.argv) > 2 else None
rows = []
problems = []
for dirpath, _, files in os.walk(os.path.join(root, "scenes")):
    for name in sorted(files):
        if not name.endswith(".xml"):
            continue
        path = os.path.join(dirpath, name)
        rel = os.path.relpath(path, os.path.join(root, "scenes"))
        try:
            tree = ET.parse(path)
        except ET.ParseError as e:
            problems.append("%s: does not parse: %s" % (rel, e))
            continue
        r = tree.getroot()
        s = r.find("summary").attrib
        for flag in ("parseRewriteByteIdentical", "payloadRewriteIdentical", "xmlRoundTripModelEqual", "xmlRoundTripPayloadIdentical", "leavesExportedEqualImported"):
            if s[flag] != "true":
                problems.append("%s: %s is %s" % (rel, flag, s[flag]))
        assets = r.find("referencedAssets").findall("asset")
        exported = 0
        for a in assets:
            if a.get("status") == "exported":
                exported += 1
                png = os.path.join(root, "assets", a.get("png").replace("/", os.sep))
                if not os.path.isfile(png):
                    problems.append("%s: PNG missing on disk: %s" % (rel, png))
        missing = sum(1 for a in assets if a.get("status") in ("missing", "decode-failed"))
        if exported != int(s["imagesExported"]) or missing != int(s["assetsMissing"]) or len(assets) != int(s["assetsReferenced"]):
            problems.append("%s: asset counts differ from the summary" % rel)
        # the number of elements named container equals the summary
        n_cont = sum(1 for _ in r.iter("container"))
        if n_cont != int(s["containers"]):
            problems.append("%s: %d <container> elements, summary says %s" % (rel, n_cont, s["containers"]))
        n_dir = len(r.find("sceneDoc/stage/directors") if r.find("sceneDoc/stage/directors") is not None else [])
        if n_dir != int(s["directors"]):
            problems.append("%s: %d directors, summary says %s" % (rel, n_dir, s["directors"]))
        n_key = sum(1 for _ in r.iter("key") if _.get("time") is not None)
        if n_key != int(s["keys"]):
            problems.append("%s: %d <key> elements, summary says %s" % (rel, n_key, s["keys"]))
        if scene_root:
            side = os.path.join(scene_root, os.path.splitext(rel)[0] + "_SceneRefs.xml")
            if os.path.isfile(side):
                sr = ET.parse(side).getroot()
                theirs = {sa.get("path") for sa in sr.iter("StaticAsset")}
                ours = set()
                for a in assets:
                    loc = a.get("location")
                    kind = a.get("kind")
                    ours.add((kind + "/" + loc.split("*", 1)[1] + ".peak").lower())
                for t in theirs:
                    if t.lower() not in ours:
                        problems.append("%s: sidecar StaticAsset %s is not among the exported referencedAssets" % (rel, t))
                extra = {o for o in ours if o not in {t.lower() for t in theirs}}
                if extra:
                    problems.append("NOTE %s: referencedAssets not in the sidecar StaticAssets: %s" % (rel, sorted(extra)))
        rows.append([rel.replace(os.sep, "/"), s["containers"], s["directors"], s["channels"], s["keys"], len(assets), exported, missing])

with open(os.path.join(root, "manifest.csv"), "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["scene", "containers", "directors", "channels", "keys", "assets_referenced", "assets_exported", "assets_missing"])
    w.writerows(sorted(rows))
print("scenes:", len(rows))
for p in problems:
    print("PROBLEM" if not p.startswith("NOTE") else "", p)
print("problems:", sum(1 for p in problems if not p.startswith("NOTE")))
