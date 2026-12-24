"""Re-rank preview_compare.py results by where Videlicet actually draws.

Previews are editor back-buffer grabs, so they also contain whatever other
layers the designer had loaded (the Back scene, the logo bug). Those make the
plain premultiplied-RGB score large even for correct renders. This pass reads
the saved side-by-side images (preview | ours | diff) and reports:
  drawn_mad  mean abs RGB diff over pixels where our render has content
             (luma > 8): wrong content we draw, robust to missing back layers
  missing    fraction of preview content pixels (luma > 8) where ours is black
usage: python preview_rank.py renders/preview-compare/L
"""
import csv
import os
import sys

import numpy as np
from PIL import Image


def main():
    out = sys.argv[1]
    rows = list(csv.DictReader(open(os.path.join(out, "report.csv"), encoding="utf-8")))
    for r in rows:
        r["drawn_mad"] = r["missing"] = ""
        if r["status"] != "ok":
            continue
        tag = r["scene"].replace("\\", "__").replace("/", "__")
        path = os.path.join(out, "sbs", tag + ".png")
        if not os.path.exists(path):
            continue
        sbs = np.asarray(Image.open(path).convert("RGB"), dtype=np.float32)
        w = sbs.shape[1] // 3
        preview, ours = sbs[:, :w], sbs[:, w:2 * w]
        lum = lambda a: a @ np.array([0.299, 0.587, 0.114], dtype=np.float32)
        ours_on = lum(ours) > 8
        prev_on = lum(preview) > 8
        if ours_on.any():
            r["drawn_mad"] = f"{float(np.abs(preview - ours)[ours_on].mean()):.2f}"
        if prev_on.any():
            r["missing"] = f"{float((prev_on & ~ours_on).sum() / prev_on.sum()):.3f}"
    fields = list(rows[0].keys())
    with open(os.path.join(out, "report_ranked.csv"), "w", newline="", encoding="utf-8") as f:
        wtr = csv.DictWriter(f, fieldnames=fields)
        wtr.writeheader()
        wtr.writerows(sorted(rows, key=lambda r: -float(r["drawn_mad"] or 0)))
    ok = [r for r in rows if r["drawn_mad"]]
    print(f"{len(ok)} ranked; report_ranked.csv sorted by drawn_mad")
    for r in sorted(ok, key=lambda r: -float(r["drawn_mad"]))[:30]:
        print(f"{float(r['drawn_mad']):7.2f} missing={r['missing']} rgb={r['rgb']} t={r['best_time']} {r['scene']}")


if __name__ == "__main__":
    main()
