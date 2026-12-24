"""Compare Videlicet renders against Viz Artist's own <scene>_ScenePreview.jpg.

The preview is written by the I2SceneExport plugin's PLUGIN_SAVE
(CSceneExport::SaveScreenshot): glReadPixels of the editor context's back
buffer (GL_RGBA, full editor window) at the moment the designer saved,
flipped and saved through System.Drawing's Bitmap.Save(path) without a
format -- so despite the .jpg name the file is a lossless 32-bit ARGB PNG
whose alpha is the engine's key. The editor time at save is not recorded,
so each scene is rendered on a grid of stage times and the best match kept.
See docs/PREVIEW_PARITY.md.

usage: python preview_compare.py --unit L|D|W [--limit N] [--match SUBSTR]
                                 [--exe build/videlicet.exe] [--out renders/preview-compare]
                                 [--variants data[,nodata]] [--frames N|0] [--fps F]
Read-only on the unit drives: each unit renders against its own data pool.
Writes only under <out>/<unit>/ (report.csv, report.html, report_ranked.csv,
per-scene side-by-side PNGs, and a per-scene work folder of PNG frames that this
script creates and clears file-by-file; it never removes directories recursively
and refuses to touch a reparse point).

--frames 0 (default) derives each scene's time extent from the timelines and
event times in its exported _SceneLayout.xml. --variants nodata,data renders each
scene twice: nodata sets VIDELICET_DIAG_NO_OFFLINE_DATA=1 (no offline DataPool
session, i.e. the saved scene state, which is what the editor serialises at
PLUGIN_SAVE) and is the primary variant for renderer parity; data applies
load-time inputs the way a running engine does. The `closer` column says which
variant the preview resembles; it does NOT say what the engine does at load.
Rows are ranked by drawn_mad (difference only where we draw).
"""
import argparse
import csv
import html
import os
import re
import shutil
import subprocess
import sys
import time

import numpy as np
from PIL import Image, ImageFilter

UNITS = {
    "L": (r"L:\Program Files (x86)\vizrt\viz", "i2Jr"),
    "D": (r"D:\Program Files\vizrt\viz", "i2HD"),
    "W": (r"W:\Program Files (x86)\vizrt\viz", "i2xD"),
}
# Every unit renders against its own data pool (the i2Jr disk was restored from
# its Macrium image on 2026-09-28; earlier 'empty image/font folders' were damage).
ASSET_POOLS = {}
SD = (720, 480, "1.333333")
HD = (1920, 1080, "1.777778")


def unit_video(viz):
    if os.environ.get("VIDELICET_DIAG_FIELD_RATE"):
        return float(os.environ["VIDELICET_DIAG_FIELD_RATE"])  # the A/B override the renderer also honours
    text = open(os.path.join(viz, "VIZ.cfg"), encoding="latin-1").read()
    m = re.search(r"^output_system\s*=\s*(.+)$", text, re.M)
    system = m.group(1) if m else ""
    return HD if "1080" in system else SD


# CONFIGURATION_DATA::Set_Output 005661C0: the refresh period (VID_refresh_rate) of each output_system name, first match in this order.
_OUTPUT_PERIODS = [
    (("PAL ANALOG", "COMP_576I_5000"), 0.02), (("NTSC ANALOG", "COMP_480I_5994"), 0.016683349),
    (("PAL DIGITAL", "576I_5000_SMPTE259_PAL"), 0.02), (("NTSC DIGITAL", "480I_5994_SMPTE259_NTSC"), 0.016683349),
    (("HDTV PROGRESSIVE", "720P_5994_SMPTE296"), 0.016683349), (("720P_6000_SMPTE296",), 0.016666668),
    (("720P_5000_SMPTE296",), 0.02), (("720P_3000_SMPTE296",), 0.033333335), (("720P_2997_SMPTE296",), 0.033366699),
    (("720P_2500_SMPTE296",), 0.039999999), (("720P_2400_SMPTE296",), 0.041666668), (("720P_2398_SMPTE296",), 0.041701417),
    (("1035I_5994_SMPTE260",), 0.016683349), (("1035I_6000_SMPTE260",), 0.016666668), (("1080I_5000_SMPTE295",), 0.02),
    (("1080I_5000_SMPTE274",), 0.02), (("HDTV INTERLACED", "1080I_5994_SMPTE274"), 0.016683349), (("1080I_6000_SMPTE274",), 0.016666668),
    (("1080PSF_23976_SMPTE274",), 0.041708376), (("1080PSF_2400_SMPTE274",), 0.041666668), (("1080PSF_2500_SMPTE274",), 0.039999999),
    (("1080P_23976_SMPTE274",), 0.041708376), (("1080P_2400_SMPTE274",), 0.041666668), (("1080P_2500_SMPTE274",), 0.039999999),
    (("1080P_2997_SMPTE274",), 0.033366699), (("1080P_3000_SMPTE274",), 0.033333335), (("FULLSCREEN",), 0.02),
]


def unit_field_rate(viz):
    """The engine's step rate on the unit: 1 / VID_refresh_rate of VIZ.cfg's output_system (Set_Output 005661C0;
    AN_DIRECTOR::Update 439100 steps current_frame by the retrace counter, time = current_frame * VID_refresh_rate).
    USER_DEFINED <w> <h> <rate> gives the rate itself. 29.97 on the SD, i2HD and i2xD units (docs/ENGINE_FIELD_RATE.md)."""
    if os.environ.get("VIDELICET_DIAG_FIELD_RATE"):
        return float(os.environ["VIDELICET_DIAG_FIELD_RATE"])  # the A/B override the renderer also honours
    text = open(os.path.join(viz, "VIZ.cfg"), encoding="latin-1").read()
    m = re.search(r"^output_system\s*=\s*(.+)$", text, re.M)
    system = (m.group(1) if m else "PAL DIGITAL").strip()
    period = 0.02
    for names, p in _OUTPUT_PERIODS:
        if any(n in system for n in names):
            period = p
            break
    else:
        f = system.split()
        if "USER_DEFINED" in f:
            k = f.index("USER_DEFINED")
            try:
                if len(f) > k + 3 and float(f[k + 3]) != 0.0:
                    period = 1.0 / float(f[k + 3])
            except ValueError:
                pass
    return 1.0 / period


def screen_box(xml_path):
    try:
        text = open(xml_path, encoding="utf-8", errors="replace").read(4000)
    except OSError:
        return None
    m = re.search(r'screenBoundingBox="([^"]+)"', text)
    if not m:
        return None
    try:
        return tuple(float(v) for v in m.group(1).split(","))
    except ValueError:
        return None


def clear_frames(path):
    """Remove the PNG frames (and frames.tsv) that render-sequence created in
    `path`, then the folder itself if empty. Never recursive, never through a
    reparse point (junction/symlink), never anything but plain files."""
    if not os.path.isdir(path):
        return
    if os.path.islink(path) or getattr(os.stat(path, follow_symlinks=False), "st_file_attributes", 0) & 0x400:
        raise RuntimeError(f"refusing to clear reparse point {path}")
    for name in os.listdir(path):
        full = os.path.join(path, name)
        if os.path.isfile(full) and not os.path.islink(full) and (name.lower().endswith(".png") or name == "frames.tsv"):
            os.remove(full)
    try:
        os.rmdir(path)
    except OSError:
        pass


def uses_rfx(exe, scene):
    """True if the scene has an RFxSmoke geometry plugin (particles need a long grid)."""
    try:
        out = subprocess.run([exe, "inspect-scene", scene], capture_output=True, text=True, timeout=60).stdout
    except (subprocess.TimeoutExpired, OSError):
        return False
    return "geometry_plugin=RFxSmoke" in out


STRUCT_TOL = 0.05


def timeline_extent(xml_path, cap=30.0):
    """Latest interesting stage time in the exported layout: every timeline's
    start+duration and every event time/pause end, capped."""
    try:
        text = open(xml_path, encoding="utf-8", errors="replace").read()
    except OSError:
        return None
    extent = 0.0
    for m in re.finditer(r'<Timeline[^>]*?start="([^"]*)"[^>]*?duration="([^"]*)"', text):
        try:
            extent = max(extent, float(m.group(1)) + float(m.group(2)))
        except ValueError:
            pass
    for m in re.finditer(r'<Event[^>]*?time="([^"]*)"', text):
        try:
            extent = max(extent, float(m.group(1)))
        except ValueError:
            pass
    return min(extent, cap) if extent > 0 else None


def premultiplied(img):
    """RGBA -> the frame's RGB as stored + alpha.

    The preview's RGB already is the back buffer's colour: CSceneExport::SaveScreenshot hands the raw
    glReadPixels(GL_RGBA) bytes to `new Bitmap(w, h, stride, PixelFormat.Format32bppArgb, scan0)` (I2SceneExport
    IL, VizTwcPlugins src/I2SceneExport/I2SceneExport.cpp:195) and Bitmap.Save writes them unconverted, so the
    colour is what the engine blended over its black clear and the alpha is the key beside it. Multiplying by the
    alpha again (until 2026-12-18) darkened every semi-transparent preview pixel: the LOT8 IntroPage panel is stored
    as 153,153,153 with key 153 and was compared as 92. Our render's RGB is likewise the frame's colour (its alpha
    is 255 everywhere with the default rgb key profile).

    Colour under a zero key is compared as stored too. It is mostly the editor's own drawing (axis gizmo, bounding
    box, corner text), but scenes also draw real colour without key: LDLLive Back's background is 40,62,83 at
    key 0 and NowMetroMap's map too, and masking it (tried 2026-12-18) scored those 0.10 -> 52.08 and 1.54 -> 40.62
    while gaining at most a few tenths on the overlay scenes (BulletinCrawlTTS 4.74 -> 3.20). Editor overlays
    therefore count against us, by a small amount."""
    a = np.asarray(img.convert("RGBA"), dtype=np.float32)
    return a[..., :3], a[..., 3]


def small(arr, size):
    im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
    return np.asarray(im.resize(size, Image.BOX), dtype=np.float32)


def structure(prgb, orgb, ours_on):
    """High-pass correlation between preview and ours inside our (dilated) drawn
    area, in [-1, 1]. Low-frequency backdrops the designer had loaded (photos,
    the Back scene) drop out, so this tracks text/graph/edge structure. NaN if
    we draw nothing."""
    if not ours_on.any():
        return float("nan")
    lum = np.array([0.299, 0.587, 0.114], dtype=np.float32)

    def highpass(a):
        y = Image.fromarray(np.clip(a @ lum, 0, 255).astype(np.uint8))
        return np.asarray(y, dtype=np.float32) - np.asarray(y.filter(ImageFilter.BoxBlur(6)), dtype=np.float32)

    mask_img = Image.fromarray((ours_on * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(9))
    mask = np.asarray(mask_img) > 0
    hp, ho = highpass(prgb)[mask], highpass(orgb)[mask]
    denom = float(np.sqrt((hp * hp).sum() * (ho * ho).sum()))
    return float((hp * ho).sum() / denom) if denom > 1e-6 else float("nan")


def score(preview, ours, size):
    prgb, pa = premultiplied(preview)
    orgb, oa = premultiplied(ours.resize(preview.size, Image.BILINEAR))
    rgb = float(np.mean(np.abs(small(prgb, size) - small(orgb, size))))
    alpha = float(np.mean(np.abs(small(pa, size) - small(oa, size))))
    lum = np.array([0.299, 0.587, 0.114], dtype=np.float32)
    ours_on = (orgb @ lum) > 8
    prev_on = (prgb @ lum) > 8
    drawn_mad = float(np.abs(prgb - orgb)[ours_on].mean()) if ours_on.any() else float("nan")
    missing = float((prev_on & ~ours_on).sum() / prev_on.sum()) if prev_on.any() else float("nan")
    return rgb, alpha, drawn_mad, missing, structure(prgb, orgb, ours_on)


def alpha_box(img):
    a = np.asarray(img.convert("RGBA"))[..., 3] > 12
    ys, xs = np.nonzero(a)
    if len(xs) == 0:
        return None
    h, w = a.shape
    return (xs.min() / w, ys.min() / h, (xs.max() - xs.min()) / w, (ys.max() - ys.min()) / h)


def side_by_side(preview, ours, path):
    w, h = preview.size
    ours = ours.resize((w, h), Image.BILINEAR)
    prgb, _ = premultiplied(preview)
    orgb, _ = premultiplied(ours)
    diff = np.clip(np.abs(prgb - orgb) * 3, 0, 255)
    canvas = Image.new("RGB", (w * 3, h))
    canvas.paste(Image.fromarray(prgb.astype(np.uint8)), (0, 0))
    canvas.paste(Image.fromarray(orgb.astype(np.uint8)), (w, 0))
    canvas.paste(Image.fromarray(diff.astype(np.uint8)), (w * 2, 0))
    canvas.save(path)


def render_variant(args, scene, pool, res, work, tag, variant, frames, fps, start=0.0):
    """render-sequence for one variant; returns (log, pngs, frames_dir) or a failure string."""
    frames_dir = os.path.join(work, tag + "__" + variant)
    clear_frames(frames_dir)
    cmd = [args.exe, "render-sequence", scene, pool, frames_dir, str(frames), f"{fps:g}", f"{start:.6f}",
           "--video", str(res[0]), str(res[1]), res[2], "0"]
    if args.maps and os.path.isdir(args.maps):
        cmd += ["--maps", args.maps]
    if args.viz_licences:
        cmd += ["--viz-licences", args.viz_licences]
    if args.key_output != "rgb":
        cmd += ["--key-output", args.key_output]
    env = dict(os.environ)
    if variant == "nodata":
        env["VIDELICET_DIAG_NO_OFFLINE_DATA"] = "1"
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=args.timeout, env=env)
    except subprocess.TimeoutExpired:
        return "render timeout"
    log = (proc.stdout or "") + (proc.stderr or "")
    pngs = sorted(f for f in os.listdir(frames_dir) if f.lower().endswith(".png")) if os.path.isdir(frames_dir) else []
    if proc.returncode != 0 or not pngs:
        return "render failed: " + (log.strip().splitlines() or ["?"])[-1][:200]
    return log, pngs, frames_dir


def best_frame(preview, frames_dir, pngs, fps, size, start=0.0):
    """Score every frame, then pick: among frames whose structure score is within
    STRUCT_TOL of the best, the one covering most of the preview's content (lowest
    `missing`), then lowest rgb. Structure alone favours sparse early frames where
    we have barely drawn anything (its correlation is only taken inside our drawn
    area). Only metrics are kept per frame; the chosen frame is reloaded."""
    scored = []
    for i, f in enumerate(pngs):
        ours = Image.open(os.path.join(frames_dir, f))
        ours.load()
        rgb, alpha, drawn_mad, missing, struct = score(preview, ours, size)
        scored.append({"i": i, "rgb": rgb, "alpha": alpha, "drawn_mad": drawn_mad, "missing": missing, "struct": struct})
    valid = [s for s in scored if s["struct"] == s["struct"]]
    if valid:
        top = max(s["struct"] for s in valid)
        pool = [s for s in valid if s["struct"] >= top - STRUCT_TOL]
        best = min(pool, key=lambda s: (s["missing"] if s["missing"] == s["missing"] else 1.0, s["rgb"]))
    else:
        best = min(scored, key=lambda s: s["rgb"])
    ours = Image.open(os.path.join(frames_dir, pngs[best["i"]]))
    ours.load()
    rgbs = [s["rgb"] for s in scored if s["rgb"] == s["rgb"]]
    best = dict(best, time=start + best["i"] / fps, ours=ours, rgb_t0=scored[0]["rgb"], alpha_t0=scored[0]["alpha"],
                animates=bool(rgbs) and max(rgbs) - min(rgbs) > 0.01)
    return best


def fmt(v):
    return "" if v != v else f"{v:.2f}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--unit", required=True, choices=sorted(UNITS))
    ap.add_argument("--exe", default=os.path.join("build", "videlicet.exe"))
    ap.add_argument("--out", default=os.path.join("renders", "preview-compare"))
    ap.add_argument("--maps", default=r"M:\TWC\I2\Maps")
    ap.add_argument("--frames", type=int, default=0, help="0: derive the extent from each scene's timelines/events")
    ap.add_argument("--fps", type=float, default=4.0)
    ap.add_argument("--variants", default="nodata", help="comma list of nodata,data; the first is the primary. nodata = saved scene state (what the editor grabs at PLUGIN_SAVE), data = offline DataPool session applying load-time inputs")
    ap.add_argument("--key-output", default="rgb", choices=["rgb", "framebuffer", "multipass", "separate", "constant"],
                    help="key profile passed to render-sequence; keyed rows are only comparable within one profile")
    ap.add_argument("--stride", type=int, default=1, help="take every Nth preview (sorted order) for a stratified sample")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--match", default="")
    ap.add_argument("--timeout", type=int, default=240)
    ap.add_argument("--viz", default="", help="the unit's viz directory (VIZ.cfg, data\\scene) when it is not at the default drive letter")
    ap.add_argument("--viz-licences", default="", help="Viz Licenses directory: licensed CMR maps read with the owner's licence")
    ap.add_argument("--skip-list", default="", help="file of scene paths (relative to data\\scene, one per line) to leave out, e.g. those an interrupted run already scored")
    ap.add_argument("--threshold", type=float, default=2.0, help="rgb at or below which a scene counts as a match")
    ap.add_argument("--refine-margin", type=float, default=2.0,
                    help="refine near misses: a scene whose grid rgb is above --threshold but at most margin x threshold, and "
                         "whose frames change over the grid, is re-rendered at the unit's field rate over +-1 grid step around "
                         "the best grid time and the better frame kept (0 = grid only); rgb_grid keeps the grid-only figure")
    ap.add_argument("--shard", default="", help="i/n: the i-th (0-based) of n interleaved parts of the preview list")
    args = ap.parse_args()
    variants = [v for v in args.variants.split(",") if v in ("data", "nodata")]
    if not variants:
        ap.error("--variants needs data and/or nodata")

    viz, unit_name = UNITS[args.unit]
    if args.viz:
        viz = args.viz
    scenes_root = os.path.join(viz, "data", "scene")
    pool = ASSET_POOLS.get(args.unit, os.path.join(viz, "data"))
    unit_res = unit_video(viz)
    field_rate = unit_field_rate(viz)
    out = os.path.join(args.out, args.unit)
    os.makedirs(os.path.join(out, "sbs"), exist_ok=True)
    work = os.path.join(out, "work")
    os.makedirs(work, exist_ok=True)

    previews = []
    for root, _, files in os.walk(scenes_root):
        for f in files:
            if f.endswith("_ScenePreview.jpg"):
                previews.append(os.path.join(root, f))
    previews.sort()
    if args.match:
        previews = [p for p in previews if args.match.lower() in p.lower()]
    if args.skip_list:
        skip = {line.strip().lower() for line in open(args.skip_list, encoding="utf-8") if line.strip()}
        previews = [p for p in previews if os.path.relpath(p[: -len("_ScenePreview.jpg")], scenes_root).lower() not in skip]
    if args.stride > 1:
        previews = previews[:: args.stride]
    if args.shard:
        index, count = (int(v) for v in args.shard.split("/"))
        previews = previews[index::count]
    if args.limit:
        previews = previews[: args.limit]

    rows = []
    for n, preview_path in enumerate(previews, 1):
        base = preview_path[: -len("_ScenePreview.jpg")]
        scene = base + ".peak"
        rel = os.path.relpath(base, scenes_root)
        tag = re.sub(r"[\\/]", "__", rel)
        row = {"unit": unit_name, "scene": rel, "status": "", "best_time": "", "rgb": "", "alpha": "",
               "drawn_mad": "", "missing": "", "struct": "", "rgb_t0": "", "alpha_t0": "", "box_err": "", "drawn": "",
               "skipped": "", "res": "", "preview_size": "", "grid_s": "", "rgb_grid": "", "time_grid": "", "refined": ""}
        if len(variants) > 1:
            row.update({"closer": "", "rgb_data": "", "rgb_nodata": "", "struct_data": "", "struct_nodata": ""})
        try:
            preview = Image.open(preview_path)
            preview.load()
        except Exception as e:  # noqa: BLE001
            row["status"] = f"preview unreadable: {e}"
            rows.append(row)
            continue
        row["preview_size"] = f"{preview.size[0]}x{preview.size[1]}"
        aspect = preview.size[0] / preview.size[1]
        res = HD if aspect > 1.6 else (unit_res if unit_res == SD else SD)
        row["res"] = f"{res[0]}x{res[1]}"
        frames = args.frames
        if frames <= 0:
            extent = timeline_extent(base + "_SceneLayout.xml") or 5.75
            if uses_rfx(args.exe, scene):
                extent = max(extent, 20.0)  # RFxSmoke emitters need ~15 s to mature
            frames = int(min(max(round(extent * args.fps) + 2, 8), 96))
        row["grid_s"] = f"{(frames - 1) / args.fps:.2f}"
        size = (max(1, preview.size[0] // 4), max(1, preview.size[1] // 4))
        t0 = time.time()
        results = {}
        failure = None
        for variant in variants:
            r = render_variant(args, scene, pool, res, work, tag, variant, frames, args.fps)
            if isinstance(r, str):
                failure = r
                break
            log, pngs, frames_dir = r
            try:
                results[variant] = (best_frame(preview, frames_dir, pngs, args.fps, size), log)
            except OSError as e:  # a truncated frame PNG: score the scene as failed, keep the run going
                failure = f"unreadable frame: {e}"[:200]
                clear_frames(frames_dir)
                break
            clear_frames(frames_dir)
        if failure:
            row["status"] = failure
            rows.append(row)
            print(f"[{n}/{len(previews)}] {rel}: {failure}", flush=True)
            continue
        primary = variants[0]
        best, log = results[primary]
        row["rgb_grid"], row["time_grid"] = fmt(best["rgb"]), f"{best['time']:.2f}"
        if (args.refine_margin > 0 and best["animates"]
                and args.threshold < best["rgb"] <= args.refine_margin * args.threshold):
            # The preview's capture time is the editor's time at save, not on the grid: search
            # one grid step either side of the best grid time at the unit's field rate.
            step = 1.0 / args.fps
            start = max(0.0, best["time"] - step)
            count = int(round((best["time"] + step - start) * field_rate)) + 1
            r = render_variant(args, scene, pool, res, work, tag, primary + "_refine", count, field_rate, start)
            row["refined"] = "failed"
            if not isinstance(r, str):
                _, rpngs, rdir = r
                try:
                    fine = best_frame(preview, rdir, rpngs, field_rate, size, start)
                    row["refined"] = "kept grid"
                    if fine["rgb"] < best["rgb"]:
                        best = dict(fine, rgb_t0=best["rgb_t0"], alpha_t0=best["alpha_t0"])
                        row["refined"] = "improved"
                except OSError:
                    pass
                clear_frames(rdir)
        drawn = re.findall(r"drawn=(\d+) skipped=(\d+)", log)
        if drawn:
            row["drawn"], row["skipped"] = drawn[0]
        row["best_time"] = f"{best['time']:.2f}"
        row["rgb"], row["alpha"] = fmt(best["rgb"]), fmt(best["alpha"])
        row["drawn_mad"], row["missing"], row["struct"] = fmt(best["drawn_mad"]), fmt(best["missing"]), fmt(best["struct"])
        row["rgb_t0"], row["alpha_t0"] = fmt(best["rgb_t0"]), fmt(best["alpha_t0"])
        if len(variants) > 1:
            for v, (b, _) in results.items():
                row["rgb_" + v], row["struct_" + v] = fmt(b["rgb"]), fmt(b["struct"])
            if len(results) == 2:
                a, b = results["data"][0], results["nodata"][0]
                sa, sb = a["struct"], b["struct"]
                if sa != sa or sb != sb:
                    row["closer"] = "same" if abs(a["rgb"] - b["rgb"]) < 0.05 else ("data" if a["rgb"] < b["rgb"] else "nodata")
                else:
                    row["closer"] = "same" if abs(sa - sb) < 0.01 else ("data" if sa > sb else "nodata")
        expected = screen_box(base + "_SceneLayout.xml")
        got = alpha_box(best["ours"])
        if expected and got:
            row["box_err"] = f"{max(abs(a - b) for a, b in zip(expected, got)):.3f}"
        side_by_side(preview, best["ours"], os.path.join(out, "sbs", tag + ".png"))
        row["status"] = "ok"
        rows.append(row)
        extra = f" closer={row['closer']} (struct data {row['struct_data']} / nodata {row['struct_nodata']})" if len(variants) > 1 else ""
        print(f"[{n}/{len(previews)}] {rel}: rgb={fmt(best['rgb'])} mad={fmt(best['drawn_mad'])} struct={fmt(best['struct'])} "
              f"t={row['best_time']}{extra}{' refined(grid rgb=' + row['rgb_grid'] + ')' if row['refined'] == 'improved' else ''} ({time.time() - t0:.1f}s)", flush=True)
    try:
        os.rmdir(work)
    except OSError:
        pass

    def key(r):
        try:
            return -float(r["drawn_mad"])
        except ValueError:
            return 1e9
    rows.sort(key=key)  # rank by drawn_mad: wrong content we draw, robust to missing back layers
    fields = list(rows[0].keys()) if rows else []
    with open(os.path.join(out, "report.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        w.writerows(rows)
    with open(os.path.join(out, "report.html"), "w", encoding="utf-8") as f:
        f.write(f"<html><body><h1>Preview parity: {html.escape(unit_name)}</h1>"
                "<p>Ranked by drawn_mad. Columns: engine preview (stored RGB, the back buffer's colour) | Videlicet best-time render | |diff|x3</p><table border=1>")
        f.write("<tr>" + "".join(f"<th>{html.escape(k)}</th>" for k in fields) + "<th>image</th></tr>")
        for r in rows:
            tag = re.sub(r"[\\/]", "__", r["scene"])
            img = f"<img src='sbs/{html.escape(tag)}.png' width=900>" if r["status"] == "ok" else ""
            f.write("<tr>" + "".join(f"<td>{html.escape(str(r.get(k, '')))}</td>" for k in fields) + f"<td>{img}</td></tr>")
        f.write("</table></body></html>")
    ok = [r for r in rows if r["status"] == "ok"]
    print(f"done: {len(ok)}/{len(rows)} compared; report {os.path.join(out, 'report.html')}")
    if len(variants) > 1:
        from collections import Counter
        print("closer-to-preview tally:", dict(Counter(r["closer"] for r in ok)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
