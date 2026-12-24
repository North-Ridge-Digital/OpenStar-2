"""Summarizes the icons.tsv of artist_icon_check: scene counts by exact-pixel fraction and the mean absolute error.
usage: python icon_stats.py <icons.tsv> [<icons.tsv> ...]"""
import csv
import sys

for path in sys.argv[1:]:
    rows = [r for r in csv.DictReader(open(path, encoding="utf-8"), delimiter="\t") if not r["error"]]
    errors = sum(1 for r in csv.DictReader(open(path, encoding="utf-8"), delimiter="\t") if r["error"])
    n = len(rows)
    if not n:
        print(path, "no rows")
        continue
    exact = [float(r["exact"]) for r in rows]
    mean = [float(r["mean_abs"]) for r in rows]
    bins = [(1.0, "identical"), (0.99, ">=99% pixels"), (0.95, ">=95%"), (0.90, ">=90%"), (0.5, ">=50%"), (0.0, "<50%")]
    counts = {}
    for e in exact:
        for limit, label in bins:
            if e >= limit:
                counts[label] = counts.get(label, 0) + 1
                break
    print(path, "scenes", n, "errors", errors, "mean exact fraction %.4f" % (sum(exact) / n), "mean abs diff %.3f" % (sum(mean) / n))
    print("   ", ", ".join("%s: %d" % (label, counts.get(label, 0)) for _, label in bins))
