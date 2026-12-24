"""Print the window / scene / sequence structure of saved i2 RenderControl documents (read-only).

usage: python doc_windows.py <RenderControlDocs dir> [glob pattern] [max docs]
"""
import glob
import os
import sys
import xml.etree.ElementTree as ET

rc = sys.argv[1]
pattern = sys.argv[2] if len(sys.argv) > 2 else "presentation-*.xml"
limit = int(sys.argv[3]) if len(sys.argv) > 3 else 3
for f in sorted(glob.glob(os.path.join(rc, pattern)))[:limit]:
    r = ET.parse(f).getroot()
    lp = r.find("LoadPlaylist")
    if lp is None:
        continue
    pp = lp.find("PlaylistParameters")
    print("==", os.path.basename(f), "total", lp.get("totalDuration"), "flavor", pp.findtext("Flavor"),
          "dur", pp.findtext("Duration"), "iter", pp.findtext("Iteration"), "reload", pp.findtext("ReloadAndRepeat"))
    for w in lp.findall("Window"):
        sc = {s.get("id"): s.get("path") for s in w.find("Scenes")}
        seq = [(sc[x.get("sceneId")].split("\\")[-1], x.get("duration")) for x in w.find("SceneSequence")]
        print("  window", w.attrib, "scenes", len(sc), "seq", seq[:6], "..." if len(seq) > 6 else "")
