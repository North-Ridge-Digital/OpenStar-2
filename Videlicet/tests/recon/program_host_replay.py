"""Replay a saved controller transcript through `videlicet program-host` at the recorded virtual times and take
stills, so a scene that misbehaves in the playlist video path can be reproduced in seconds instead of minutes.

The transcript (controller-transcript.jsonl, written by azul_playlist_video.py) holds every command batch the
controller sent (`k == ">"`) with its virtual timestamp `t` (epoch seconds on the virtual clock, base = the
playlist's base epoch).  The engine is deterministic, so feeding the same bytes at the same virtual times
reproduces the engine state of the full run up to the cut-off.

usage: python program_host_replay.py <transcript> <pool> <out-dir> --base-epoch-ms N --snap SECONDS[,SECONDS...]
           [--maps DIR] [--datapool-config DIR] [--exe videlicet.exe] [--width 1920 --height 1080 --aspect 1.777778]
           [--samples 1] [--record-from SECONDS --ffmpeg ffmpeg.exe] [--until SECONDS]
`--record-from` turns on program-host's per-field frame recording (to <out-dir>/recording.mp4) from that offset: in a
playlist render the engine rasterizes the program frame every second field, which a command-only replay would skip
(rendering is not side-effect free: it applies WPosition projections and measures, see docs/MAP_LABEL_DATA_POINTS.md).
`--until` stops feeding the transcript at that offset.
SECONDS are offsets from the base epoch on the virtual clock.  Stills are written as <out-dir>/still-<seconds>.png.
"""
import argparse
import json
import os
import subprocess
import sys

GCC_BIN = r"C:\Strawberry\c\bin"


class Host:
    def __init__(self, exe, pool, extra, base_ms, width, height, aspect, log):
        cmd = [exe, "program-host", pool, "--video", str(width), str(height), aspect, "0",
               "--base-epoch-ms", str(base_ms)] + extra
        env = dict(os.environ, TZ="MST7")
        if os.path.isdir(GCC_BIN) and not env["PATH"].lower().startswith(GCC_BIN.lower()):
            env["PATH"] = GCC_BIN + os.pathsep + env["PATH"]
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log, env=env)
        self.us = 0.0

    def _rt(self, request):
        self.p.stdin.write(request)
        self.p.stdin.flush()
        head = self.p.stdout.readline().decode().split()
        if not head or head[0] != "OK":
            raise RuntimeError("program-host died: " + repr(head))
        rl, dl = int(head[2]), int(head[3])
        if rl:
            self.p.stdout.read(rl)
        if dl:
            self.p.stdout.read(dl)

    def send(self, data):
        self._rt(b"S %d\n" % len(data) + data)

    def advance_to(self, us):
        if us > self.us:
            self._rt(b"A %d\n" % int(us - self.us))
            self.us = us

    def record(self, on):
        self._rt(b"R %d\n" % (1 if on else 0))

    def snap(self, path):
        self._rt(b"P " + path.encode() + b"\n")

    def quit(self):
        self.p.stdin.write(b"Q\n")
        self.p.stdin.flush()
        self.p.stdout.readline()
        self.p.wait(timeout=600)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("transcript")
    ap.add_argument("pool")
    ap.add_argument("out")
    ap.add_argument("--base-epoch-ms", type=int, required=True)
    ap.add_argument("--snap", required=True)
    ap.add_argument("--maps", action="append", default=[])
    ap.add_argument("--datapool-config")
    ap.add_argument("--path-alias", action="append", default=[])
    ap.add_argument("--exe", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "build", "videlicet.exe"))
    ap.add_argument("--width", type=int, default=1920)
    ap.add_argument("--height", type=int, default=1080)
    ap.add_argument("--aspect", default="1.777778")
    ap.add_argument("--samples", type=int, default=1)
    ap.add_argument("--record-from", type=float)
    ap.add_argument("--until", type=float)
    ap.add_argument("--ffmpeg", default="ffmpeg")
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    extra = ["--samples", str(args.samples)]
    if args.record_from is not None:
        extra += ["--out-video", os.path.join(os.path.abspath(args.out), "recording.mp4"), "--ffmpeg", args.ffmpeg]
    for m in args.maps:
        extra += ["--maps", m]
    if args.datapool_config:
        extra += ["--datapool-config", args.datapool_config]
    for a in args.path_alias:
        extra += ["--path-alias", a]
    snaps = sorted(float(s) for s in args.snap.split(","))
    log = open(os.path.join(args.out, "program-host.log"), "wb")
    host = Host(os.path.abspath(args.exe), args.pool, extra, args.base_epoch_ms, args.width, args.height, args.aspect, log)
    base = args.base_epoch_ms / 1000.0
    pending = list(snaps)
    recording = args.record_from is None
    for line in open(args.transcript, encoding="utf-8"):
        r = json.loads(line)
        if r["k"] != ">":
            continue
        at = r["t"] - base
        if args.until is not None and at > args.until:
            break
        if not recording and at >= args.record_from:
            host.advance_to(args.record_from * 1e6)
            host.record(True)
            recording = True
        while pending and pending[0] <= at:
            s = pending.pop(0)
            host.advance_to(s * 1e6)
            host.snap(os.path.abspath(os.path.join(args.out, f"still-{s:g}.png")))
        host.advance_to(at * 1e6)
        host.send(r["x"].encode("latin-1"))
    for s in pending:
        host.advance_to(s * 1e6)
        host.snap(os.path.abspath(os.path.join(args.out, f"still-{s:g}.png")))
    host.quit()


if __name__ == "__main__":
    main()
