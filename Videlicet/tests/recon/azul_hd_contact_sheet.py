"""One frame per product of an HD Azul playlist render: the video at the product's mid-point, optionally next to an
earlier render of the same plan (--compare) and the engine's own ScenePreview (read-only unit files).

usage: python azul_hd_contact_sheet.py <renders\\azul-hd-v4 dir> --unit-root N:\\ [--compare <renders\\azul-hd-v3 dir>]

The previews are PNGs with alpha despite the .jpg extension and may carry editor contamination
(docs/PREVIEW_PARITY.md); composited on black here, they show what the scene looked like at authoring time, not what
the controller produces.
"""
import argparse
import glob
import json
import os
import subprocess
import sys
from PIL import Image, ImageDraw

FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"


def main_items(plan):
    for window in plan["windows"]:
        if window["group"].endswith("Main"):
            return window["items"]
    raise SystemExit("plan has no Main window")


def grab(video, seconds, png):
    subprocess.check_call([FFMPEG, "-y", "-loglevel", "error", "-ss", f"{seconds:.3f}", "-i", video, "-frames:v", "1", png])
    return png


def video_of(directory):
    found = glob.glob(os.path.join(directory, "azul-hd-playlist.mp4"))
    if not found:
        raise SystemExit(f"no azul-hd-playlist.mp4 in {directory}")
    return found[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--unit-root", required=True)
    ap.add_argument("--compare")
    args = ap.parse_args()
    plan = json.load(open(os.path.join(args.out, "plan.json")))
    scenes = os.path.join(args.unit_root, "Program Files", "vizrt", "viz", "data", "scene", "domestic", "Azul", "Main")
    frames_dir = os.path.join(args.out, "frames")
    os.makedirs(frames_dir, exist_ok=True)
    columns = [("render", args.out)]
    if args.compare:
        columns.insert(0, ("compare", args.compare))
    # The playlist starts 0.5 s after the recording starts (record is armed 500 ms before).
    t, cells = 0.5, []
    for order, item in enumerate(main_items(plan), 1):
        dur = item["dur"] / 30.0
        mid = t + dur / 2
        row = []
        for tag, directory in columns:
            png = os.path.join(frames_dir, f"{order:02d}-{item['name']}-{tag}.png")
            row.append(grab(video_of(directory), mid, png))
        preview = os.path.join(scenes, item["name"] + "_ScenePreview.jpg")
        cells.append((item["name"], row, preview if os.path.exists(preview) else None))
        t += dur
    w, h = 480, 270
    ncol = len(columns) + 1
    sheet = Image.new("RGB", (w * ncol + 8 * (ncol - 1), (h + 16) * len(cells)), (30, 30, 30))
    d = ImageDraw.Draw(sheet)
    labels = [tag for tag, _ in columns] + ["engine ScenePreview"]
    for i, (name, row, preview) in enumerate(cells):
        y = i * (h + 16)
        d.text((4, y + 2), f"{name}   ({' | '.join(labels)})", fill=(255, 255, 0))
        for c, png in enumerate(row):
            sheet.paste(Image.open(png).convert("RGB").resize((w, h)), (c * (w + 8), y + 16))
        if preview:
            b = Image.open(preview).convert("RGBA")
            bg = Image.new("RGBA", b.size, (0, 0, 0, 255))
            bg.alpha_composite(b)
            sheet.paste(bg.convert("RGB").resize((w, h)), (len(row) * (w + 8), y + 16))
    path = os.path.join(args.out, "contact-sheet.png")
    sheet.save(path)
    print(path, sheet.size)


if __name__ == "__main__":
    main()
