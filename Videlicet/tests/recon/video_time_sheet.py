"""Tile frames of a video at given times into one PNG (reads the video, writes the PNG).

usage: python video_time_sheet.py <video> <out.png> <columns> <t1> [<t2> ...]
"""
import os
import subprocess
import sys
import tempfile

FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"
video, out, cols = sys.argv[1], sys.argv[2], int(sys.argv[3])
times = sys.argv[4:]
tmp = tempfile.mkdtemp(prefix="vts-")
frames = []
for i, t in enumerate(times):
    f = os.path.join(tmp, f"{i:02d}.png")
    subprocess.run([FFMPEG, "-y", "-v", "error", "-ss", t, "-i", video, "-frames:v", "1", "-vf", "scale=640:360", f], check=True)
    frames.append(f)
layout = "|".join(f"{(i % cols) * 640}_{(i // cols) * 360}" for i in range(len(frames)))
cmd = [FFMPEG, "-y", "-v", "error"]
for f in frames:
    cmd += ["-i", f]
subprocess.run(cmd + ["-filter_complex", f"xstack=inputs={len(frames)}:layout={layout}", "-frames:v", "1", out], check=True)
print(out)
