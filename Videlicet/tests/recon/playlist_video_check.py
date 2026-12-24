"""Verify a rendered Azul playlist video and build contact sheets (reads the render folder, writes check/ inside it).

usage: python playlist_video_check.py <render folder containing plan.json and the mp4> [--unit-scenes <pool\\scene>]

  * ffprobe stream facts, full decode test (ffmpeg -f null), black-frame scan
  * a contact sheet with one frame at the middle of every Main product (from plan.json)
  * with --unit-scenes: the same frames side by side with each scene's engine-saved ScenePreview.jpg
"""
import argparse
import glob
import json
import os
import subprocess
import sys

FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"
FFPROBE = os.path.join(os.path.dirname(FFMPEG), "ffprobe.exe")
FPS = 29.97
LEAD = 0.5   # the recording starts 500 ms before the playlist start


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    return (r.stdout + r.stderr).strip()


ap = argparse.ArgumentParser()
ap.add_argument("folder")
ap.add_argument("--unit-scenes")
args = ap.parse_args()
plan = json.load(open(os.path.join(args.folder, "plan.json")))
mp4 = glob.glob(os.path.join(args.folder, "*-playlist.mp4"))[0]
check = os.path.join(args.folder, "check")
os.makedirs(check, exist_ok=True)

print(run([FFPROBE, "-v", "error", "-show_entries", "stream=codec_name,width,height,r_frame_rate,nb_frames,duration,channels,sample_rate",
           "-of", "default=nw=1", mp4]))
print("decode errors:", run([FFMPEG, "-v", "error", "-i", mp4, "-f", "null", "-"]) or "none")
black = run([FFMPEG, "-i", mp4, "-vf", "blackframe=amount=98:threshold=24", "-an", "-f", "null", "-"])
print("blackframe lines:", len([l for l in black.splitlines() if "blackframe" in l and "pblack" in l]))

main = next(w for w in plan["windows"] if w["group"].replace("/", "\\").endswith("\\Main"))
t, shots = LEAD, []
for p in main["items"]:
    dur = p["dur"] / FPS
    shots.append((p["name"], t + dur / 2))
    t += dur
for i, (name, ts) in enumerate(shots):
    out = os.path.join(check, f"{i + 1:02d}-{name}.png")
    run([FFMPEG, "-y", "-v", "error", "-ss", f"{ts:.3f}", "-i", mp4, "-frames:v", "1", out])
    if args.unit_scenes:
        pv = glob.glob(os.path.join(args.unit_scenes, "domestic", "Azul", "Main", name + "_ScenePreview.jpg"))
        if pv:
            run([FFMPEG, "-y", "-v", "error", "-i", out, "-i", pv[0], "-filter_complex",
                 "[1:v]scale=960:540[b];[0:v]scale=960:540[a];[a][b]hstack", "-frames:v", "1",
                 os.path.join(check, f"{i + 1:02d}-{name}-vs-preview.png")])
pngs = sorted(f for f in glob.glob(os.path.join(check, "[0-9][0-9]-*.png")) if "-vs-" not in f)
cols = 3
rows = (len(pngs) + cols - 1) // cols
cmd = [FFMPEG, "-y", "-v", "error"]
for f in pngs:
    cmd += ["-i", f]
fc = "".join(f"[{i}:v]scale=640:360[v{i}];" for i in range(len(pngs)))
fc += "".join(f"[v{i}]" for i in range(len(pngs))) + f"xstack=inputs={len(pngs)}:layout=" + "|".join(
    f"{(i % cols) * 640}_{(i // cols) * 360}" for i in range(len(pngs)))
print(run(cmd + ["-filter_complex", fc, "-frames:v", "1", os.path.join(check, "contact-sheet.png")]) or "contact sheet written")
for i, (name, ts) in enumerate(shots):
    print(f"  {i + 1:2d} {name:28s} t={ts:7.2f}s")
