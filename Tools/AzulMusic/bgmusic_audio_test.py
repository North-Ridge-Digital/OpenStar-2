"""BackgroundMusic scene audio-path test against a private `videlicet serve`.

Replays the RenderController's audio command sequence (VizScene.ReadTracks,
VizAudio.LoadAudioClip/CreateKeyFrames, SchedulePlayback) for the Azul
BackgroundMusic scene (Track 2, director Audio, the LocalMultipleClipAudio
clip resolved by the controller) and checks the Videlicet capture:

  * GET_DIRECTOR_DATA lists the SOUND track as Track 2 under director Audio
    with a {Clipname} #<id> channel;
  * after CLIPNAME/START/END + GOTO_TRIO the clip audio plays at unit gain
    (sound channel volume 100), identical to the source stereo clip;
  * nothing plays before the key or after the clip.

Usage: python bgmusic_audio_test.py <videlicet.exe> <pool-data-dir> <clip.wav> <work-dir>
The server runs with --audio-wav only (no audio device, localhost port).
"""
import os
import re
import socket
import struct
import subprocess
import sys
import time
import wave

VIDELICET, POOL, CLIP, WORK = sys.argv[1:5]
PORT = 6123
SCENE = "domestic/Azul/Music/BackgroundMusic"
VIZ = "SCENE*" + SCENE
CAPTURE = os.path.join(WORK, "bgmusic_capture.wav")
os.makedirs(WORK, exist_ok=True)

failures = []


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message)
    if not ok:
        failures.append(message)


server = subprocess.Popen(
    [VIDELICET, "serve", POOL, "--port", str(PORT), "--bind-localhost", "--audio-wav", CAPTURE],
    stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)

tcp = None
for _ in range(120):
    if server.poll() is not None:
        print(server.stderr.read().decode("latin-1", "replace"))
        raise SystemExit("videlicet serve exited early")
    try:
        tcp = socket.create_connection(("127.0.0.1", PORT), timeout=5)
        break
    except OSError:
        time.sleep(0.25)
if tcp is None:
    server.kill()
    raise SystemExit("could not connect to videlicet serve")
tcp.settimeout(30)

number = 0
buf = [b""]


def read_answers(count):
    answers = []
    while len(answers) < count:
        while b"\0" not in buf[0]:
            chunk = tcp.recv(65536)
            if not chunk:
                raise RuntimeError("server closed the connection")
            buf[0] += chunk
        text, buf[0] = buf[0].split(b"\0", 1)
        answers.append(text.decode("latin-1"))
    return answers


def cmd(command):
    global number
    number += 1
    tcp.sendall(f"{number} {command}\0".encode("latin-1"))
    answer = read_answers(1)[0]
    m = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", answer, re.S)
    check(m is not None and int(m["n"]) == number, f"answer numbered {number}: {command.split()[0]}")
    return m["r"] if m else answer


def timed(command):
    tcp.sendall(f"{command}\0".encode("latin-1"))
    return read_answers(1)[0]


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


def main():
    for c in ["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON",
              "DEVICE*4*PARAMETER*Reset INVOKE"]:
        check("ERROR" not in cmd(c), c)
    check("ERROR" not in cmd(f"{VIZ} LOAD"), "scene load")

    # VizScene.ReadTracks: parse GET_DIRECTOR_DATA exactly as the controller does.
    data = cmd(f"{VIZ}*STAGE*ANIMATION GET_DIRECTOR_DATA")
    index = data.find("{ SOUND ")
    check(index >= 0, "GET_DIRECTOR_DATA lists a SOUND track")
    if index < 0:
        return
    n1 = data.find("{ Track ", index + 1)
    track = int(data[n1 + 8:data.find(" ", n1 + 8)])
    n3 = data.rfind("{ DIRECTOR ", 0, index + 1)
    n4 = data.find(" ", n3 + 11)
    n5 = data.find(" ", n4 + 1)
    n6 = data.find(" ", n5 + 1)
    director = data[n5 + 1:n6]
    n7 = data.find("{Clipname} #", index + 1)
    clip_channel = data[n7 + 11:data.find(" ", n7 + 12)]
    print(f"track={track} director={director} clip channel={clip_channel}")
    check(track == 2, "Track 2 (AudioTrack=2, the SOUND channel is zero-based 1)")
    check(director == "Audio", "director Audio")
    check(clip_channel.startswith("#"), "clipname channel is an object id")

    with wave.open(CLIP) as w:
        clip_frames, clip_rate, clip_ch = w.getnframes(), w.getframerate(), w.getnchannels()
        clip_samples = struct.unpack("<%dh" % (clip_frames * clip_ch), w.readframes(clip_frames))
    clip_frames_30 = int(round(clip_frames / clip_rate * 30))
    # Clip is 1.5 s = 45 frames at 30 fps.
    duration = clip_frames_30
    offset = 0

    # VizAudio.CreateKeyFrames(offset=0)
    start_stop = cmd(f"{VIZ}*STAGE*DIRECTOR*{director} ADD {offset / 30.0} STOP")
    check(start_stop.startswith("#"), f"director ADD STOP answers a key ({start_stop})")
    cmd(f"{start_stop}*NAME SET {offset}_S")
    key = cmd(f"{clip_channel} ADD {offset / 30.0}")
    check(key.startswith("#"), f"clip channel ADD answers a key ({key})")
    end_stop = cmd(f"{VIZ}*STAGE*DIRECTOR*{director} ADD {(offset + duration + 2) / 30.0} STOP")
    cmd(f"{end_stop}*NAME SET {offset}_E")
    check("ERROR" not in cmd(f"{key}*CLIPNAME SET {CLIP}"), "CLIPNAME SET")
    cmd(f"{key}*START SET {0 / 30.0}")
    cmd(f"{key}*END SET {duration / 30.0}")
    check(cmd(f"{key}*CLIPNAME GET") == CLIP, "CLIPNAME GET echoes the path")

    # VizWindow.ScheduleScenePlayback + VizAudio.SchedulePlayback: Music window id 1 = layer 2.
    check("ERROR" not in cmd(f"{VIZ}*STAGE SHOW 0.0"), "STAGE SHOW")
    check("ERROR" not in cmd(f"REND*2 SET_OBJECT_ONCE {VIZ}"), "scene on layer 2")
    check("ERROR" not in cmd(f"{VIZ}*STAGE START"), "STAGE START")
    import datetime
    at = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0)
    until = at + datetime.timedelta(seconds=duration / 30.0)
    t = "T" + tc(at)
    print(timed(f"{t} {VIZ}*STAGE*DIRECTOR*{director} GOTO_TRIO ${offset}_S ${offset}_E"))
    print(timed(f"{t} DEVICE*4*PARAMETER*PlayUntil SET 42-{tc(until)}*20"))
    time.sleep(1.0 + duration / 30.0 + 2.0)
    cmd("REND*2 SET_OBJECT")
    tcp.sendall(b"-1 MAIN EXIT\0")
    tcp.close()
    time.sleep(2.0)
    try:
        server.wait(timeout=10)
    except subprocess.TimeoutExpired:
        server.kill()

    with wave.open(CAPTURE) as w:
        cap_frames = w.getnframes()
        check(w.getnchannels() == 2 and w.getframerate() == 48000, "capture is 48 kHz stereo")
        cap = struct.unpack("<%dh" % (cap_frames * 2), w.readframes(cap_frames))
    left, right = cap[0::2], cap[1::2]
    clip_left, clip_right = clip_samples[0::2], clip_samples[1::2]
    first = next((i for i, v in enumerate(left) if v != 0), None)
    check(first is not None, "clip audio present in the capture")
    if first is not None:
        # The cue's GOTO_TRIO resets the Audio director on a field boundary; depending on the
        # field phase the sound key can be seeked to (time - key) one field into the clip
        # (SoundTrack reset/animate semantics, docs/AUDIO_EVIDENCE.md). Find where the captured
        # audio sits in the clip (must be at most one field in) and then require an exact match.
        pattern = tuple(left[first:first + 24]), tuple(right[first:first + 24])
        clip_start = None
        for off in range(0, min(len(clip_left) - 24, 1603)):
            if tuple(clip_left[off:off + 24]) == pattern[0] and tuple(clip_right[off:off + 24]) == pattern[1]:
                clip_start = off
                break
        check(clip_start is not None and clip_start <= 1602,
              f"clip starts at sample {clip_start} (at most one field into the clip)")
        if clip_start is None:
            clip_start = 0
        keyed_end = int(duration / 30.0 * 48000)
        span = min(keyed_end - clip_start, len(left) - first)
        played = next((i for i in range(span) if left[first + i] != clip_left[clip_start + i]
                       or right[first + i] != clip_right[clip_start + i]), span)
        mismatch = max((max(abs(left[first + i] - clip_left[clip_start + i]),
                            abs(right[first + i] - clip_right[clip_start + i])) for i in range(played)), default=0)
        print(f"clip onset at capture sample {first} ({first / 48000:.3f} s), clip offset {clip_start}, "
              f"identical for {played} of {span} expected samples")
        check(played > 0 and mismatch == 0, "captured clip equals the stereo source at unit gain")
        check(span - played <= 1024, "only the final field of the keyed span is cut")
        tail_start = first + span + 64
        tail = left[tail_start:] if tail_start < len(left) else []
        check(all(v == 0 for v in tail), "silence after the keyed span")
        check(all(v == 0 for v in left[:max(0, first - 16)]), "silence before the key")


try:
    main()
finally:
    if tcp is not None:
        try:
            tcp.close()
        except OSError:
            pass
    if server.poll() is None:
        server.kill()

print("ALL PASS" if not failures else f"{len(failures)} FAILED: " + "; ".join(failures))
sys.exit(0 if not failures else 1)
