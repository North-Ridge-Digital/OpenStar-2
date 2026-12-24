"""Which products carry narration (read-only survey of a unit's scene folder).

  python narration_products.py "D:\\Program Files (x86)\\vizrt\\viz\\data\\scene" [--json out.json]

A product narrates when its _SceneRefs.xml has a data reference whose dataType is one of the *Audio record
types (the data view supplies vocalClip0..2 / vocalClip0..2Length) and its _SceneLayout.xml has an
<Audio> entry bound to that reference by refName (the I2Audio plugin's start/end frame, track, truncate, mode).
"""
import argparse
import collections
import json
import os
import xml.etree.ElementTree as ET

AUDIO_TYPES = {"LocalObsAudio", "LocalDaypartFcstAudio", "LocalDaypartCompositeFcstAudio", "LocalHeadlineAudio",
               "LocalSingleClipAudio", "LocalBulletinCrawlAudio"}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("scene_root")
    ap.add_argument("--json")
    a = ap.parse_args()
    rows = []
    for dp, _, files in os.walk(a.scene_root):
        for f in files:
            if not f.endswith("_SceneRefs.xml"):
                continue
            refs_path = os.path.join(dp, f)
            try:
                refs = ET.parse(refs_path).getroot()
            except ET.ParseError:
                continue
            found = [(r.get("name"), r.get("dataType")) for r in refs.iter("Ref") if r.get("dataType") in AUDIO_TYPES]
            if not found:
                continue
            layout_path = refs_path[:-len("_SceneRefs.xml")] + "_SceneLayout.xml"
            audio = []
            if os.path.exists(layout_path):
                try:
                    lay = ET.parse(layout_path).getroot()
                    audio = [dict(x.attrib) for x in lay.iterfind("Audio/Audio")]
                except ET.ParseError:
                    pass
            product = os.path.relpath(refs_path, a.scene_root)[:-len("_SceneRefs.xml")]
            rows.append({"product": product, "refs": [{"name": n, "dataType": t} for n, t in found], "audio": audio})
    rows.sort(key=lambda r: r["product"])
    by_type = collections.Counter(t["dataType"] for r in rows for t in r["refs"])
    for r in rows:
        print("%-62s %s" % (r["product"], ", ".join("%s x%d" % (k, v) for k, v in collections.Counter(t["dataType"] for t in r["refs"]).items())))
    print(by_type)
    if a.json:
        json.dump(rows, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    main()
