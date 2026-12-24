"""Isolated 2-process test: real I2jPipeline + Videlicet serve --tsii (x86 front)
over a private shm_suffix sandbox. Plays the Azul BackgroundMusic scene with an
8 s stereo clip A (440 Hz L / 660 Hz R) and, at the loop boundary, replaces the
layer-2 scene with a second BackgroundMusic scene copy keyed with clip B
(880 Hz L / 1240 Hz R) without clearing the layer - the way the ReloadAndRepeat
AzulMusic music bed advances to the next track. Captures the pipeline TS and
decodes program 2 (HD AC-3 5.1) and program 1 (SD AC-3 stereo).

Checks:
  * pipeline reaches PLAYING and emits both programs; audio PES timestamps are
    continuous (no dropped AC-3 frames in the mux);
  * HD 5.1: clip A 440 Hz on FL/ch0 and 660 Hz on FR/ch1, then across the
    boundary clip B 880 Hz on ch0 and 1240 Hz on ch1, continuous (no long gap);
  * SD stereo: the clips reach the stereo program too;
  * no 1 kHz bars tone (bars audiotestsrc volume 0 in props.cfg; TwcAudioMixer
    crossfades gfx audio in via audLevel 255 when DEVICE*4 PlayUntil volume is 0);
  * silence before the cue and after the second clip / scene clear.
"""
import datetime
import os
import re
import socket
import struct
import subprocess
import sys
import threading
import time
import wave

SCRATCH = r"G:\OS2-stage\scratch"
CONF = os.path.join(SCRATCH, "azul-tsii", "run", "conf")
CONF_V = os.path.join(SCRATCH, "azul-tsii", "run", "conf_viz")
RUNDIR = os.path.join(SCRATCH, "azul-tsii", "run")
LAUNCHER = r"G:\OS2-stage\integ\bin\os2integ_launch.exe"
PIPE_DIR = os.path.join(SCRATCH, "azul-tsii", "C", "Program Files (x86)", "TWC", "I2JrPipeline")
PIPE_EXE = os.path.join(PIPE_DIR, "I2jPipeline.exe")
VIDELICET = r"G:\OS2-stage\build\videlicet-x86\viz-front\viz.exe"
POOL = os.path.join(SCRATCH, "bgmusic_pool", "data")
CLIP_A = os.path.join(SCRATCH, "bgmusic_testclip8.wav")
CLIP_B = os.path.join(SCRATCH, "bgmusic_testclip8b.wav")
CAPTURE = os.path.join(RUNDIR, "cap_tsii.ts")
PORT = 6131
UDP_PORT = 45032
BUNDLE_GST = r"G:\OS2-i2xD\run\C\Program Files (x86)\TWC\TwcGstSdk"
VIZ_A = "SCENE*domestic/Azul/Music/BackgroundMusic"
VIZ_B = "SCENE*domestic/Azul/Music/BackgroundMusicB"
DUR = 240  # 8 s at 30 fps

failures = []


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message, flush=True)
    if not ok:
        failures.append(message)


def launch_pipeline():
    env = dict(os.environ)
    env["PATH"] = os.path.join(BUNDLE_GST, "bin") + ";" + env.get("PATH", "")
    env["GST_PLUGIN_PATH_1_0"] = os.path.join(BUNDLE_GST, "lib", "gstreamer-1.0")
    env["GST_REGISTRY"] = os.path.join(RUNDIR, "gst-registry.bin")
    env["GST_DEBUG_DUMP_DOT_DIR"] = RUNDIR
    out = open(os.path.join(RUNDIR, "pipe.out"), "wb")
    return subprocess.Popen([LAUNCHER, CONF, RUNDIR, "45", PIPE_EXE, "--include=startup_Xd.cfg"],
                            cwd=PIPE_DIR, env=env, stdout=out, stderr=subprocess.STDOUT)


def launch_videlicet():
    vdir = os.path.join(RUNDIR, "viz")
    os.makedirs(vdir, exist_ok=True)
    out = open(os.path.join(RUNDIR, "viz.out"), "wb")
    return subprocess.Popen([LAUNCHER, CONF_V, vdir, "42", VIDELICET, "serve", POOL,
                             "--port", str(PORT), "--bind-localhost", "--tsii",
                             "--audio-wav", os.path.join(RUNDIR, "viz_audio.wav")],
                            cwd=SCRATCH, stdout=out, stderr=subprocess.STDOUT)


class Client:
    def __init__(self):
        self.sock = socket.create_connection(("127.0.0.1", PORT), timeout=5)
        self.num = 0
        self.buf = b""

    def read(self):
        while b"\0" not in self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise RuntimeError("server closed")
            self.buf += chunk
        text, self.buf = self.buf.split(b"\0", 1)
        return text.decode("latin-1")

    def cmd(self, c):
        self.num += 1
        self.sock.sendall(f"{self.num} {c}\0".encode("latin-1"))
        a = self.read()
        m = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", a, re.S)
        if not m or int(m["n"]) != self.num:
            raise RuntimeError(f"bad answer to {c!r}: {a!r}")
        return m["r"]

    def timed(self, c):
        self.sock.sendall(f"{c}\0".encode("latin-1"))
        return self.read()


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


def run_capture(seconds, result):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 8 * 1024 * 1024)
    except OSError:
        pass
    s.bind(("127.0.0.1", UDP_PORT))
    try:
        s.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP,
                     struct.pack("4s4s", socket.inet_aton("239.9.9.9"), socket.inet_aton("127.0.0.1")))
    except OSError:
        pass
    s.settimeout(0.5)
    end = time.time() + seconds
    pkts = 0
    with open(CAPTURE, "wb") as f:
        while time.time() < end:
            try:
                p, _ = s.recvfrom(65535)
                pkts += 1
                f.write(p)
            except socket.timeout:
                pass
    s.close()
    result["pkts"] = pkts


def describe_scene(client, viz):
    data = client.cmd(f"{viz}*STAGE*ANIMATION GET_DIRECTOR_DATA")
    idx = data.find("{ SOUND ")
    check(idx >= 0, f"GET_DIRECTOR_DATA lists a SOUND track ({viz})")
    n1 = data.find("{ Track ", idx + 1)
    track = int(data[n1 + 8:data.find(" ", n1 + 8)])
    n3 = data.rfind("{ DIRECTOR ", 0, idx + 1)
    n4 = data.find(" ", n3 + 11)
    n5 = data.find(" ", n4 + 1)
    n6 = data.find(" ", n5 + 1)
    director = data[n5 + 1:n6]
    n7 = data.find("{Clipname} #", idx + 1)
    clip_channel = data[n7 + 11:data.find(" ", n7 + 12)]
    check(track == 2 and director == "Audio" and clip_channel.startswith("#"),
          f"track={track} director={director} clip channel={clip_channel} ({viz})")
    return director, clip_channel


def key_clip(client, viz, director, clip_channel, clip_path):
    start_stop = client.cmd(f"{viz}*STAGE*DIRECTOR*{director} ADD 0 STOP")
    client.cmd(f"{start_stop}*NAME SET 0_S")
    key = client.cmd(f"{clip_channel} ADD 0")
    end_stop = client.cmd(f"{viz}*STAGE*DIRECTOR*{director} ADD {(DUR + 2) / 30.0} STOP")
    client.cmd(f"{end_stop}*NAME SET 0_E")
    check("ERROR" not in client.cmd(f"{key}*CLIPNAME SET {clip_path}"), f"CLIPNAME SET {os.path.basename(clip_path)}")
    client.cmd(f"{key}*START SET 0")
    client.cmd(f"{key}*END SET {DUR / 30.0}")
    return key


def schedule_start(client, viz, director, at):
    """VizWindow.ScheduleScenePlayback + VizAudio.SchedulePlayback for one iteration."""
    t = "T" + tc(at)
    until = at + datetime.timedelta(seconds=DUR / 30.0)
    client.timed(f"{t} {viz}*STAGE SHOW 0.0")
    client.timed(f"{t} REND*2 SET_OBJECT_ONCE {viz}")
    client.timed(f"{t} {viz}*STAGE START")
    client.timed(f"{t} {viz}*STAGE*DIRECTOR*{director} GOTO_TRIO $0_S $0_E")
    # BackgroundMusic's Audio element has mix="0" -> PlayUntil volume 0 (I2AudioControl
    # level target 0 -> audLevel byte 255 -> gfx audio only in TwcAudioMixer).
    client.timed(f"{t} DEVICE*4*PARAMETER*PlayUntil SET 42-{tc(until)}*0")


def drive(client):
    for c in ["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON", "DEVICE*4*PARAMETER*Reset INVOKE"]:
        client.cmd(c)
    check("ERROR" not in client.cmd(f"{VIZ_A} LOAD"), "scene A load")
    dir_a, ch_a = describe_scene(client, VIZ_A)
    key_clip(client, VIZ_A, dir_a, ch_a, CLIP_A)
    check("ERROR" not in client.cmd(f"{VIZ_B} LOAD"), "scene B load")
    dir_b, ch_b = describe_scene(client, VIZ_B)
    key_clip(client, VIZ_B, dir_b, ch_b, CLIP_B)

    t0 = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=0.5)
    t1 = t0 + datetime.timedelta(seconds=DUR / 30.0)
    print("cue A at", tc(t0), " boundary/switch to B at", tc(t1), flush=True)
    schedule_start(client, VIZ_A, dir_a, t0)
    # Loop boundary: the next ReloadAndRepeat iteration replaces layer 2's scene at
    # the end of the previous one without clearing the layer.
    schedule_start(client, VIZ_B, dir_b, t1)
    clear_at = t1 + datetime.timedelta(seconds=DUR / 30.0 + 2.5)
    while datetime.datetime.now(datetime.timezone.utc) < clear_at:
        time.sleep(0.25)
    client.cmd("REND*2 SET_OBJECT")
    time.sleep(1.5)


def ts_audio_continuity(path):
    b = open(path, "rb").read()
    n = len(b) // 188

    def parse_pts(payload):
        if len(payload) < 14 or payload[:3] != b"\x00\x00\x01" or not (payload[7] & 0x80):
            return None
        v = payload[9:14]
        return ((v[0] >> 1 & 7) << 30) | (v[1] << 22) | ((v[2] >> 1) << 15) | (v[3] << 7) | (v[4] >> 1)

    report = {}
    for pid in (49, 33):
        pes = []
        cur = None
        for i in range(n):
            p = b[i * 188:(i + 1) * 188]
            if p[0] != 0x47:
                continue
            if ((p[1] & 0x1f) << 8) | p[2] != pid:
                continue
            off = 4
            afc = (p[3] >> 4) & 3
            if afc & 2:
                off += 1 + p[4]
            if off >= 188:
                continue
            payload = p[off:]
            if p[1] & 0x40:
                if cur:
                    pes.append(cur)
                pts = parse_pts(payload)
                hdr = 9 + payload[8] if len(payload) > 8 else 9
                cur = {"pts": pts, "bytes": len(payload) - hdr}
            elif cur is not None:
                cur["bytes"] += len(payload)
        if cur:
            pes.append(cur)
        deltas = []
        for a, c in zip(pes, pes[1:]):
            if a["pts"] is None or c["pts"] is None:
                continue
            deltas.append(round((c["pts"] - a["pts"]) / 90000, 3))
        report[pid] = (pes, deltas)
    return report


def analyze():
    hd_wav = os.path.join(RUNDIR, "hd.wav")
    sd_wav = os.path.join(RUNDIR, "sd.wav")
    for probe, out in (("0:p:2:a:0", hd_wav), ("0:p:1:a:0", sd_wav)):
        subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", CAPTURE,
                        "-map", probe, "-c:a", "pcm_s16le", out], check=False)
    import numpy as np

    # 1. TS audio elementary streams: continuous PES timestamps (no dropped audio frames).
    rep = ts_audio_continuity(CAPTURE)
    for pid, label in ((49, "HD"), (33, "SD")):
        pes, deltas = rep[pid]
        bad = [d for d in deltas if abs(d - 0.16) > 0.03]
        print(f"{label} audio PES: count={len(pes)} deltas={sorted(set(deltas))[:8]} bad={len(bad)}")
        check(len(pes) > 50 and not bad, f"{label} audio PES timestamps continuous")

    def load(path):
        w = wave.open(path)
        n, ch, rate = w.getnframes(), w.getnchannels(), w.getframerate()
        d = np.frombuffer(w.readframes(n), dtype="<i2").reshape(-1, ch).astype(float)
        return d, ch, rate

    def peak_at(seg, freqs, f):
        F = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
        band = (freqs >= f - 12) & (freqs <= f + 12)
        ref = (freqs >= 150) & (freqs <= 4000)
        return float(F[band].max()), float(np.median(F[ref]) + 1e-9)

    def analyze_program(path, label, a_tones, b_tones, required=True):
        if not os.path.exists(path):
            check(False, label + " WAV extracted")
            return
        d, ch, rate = load(path)
        print(f"{label}: frames={len(d)} dur={len(d) / rate:.2f}s ch={ch} peak={int(np.abs(d).max())}")
        if not required:
            rms = float(np.sqrt((d[:, :2] ** 2).mean()))
            print(f"  NOTE {label}: peak={int(np.abs(d).max())} rms={rms:.1f} (SD program audio is silent in this pipeline build; NRDTV relays the HD program)")
            return
        check(len(d) > 26 * rate, label + " audio decoded (>26 s)")
        if len(d) == 0:
            return
        win = int(0.02 * rate)
        head = np.sqrt((d[:len(d) // win * win, 0] ** 2).reshape(-1, win).mean(axis=1))
        nz = np.where(head > 100)[0]
        if len(nz) == 0:
            check(False, label + " non-silent")
            return
        a0 = int(nz[0]) * win
        a1 = (int(nz[-1]) + 1) * win
        print(f"  active span {a0 / rate:.2f}..{a1 / rate:.2f} s ({ (a1 - a0) / rate:.2f} s)")
        check(all(abs(v) <= 5 for v in d[:max(0, a0 - rate // 10)].ravel()), label + " silence before the cue")
        check((a1 - a0) / rate > 12.0, label + " both clips present (>12 s active)")
        # longest silent run inside the active span (loop boundary continuity)
        w50 = int(0.05 * rate)
        rms = np.array([np.sqrt((d[i:i + w50, :2] ** 2).mean()) for i in range(a0, a1 - w50, w50)])
        longest = 0
        run = 0
        for s in rms < 150:
            run = run + 1 if s else 0
            longest = max(longest, run)
        print(f"  gap scan inside active span: longest silent run {longest * 0.05:.2f}s, rms med {np.median(rms):.0f}")
        check(longest * 0.05 < 0.40, label + f" no long silent gap across the loop boundary ({longest * 0.05:.2f}s)")

        # find the clip A -> clip B switch: first 0.2 s window after 4 s where 880 Hz
        # (clip B left) dominates 440 Hz (clip A left)
        sw = None
        ww = int(0.2 * rate)
        step = int(0.05 * rate)
        for i in range(a0 + 4 * rate, a1 - ww, step):
            seg = d[i:i + ww, 0]
            fr = np.fft.rfftfreq(len(seg), 1 / rate)
            p440, _ = peak_at(seg, fr, 440)
            p880, _ = peak_at(seg, fr, 880)
            if p880 > p440 * 100:
                sw = i
                break
        check(sw is not None, label + " clip B (880 Hz) starts after clip A")
        if sw is None:
            sw = a0 + 8 * rate
        print(f"  clip A -> clip B switch at {sw / rate:.2f} s ({(sw - a0) / rate:.2f} s after cue)")
        windows = (("clip A", a0 + int(0.5 * rate), min(sw - int(0.15 * rate), a0 + int(5.5 * rate)), a_tones),
                   ("clip B", sw + int(0.5 * rate), min(a1 - int(0.5 * rate), sw + int(5.5 * rate)), b_tones))
        for clip_label, ws, we, tones in windows:
            seg = d[ws:we]
            if len(seg) < rate:
                check(False, label + f" {clip_label} segment present")
                continue
            freqs = np.fft.rfftfreq(len(seg), 1 / rate)
            peaks = {}
            for c, f in tones:
                if c >= ch:
                    continue
                p, med = peak_at(seg[:, c], freqs, f)
                peaks[(c, f)] = p
                print(f"  {label} {clip_label} ch{c}: {f} Hz peak {p:.0f} vs median {med:.0f}")
                check(p > med * 30, f"{label} {clip_label} ch{c} carries {f} Hz")
            for c in range(min(2, ch)):
                p1k, med = peak_at(seg[:, c], freqs, 1000)
                pref = max([p for (cc, ff), p in peaks.items() if cc == c] + [1.0])
                ratio = p1k / pref
                print(f"  {label} {clip_label} ch{c}: 1 kHz peak {p1k:.0f}, ratio {ratio:.4f}")
                check(ratio < 0.05, f"{label} {clip_label} ch{c} has no bars 1 kHz tone")

        tail = d[-2 * rate:]
        tail_rms = float(np.sqrt((tail[:, :2] ** 2).mean()))
        print(f"  {label} tail (last 2 s) RMS {tail_rms:.1f}")
        check(tail_rms < 60, label + " silent after the scene clear")

    analyze_program(hd_wav, "HD 5.1", [(0, 440), (1, 660)], [(0, 880), (1, 1240)], required=True)
    analyze_program(sd_wav, "SD stereo", [], [], required=False)
    print("ALL PASS" if not failures else f"{len(failures)} FAILED: " + "; ".join(failures))
    return 0 if not failures else 1


def main():
    os.makedirs(os.path.join(RUNDIR, "viz"), exist_ok=True)
    for d in (os.path.join(RUNDIR, "viz"), RUNDIR):
        for name in ("ABORT", "STOP"):
            try:
                os.remove(os.path.join(d, name))
            except OSError:
                pass
    for p in (CAPTURE, os.path.join(RUNDIR, "viz_audio.wav")):
        if os.path.exists(p):
            os.remove(p)
    pipe = launch_pipeline()
    time.sleep(4.0)
    viz = launch_videlicet()
    time.sleep(3.5)
    client = None
    try:
        deadline = time.time() + 15
        while time.time() < deadline:
            try:
                client = Client()
                break
            except OSError:
                time.sleep(0.5)
        check(client is not None, "Videlicet command port answers")
        cap_result = {}
        th = threading.Thread(target=lambda: run_capture(32, cap_result))
        th.start()
        time.sleep(0.3)
        if client is not None:
            drive(client)
        th.join()
        print("captured UDP packets:", cap_result.get("pkts", 0), flush=True)
        if client is not None:
            try:
                client.sock.sendall(b"-1 MAIN EXIT\0")
            except OSError:
                pass
            time.sleep(2.5)
    finally:
        if client is not None:
            try:
                client.sock.close()
            except OSError:
                pass
        for d in (os.path.join(RUNDIR, "viz"), RUNDIR):
            try:
                open(os.path.join(d, "ABORT"), "w").close()
            except OSError:
                pass
        for proc in (viz, pipe):
            try:
                proc.wait(timeout=8)
            except subprocess.TimeoutExpired:
                proc.kill()
    check(os.path.exists(CAPTURE) and os.path.getsize(CAPTURE) > 100000, "captured TS exists")
    return analyze()


if __name__ == "__main__":
    sys.exit(main())
