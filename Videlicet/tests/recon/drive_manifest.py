"""Read-only manifest of mounted IntelliStar unit drives.

Walks each given root with os.scandir, never follows symlinks or junctions
(reparse points are counted and skipped), never writes under the roots, and
aggregates file count, bytes and oldest/newest mtime per directory down to
--depth levels. Output is one CSV per root plus a summary.json in --out.

    python tests/recon/drive_manifest.py --root <unit roots verified by content, never the fan-built unit> --out renders\\drive-manifest

Identify units by content, not letter: the summary records VIZ.cfg
output_system and the pool image count when a Viz install is found.
"""
import argparse
import csv
import json
import os
import stat
import sys
import time

SKIP_TOP = {"$recycle.bin", "system volume information", "recycler", "found.000"}


def is_reparse(entry):
    try:
        st = entry.stat(follow_symlinks=False)
    except OSError:
        return True
    attrs = getattr(st, "st_file_attributes", 0)
    return entry.is_symlink() or bool(attrs & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400))


def walk(root, depth_limit):
    agg = {}  # relative dir path (depth-limited) -> [count, bytes, oldest, newest]
    reparse = []
    errors = 0

    def add(key, size, mtime):
        a = agg.setdefault(key, [0, 0, None, None])
        a[0] += 1
        a[1] += size
        a[2] = mtime if a[2] is None or mtime < a[2] else a[2]
        a[3] = mtime if a[3] is None or mtime > a[3] else a[3]

    stack = [(root, ())]
    while stack:
        path, parts = stack.pop()
        try:
            it = os.scandir(path)
        except OSError:
            errors += 1
            continue
        with it:
            for e in it:
                if not parts and e.name.lower() in SKIP_TOP:
                    continue
                if is_reparse(e):
                    reparse.append(os.path.join(path, e.name))
                    continue
                try:
                    if e.is_dir(follow_symlinks=False):
                        stack.append((e.path, parts + (e.name,)))
                    else:
                        st = e.stat(follow_symlinks=False)
                        # credit the file to every ancestor prefix within depth_limit
                        for d in range(0, min(len(parts), depth_limit) + 1):
                            add("\\".join(parts[:d]), st.st_size, st.st_mtime)
                except OSError:
                    errors += 1
    return agg, reparse, errors


def probe_viz(root):
    info = {}
    for rel in ("Program Files\\vizrt\\viz", "Program Files (x86)\\vizrt\\viz"):
        viz = os.path.join(root, rel)
        cfg = os.path.join(viz, "VIZ.cfg")
        if os.path.isfile(cfg):
            info["viz"] = rel
            try:
                with open(cfg, "r", errors="replace") as f:
                    for line in f:
                        if "output_system" in line:
                            info["output_system"] = line.strip()
                            break
            except OSError:
                pass
    return info


def fmt(ts):
    return time.strftime("%Y-%m-%d", time.gmtime(ts)) if ts else ""


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", nargs="+", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--depth", type=int, default=3)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    summary = {}
    for root in a.root:
        label = root.rstrip("\\/").replace(":", "")
        t0 = time.time()
        agg, reparse, errors = walk(root, a.depth)
        path = os.path.join(a.out, f"{label}.csv")
        with open(path, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["path", "files", "bytes", "oldest_utc", "newest_utc"])
            for k in sorted(agg):
                c, b, o, n = agg[k]
                w.writerow([k or ".", c, b, fmt(o), fmt(n)])
        total = agg.get("", [0, 0, None, None])
        summary[root] = {
            "files": total[0], "bytes": total[1], "reparse_points_skipped": reparse[:50],
            "reparse_count": len(reparse), "scan_errors": errors,
            "seconds": round(time.time() - t0, 1), **probe_viz(root),
        }
        print(root, summary[root]["files"], "files", summary[root]["bytes"], "bytes", flush=True)
    with open(os.path.join(a.out, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, indent=2)


if __name__ == "__main__":
    sys.exit(main())
