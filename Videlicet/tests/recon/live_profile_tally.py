"""Per-product frame-time and drop tally from a `serve --window` log made with
VIDELICET_WINDOW_PROFILE=1 (one `[prof]` line per field).

A "product" is the set of on-air scenes of a field (layer:scene, random suffix
stripped). Fields with no scene on air are reported as `-` (idle).

usage: live_profile_tally.py serve.log [serve2.log ...] [--skip-idle] [--jitter] [--causes] [--phases] [--oneline]
"""
import re
import sys
from collections import defaultdict

LINE = re.compile(r"^\[prof\] f=(\d+) t=([\d.]+) late=(-?[\d.]+) eng=([\d.]+) r=(-?[\d.]+)(?: sys=([\d.]+) temo=([\d.]+) rnd=([\d.]+) pres=([\d.]+))? scenes=(.*)$")


def pct(values, q):
    if not values:
        return float("nan")
    values = sorted(values)
    return values[min(len(values) - 1, int(len(values) * q))]


def product_name(scenes):
    if scenes == "-":
        return "(idle)"
    parts = []
    for item in scenes.split("+"):
        layer, _, name = item.partition(":")
        name = re.sub(r"^i2_", "", name)
        name = re.sub(r"[A-Z0-9]{6}$", "", name)
        parts.append(f"{layer}:{name}")
    return "+".join(parts)


def load(path):
    rows = []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = LINE.match(line.strip())
        if not m:
            continue
        f, t, late, eng, r, sy, te, rn, pr, scenes = m.groups()
        rows.append(dict(f=int(f), t=float(t), late=float(late or 0), eng=float(eng), r=float(r), sys=float(sy or 0), temo=float(te or 0),
                         rnd=float(rn or 0), pres=float(pr or 0), scenes=scenes, product=product_name(scenes)))
    return rows


def summarize(rows, title):
    print(f"== {title}")
    if not rows:
        print("no [prof] lines")
        return
    total = len(rows)
    dropped = sum(1 for r in rows if r["r"] < 0)
    print(f"fields {total}  dropped {dropped} ({100.0 * dropped / total:.1f}%)")
    # Slots on the wall clock: a field that overran (a scene load) swallows the
    # slots it spanned without being counted as a field or a drop above.
    span = rows[-1]["t"] - rows[0]["t"]
    slots = span / 16.6833 + 1
    print(f"clock: {slots:.0f} field slots in {span / 1000:.1f} s, {total - dropped} frames presented, "
          f"{100.0 * (slots - (total - dropped)) / slots:.1f}% of slots without a new frame")
    groups = defaultdict(list)
    for r in rows:
        groups[r["product"]].append(r)
    print(f"{'product':58s} {'fields':>6s} {'drop%':>6s} {'p50':>6s} {'p95':>6s} {'p99':>6s} {'max':>7s} {'engp95':>6s} {'engmax':>7s}")
    for name, items in sorted(groups.items(), key=lambda kv: -len(kv[1])):
        rend = [r["r"] for r in items if r["r"] >= 0]
        eng = [r["eng"] for r in items]
        d = sum(1 for r in items if r["r"] < 0)
        print(f"{name[:58]:58s} {len(items):6d} {100.0 * d / len(items):6.1f} {pct(rend, .5):6.1f} {pct(rend, .95):6.1f} "
              f"{pct(rend, .99):6.1f} {max(rend) if rend else float('nan'):7.1f} {pct(eng, .95):6.2f} {max(eng):7.1f}")
    return groups


def jitter(rows, title, window=150):
    """Field interval (ms between consecutive field starts) per window of fields."""
    print(f"== field clock: {title}")
    print(f"{'fields':>12s} {'dt p10':>7s} {'dt p50':>7s} {'dt p90':>7s} {'dt max':>7s} {'dropped':>7s}")
    for a in range(0, len(rows), window):
        seg = rows[a:a + window]
        dts = [seg[i + 1]["t"] - seg[i]["t"] for i in range(len(seg) - 1)]
        if not dts:
            continue
        print(f"{a:6d}-{a + len(seg) - 1:<5d} {pct(dts, .1):7.1f} {pct(dts, .5):7.1f} {pct(dts, .9):7.1f} {max(dts):7.1f} "
              f"{sum(1 for r in seg if r['r'] < 0):7d}")


def causes(rows, title, field_ms=16.683):
    """Groups consecutive dropped fields and names what preceded each group:
    an engine field over budget (scene load, command, data), a render over
    budget, or neither (the render-time prediction skipped a field that would
    have fit: `predict`/jitter)."""
    print(f"== drop causes: {title}")
    totals = defaultdict(lambda: [0, 0])
    i = 0
    while i < len(rows):
        if rows[i]["r"] >= 0:
            i += 1
            continue
        j = i
        while j < len(rows) and rows[j]["r"] < 0:
            j += 1
        size = j - i
        # The field before the cluster and the cluster's own first field.
        prev = rows[i - 1] if i else rows[i]
        eng = max(prev["eng"], rows[i]["eng"])
        if eng > field_ms:
            cause = "engine field over budget (>16.7 ms)"
        elif prev["r"] > field_ms:
            cause = "render over budget (>16.7 ms)"
        elif prev["r"] > 0.7 * field_ms:
            cause = "render near budget (11.7-16.7 ms)"
        else:
            cause = "other (clock lateness / logging / short render)"
        totals[cause][0] += 1
        totals[cause][1] += size
        i = j
    total = sum(v[1] for v in totals.values())
    for cause, (clusters, fields) in sorted(totals.items(), key=lambda kv: -kv[1][1]):
        print(f"{cause:52s} clusters {clusters:4d} fields {fields:5d} ({100.0 * fields / max(total, 1):.0f}%)")


KV = re.compile(r"([A-Za-z_:+0-9]+)=([\d.]+)")


def phases(path, title, minimum=0.3):
    """Median per-field sum of every VIDELICET_PERF_DEBUG phase, per product.
    The `[perf]` lines written during a field come before that field's `[prof]`
    line (one ordered stream), so they belong to it."""
    print(f"== render phases (ms per field, median over rendered fields): {title}")
    per_product = defaultdict(lambda: defaultdict(list))
    current = defaultdict(float)
    for line in open(path, encoding="utf-8", errors="replace"):
        if line.startswith("[perf]"):
            for key, value in KV.findall(line):
                current[key] += float(value)
            continue
        m = LINE.match(line.strip())
        if not m:
            continue
        product = product_name(m.group(10))
        if float(m.group(5)) >= 0:
            for key, value in current.items():
                per_product[product][key].append(value)
            n = len(per_product[product]["frame_total"]) if "frame_total" in per_product[product] else 0
        current = defaultdict(float)
    for product, table in sorted(per_product.items(), key=lambda kv: -len(kv[1].get("frame_total", []))):
        frames = len(table.get("frame_total", []))
        if frames < 5:
            continue
        print(f"-- {product} ({frames} rendered fields with phases)")
        rows = []
        for key, values in table.items():
            values = sorted(values + [0.0] * (frames - len(values))) if len(values) < frames else sorted(values)
            median = values[len(values) // 2]
            if median >= minimum:
                rows.append((median, key, values[-1]))
        for median, key, worst in sorted(rows, reverse=True)[:14]:
            print(f"   {key:28s} median {median:8.2f}  max {worst:8.2f}")


def oneline(rows, label):
    """One comparable row per run: counts from the field profile, wall-clock slots."""
    span = rows[-1]["t"] - rows[0]["t"]
    slots = span / 16.6833 + 1
    rendered = [r["r"] for r in rows if r["r"] >= 0]
    playout = [r for r in rows if r["product"] not in ("(idle)", "1:I2SDRequiredScene")]
    play_slots = (playout[-1]["t"] - playout[0]["t"]) / 16.6833 + 1 if playout else 0
    play_presented = sum(1 for r in playout if r["r"] >= 0)
    print(f"{label:14s} slots {slots:6.0f} presented {len(rendered):5d} no-new-frame {100.0 * (slots - len(rendered)) / slots:5.1f}% | "
          f"playout slots {play_slots:5.0f} no-new-frame {100.0 * (play_slots - play_presented) / max(play_slots, 1):5.1f}% | "
          f"counted drops {100.0 * (len(rows) - len(rendered)) / len(rows):5.1f}% | renders>16.7ms {sum(1 for v in rendered if v > 16.7):3d} "
          f"render p99 {pct(rendered, .99):6.1f} max {max(rendered):6.1f} | engine fields>16.7ms {sum(1 for r in rows if r['eng'] > 16.7):3d} "
          f"max {max(r['eng'] for r in rows):6.1f}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    skip_idle = "--skip-idle" in sys.argv
    if "--merge" in sys.argv:
        # One table over several runs of the same build (the per-run clock line is omitted).
        rows = []
        for path in args:
            rows += load(path)
        groups = defaultdict(list)
        for r in rows:
            groups[r["product"]].append(r)
        print(f"== merged {len(args)} runs, {len(rows)} fields")
        print(f"{'product':58s} {'fields':>6s} {'drop%':>6s} {'p50':>6s} {'p95':>6s} {'p99':>6s} {'max':>7s} {'engp95':>6s} {'engmax':>7s}")
        for name, items in sorted(groups.items(), key=lambda kv: -len(kv[1])):
            rend = [r["r"] for r in items if r["r"] >= 0]
            eng = [r["eng"] for r in items]
            d = sum(1 for r in items if r["r"] < 0)
            print(f"{name[:58]:58s} {len(items):6d} {100.0 * d / len(items):6.1f} {pct(rend, .5):6.1f} {pct(rend, .95):6.1f} "
                  f"{pct(rend, .99):6.1f} {max(rend) if rend else float('nan'):7.1f} {pct(eng, .95):6.2f} {max(eng):7.1f}")
        return
    for path in args:
        rows = load(path)
        if skip_idle:
            rows = [r for r in rows if r["product"] != "(idle)"]
        if "--oneline" in sys.argv:
            oneline(rows, path.replace("\\", "/").split("/")[-2])
            continue
        summarize(rows, path)
        if "--phases" in sys.argv:
            phases(path, path)
        if "--causes" in sys.argv:
            causes(rows, path)
        if "--jitter" in sys.argv:
            jitter(rows, path)


if __name__ == "__main__":
    main()
