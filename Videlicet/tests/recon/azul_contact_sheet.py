"""Contact sheet for the Azul i2Jr playlist video: for each product, the video frame at
its mid-point next to the engine's own ScenePreview (read-only L: files).

usage: python azul_contact_sheet.py <renders\\azul-i2jr dir>
"""
import json
import os
import subprocess
import sys
from PIL import Image, ImageDraw

FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"
UNIT = r"L:\Program Files (x86)\vizrt\viz\data\scene"


def main(out):
    plan = json.load(open(os.path.join(out, "plan.json")))
    video = os.path.join(out, "azul-i2jr-playlist.mp4")
    frames_dir = os.path.join(out, "frames")
    os.makedirs(frames_dir, exist_ok=True)
    # Playlist starts 0.5 s after recording starts (record is armed 500 ms before the start).
    t = 0.5
    cells = []
    for p in plan["products"]:
        dur = p["duration"] / 30.0
        mid = t + dur / 2
        png = os.path.join(frames_dir, f"{p['order']:04d}-{p['name']}.png")
        subprocess.check_call([FFMPEG, "-y", "-loglevel", "error", "-ss", f"{mid:.3f}", "-i", video,
                               "-frames:v", "1", png])
        prev = os.path.join(UNIT, "domesticSD", "Azul", "Main", p["name"] + "_ScenePreview.jpg")
        cells.append((p["name"], png, prev if os.path.exists(prev) else None))
        t += dur
    w, h = 360, 240
    sheet = Image.new("RGB", (w * 2 + 8, (h + 16) * len(cells)), (30, 30, 30))
    d = ImageDraw.Draw(sheet)
    for i, (name, png, prev) in enumerate(cells):
        y = i * (h + 16)
        d.text((4, y + 2), f"{name}   (left: our video frame; right: engine ScenePreview)", fill=(255, 255, 0))
        a = Image.open(png).convert("RGB").resize((w, h))
        sheet.paste(a, (0, y + 16))
        if prev:
            b = Image.open(prev).convert("RGBA")
            bg = Image.new("RGBA", b.size, (0, 0, 0, 255))
            bg.alpha_composite(b)
            sheet.paste(bg.convert("RGB").resize((w, h)), (w + 8, y + 16))
    path = os.path.join(out, "contact-sheet.png")
    sheet.save(path)
    print(path, sheet.size)


if __name__ == "__main__":
    main(sys.argv[1])
