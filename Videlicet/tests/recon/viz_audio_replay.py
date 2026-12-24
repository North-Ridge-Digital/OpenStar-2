"""Replay the i2 RenderController audio path against `videlicet serve`.

Follows TWC.RenderController VizScene.ReadTracks (GET_DIRECTOR_DATA parse),
VizAudio.LoadAudioClip/CreateKeyFrames, VizAudio.SchedulePlayback and
VizScene.ScheduleAudioTimelineEvents (DEVICE*4 PlayUntil). See
docs/AUDIO_EVIDENCE.md.

The server must run with --audio-wav <capture> (and optionally
--audio-input <tone.wav>); this script sends MAIN EXIT at the end so the
capture is written, then compares it against the clip.

usage: python viz_audio_replay.py <capture.wav> <clip.wav> [scene] [input-tone.wav]
"""
import datetime
import re
import socket
import struct
import sys
import time
import wave

CAPTURE = sys.argv[1]
CLIP = sys.argv[2]
SCENE = sys.argv[3] if len(sys.argv) > 3 else "domesticSD/Azul/Main/7DayForecastHigh"
TONE = sys.argv[4] if len(sys.argv) > 4 else None
VIZ = "SCENE*" + SCENE
tcp = socket.create_connection(("127.0.0.1", 6100), timeout=30)
number = 0
failures = []


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message)
    if not ok:
        failures.append(message)


def read_answers(count, data=[b""]):
    answers = []
    while len(answers) < count:
        while b"\0" not in data[0]:
            chunk = tcp.recv(65536)
            if not chunk:
                raise RuntimeError("server closed the connection")
            data[0] += chunk
        text, data[0] = data[0].split(b"\0", 1)
        answers.append(text.decode("latin-1"))
    return answers


def cmd(command):
    """VizConnection.SendGenericCmd: numbered, returns the answer text."""
    global number
    number += 1
    tcp.sendall(f"{number} {command}\0".encode("latin-1"))
    answer = read_answers(1)[0]
    match = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", answer, re.S)
    check(match is not None and int(match["n"]) == number, f"answer numbered {number}")
    return match["r"] if match else answer


def timed(command):
    tcp.sendall(f"{command}\0".encode("latin-1"))
    return read_answers(1)[0]


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


# SendReset (includes the I2AudioControl reset) and the scene load.
for c in ["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON", "DEVICE*4*PARAMETER*Reset INVOKE"]:
    check("ERROR" not in cmd(c), c)
check("ERROR" not in cmd(f"{VIZ} LOAD"), "scene load")

# VizScene.ReadTracks: parse GET_DIRECTOR_DATA exactly as the client does.
data = cmd(f"{VIZ}*STAGE*ANIMATION GET_DIRECTOR_DATA")
index = data.find("{ SOUND ")
check(index >= 0, "GET_DIRECTOR_DATA lists a SOUND track")
n1 = data.find("{ Track ", index + 1)
track = int(data[n1 + 8:data.find(" ", n1 + 8)])
n3 = data.rfind("{ DIRECTOR ", 0, index + 1)
n4 = data.find(" ", n3 + 11); n5 = data.find(" ", n4 + 1); n6 = data.find(" ", n5 + 1)
director = data[n5 + 1:n6]
n7 = data.find("{Clipname} #", index + 1)
clip_channel = data[n7 + 11:data.find(" ", n7 + 12)]
volume_found = data.find("{Volume} #", index + 1) >= 0
print(f"track={track} director={director} clip channel={clip_channel} volume channel found={volume_found}")
check(track == 1 and director == "Audio" and clip_channel.startswith("#"), "track/director/clip channel parse")
check(not volume_found, "the client never finds {Volume} (engine emits a double space)")

# VizAudio.CreateKeyFrames(offset=0) for a 1.5 s clip; frames are 30-based.
with wave.open(CLIP) as w:
    clip_frames, clip_rate = w.getnframes(), w.getframerate()
    clip_samples = struct.unpack("<%dh" % (clip_frames * w.getnchannels()), w.readframes(clip_frames))
duration = int(clip_frames / clip_rate * 30)
offset = 0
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

# Scene on air, then VizAudio.SchedulePlayback + ScheduleAudioTimelineEvents.
check("ERROR" not in cmd(f"REND*2 SET_OBJECT {VIZ}"), "scene on layer 2")
at = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0)
until = at + datetime.timedelta(seconds=duration / 30.0)
t = "T" + tc(at)
print(timed(f"{t} {VIZ}*STAGE*DIRECTOR*{director} GOTO_TRIO ${offset}_S ${offset}_E"))
print(timed(f"{t} DEVICE*4*PARAMETER*PlayUntil SET 42-{tc(until)}*20"))
time.sleep(1.0 + duration / 30.0 + 2.5)
cmd("REND*2 SET_OBJECT")
tcp.sendall(b"-1 MAIN EXIT\0")
tcp.close()
time.sleep(2.0)

# The capture holds the clip at unit gain (volume 100) once, bit-exact after
# 16-bit round trip, and silence elsewhere (no tone) or ducked tone.
with wave.open(CAPTURE) as w:
    cap_frames = w.getnframes()
    cap = struct.unpack("<%dh" % (cap_frames * 2), w.readframes(cap_frames))
left = cap[0::2]
clip_left = clip_samples[0::2]
tone_level = None
if TONE:
    with wave.open(TONE) as w:
        tone_level = abs(struct.unpack("<h", w.readframes(1)[:2])[0])
residual = [v - (tone_level or 0) for v in left] if not TONE else None
first = next((i for i, v in enumerate(left) if abs(v - (tone_level or 0) * 0) > (tone_level or 0) + 2), None)
if TONE is None:
    first = next((i for i, v in enumerate(left) if v != 0), None)
    check(first is not None, "clip audio present in the capture")
    if first is not None:
        # The clip starts with near-silence; align on the first non-zero clip sample.
        clip_first = next(i for i, v in enumerate(clip_left) if v != 0)
        start = first - clip_first
        # END was keyed at duration/30 s (VizAudio.CreateKeyFrames). The key is
        # cued by the GOTO reset and plays one field later (42CCD0/42CAD0), and
        # the timeline stops it at key+duration, so the clip's last field is cut.
        keyed = min(len(clip_left), int(duration / 30.0 * 48000))
        played = next((i for i in range(keyed) if left[start + i] != clip_left[i]), keyed)
        mismatch = max(abs(left[start + i] - clip_left[i]) for i in range(played)) if played else None
        print(f"clip onset at capture sample {start} ({start / 48000:.3f} s); identical for {played} of {keyed} keyed samples")
        check(played > 0 and mismatch == 0, "captured clip equals the source clip at unit gain")
        check(keyed - played <= 48000 * 1001 // 60000 + 1, "only the final field of the keyed span is cut")
        length = played
        tail = left[start + length:]
        check(all(v == 0 for v in tail), "silence after the clip")
else:
    # Input tone at full level before the window, ducked to 20% during it.
    ducked = min(abs(v) for v in left[len(left) // 3:len(left) // 3 + 100]) if left else 0
    print(f"tone level {tone_level}; sample levels {sorted(set(abs(v) for v in left))[:5]}")
    check(any(abs(abs(v) - tone_level) <= 1 for v in left), "undecked input level present")
    check(any(abs(abs(v) - round(tone_level * 0.2)) <= 2 for v in left), "input ducked to 20% during PlayUntil")
print("FAILURES:", len(failures))
sys.exit(1 if failures else 0)
