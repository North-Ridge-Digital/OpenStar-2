"""Re-score finished preview_compare.py runs with the current scoring rules, without rendering again.

For each row of <run>/<unit>/report.csv this reads the engine preview and the middle panel of the saved
side-by-side image (our render at the chosen best time, already resized to the preview size) and recomputes
rgb, alpha-free drawn_mad and missing with preview_compare.premultiplied/score's arithmetic. The best time is
kept as the run chose it. Writes <run>/<unit>/report_rescored.csv. An interrupted run (no report.csv) is read from its <run>.log.
usage: python preview_rescore.py <unit viz directory> <run>/<unit> [...]
"""
import csv
import os
import re
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import preview_compare as pc  # noqa: E402


def main():
    viz = sys.argv[1]
    scenes_root = os.path.join(viz, "data", "scene")
    for out in sys.argv[2:]:
        report = os.path.join(out, "report.csv")
        if os.path.exists(report):
            rows = list(csv.DictReader(open(report, encoding="utf-8")))
        else:
            # An interrupted run writes no report: take the scored scenes from its progress log
            # (<run>.log beside <run>\<unit>, lines "[i/n] scene: rgb=... t=...").
            log = os.path.normpath(out).rsplit(os.sep, 1)[0] + ".log"
            rows = []
            for line in open(log, encoding="utf-8", errors="replace"):
                m = re.match(r"\[\d+/\d+\] (.+?): rgb=([\d.]+) .* t=([\d.]+)", line)
                if m:
                    rows.append({"scene": m.group(1), "status": "ok", "rgb": m.group(2), "best_time": m.group(3),
                                 "drawn_mad": "", "missing": ""})
        for r in rows:
            if r["status"] != "ok":
                continue
            tag = re.sub(r"[\\/]", "__", r["scene"])
            sbs = os.path.join(out, "sbs", tag + ".png")
            preview = Image.open(os.path.join(scenes_root, r["scene"] + "_ScenePreview.jpg")).convert("RGBA")
            canvas = Image.open(sbs).convert("RGB")
            w, h = preview.size
            ours = canvas.crop((w, 0, 2 * w, h)).convert("RGBA")
            size = (max(1, w // 4), max(1, h // 4))  # preview_compare main: the scoring grid
            rgb, _alpha, drawn_mad, missing, struct = pc.score(preview, ours, size)
            r["rgb_before_rescore"] = r["rgb"]
            r["rgb"], r["drawn_mad"], r["missing"] = "%.2f" % rgb, "%.2f" % drawn_mad, "%.2f" % missing
        keys = list(rows[0].keys()) + ([] if "rgb_before_rescore" in rows[0] else ["rgb_before_rescore"])
        with open(os.path.join(out, "report_rescored.csv"), "w", newline="", encoding="utf-8") as f:
            wr = csv.DictWriter(f, fieldnames=keys, extrasaction="ignore")
            wr.writeheader()
            wr.writerows(rows)
        print(out, len(rows))


if __name__ == "__main__":
    main()
