"""Drive an imageClip radar loop through `videlicet serve` the way the i2 controller does.

Command shapes follow G:/i2Decompilation-33F63/TWC.RenderController/RenderController/Viz
(DataRef/VizImageClip.ExecuteLoadCommands, VizScene.LoadScene/SendBackgroundLoad,
VizConnection.SendReset). See docs/IMAGE_CLIP_SESSION.md.

Start the server first, with the unit's deployment paths mapped onto a mounted copy
(read only), e.g.

  videlicet serve G:\\viz\\data --video 720 480 1.333333 0 \\
      --path-alias "C:\\Program Files\\TWC\\i2\\Data\\ImageCuts=L:\\Program Files (x86)\\TWC\\i2\\Data\\ImageCuts" \\
      --path-alias "C:\\Program Files\\TWC\\i2\\Volatile=L:\\Program Files (x86)\\TWC\\i2\\Volatile" \\
      --path-alias "C:\\Program Files\\TWC\\I2\\Data=L:\\Program Files\\TWC\\I2\\Data"

usage: python viz_imageclip_replay.py <out-dir> [vln] [scene-location] [container-tree-path] [host] [port]
"""
import hashlib
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
VLN = sys.argv[2] if len(sys.argv) > 2 else r"C:\Program Files\TWC\i2\Volatile\ImageSeq\Radar.US.512x2568NVIKM.vln"
SCENE = sys.argv[3] if len(sys.argv) > 3 else "domesticSD/Azul/Main/LocalDoppler"
REF = sys.argv[4] if len(sys.argv) > 4 else "1/1/1/1/1"  # Top/MAP/GeoReferenceMap/Hop-0/ImageSequence
HOST = sys.argv[5] if len(sys.argv) > 5 else "127.0.0.1"
PORT = int(sys.argv[6]) if len(sys.argv) > 6 else 6100
VIZ = "SCENE*" + SCENE
os.makedirs(OUT, exist_ok=True)

tcp = socket.create_connection((HOST, PORT), timeout=60)
number = 0
failures = []


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message)
    if not ok:
        failures.append(message)


def read_answers(count):
    data, answers = b"", []
    while len(answers) < count:
        while b"\0" not in data:
            chunk = tcp.recv(16384)
            if not chunk:
                raise RuntimeError("server closed the connection")
            data += chunk
        text, data = data.split(b"\0", 1)
        answers.append(text.decode("ascii", "replace"))
    return answers


def block(commands, respond=True):
    global number
    wire, numbers = b"", []
    for c in commands:
        if respond:
            number += 1
            numbers.append(number)
            wire += f"{number} {c}\0".encode("ascii")
        else:
            wire += f"-1 {c}\0".encode("ascii")
    tcp.sendall(wire)
    if not respond:
        return []
    out = []
    for n, answer in zip(numbers, read_answers(len(commands))):
        match = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", answer, re.S)
        check(match is not None and int(match["n"]) == n, f"answer numbered {n}: {answer[:80]!r}")
        out.append(match["r"] if match else answer)
    return out


def snapshot(name):
    path = os.path.abspath(os.path.join(OUT, name))
    r = block([f"RENDERER SNAPSHOT {path} RGB"])[0]
    check(r == "" and os.path.exists(path), f"snapshot {name} ({r!r})")
    return hashlib.sha256(open(path, "rb").read()).hexdigest() if os.path.exists(path) else None


# VizConnection.SendReset + InitEngine (control mode gate first).
reset = block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
check(reset[1] == "OK", f"CLEANUP answers OK ({reset!r})")
required = block(["SCENE*I2SDRequiredScene LOAD", "REND*1 SET_OBJECT SCENE*I2SDRequiredScene",
                  "SCENE*I2SDRequiredScene*STAGE START"])
check(all("ERROR" not in a for a in required), f"required scene loads ({required!r})")

# The scene loads with its saved imageClip parameters (1000BD50): the sample loop is on the container.
loaded = block([f"BACKGROUND LOAD {VIZ}"])[0]
check(loaded in ("OK", "OK - already loaded!"), f"background load answer {loaded!r}")
time.sleep(1.0)
block([f"REND*2 SET_OBJECT_ONCE {VIZ}", f"{VIZ}*STAGE START"])
time.sleep(2.0)
sample_a = snapshot("1-sample-loop-a.png")
time.sleep(0.9)
sample_b = snapshot("2-sample-loop-b.png")
check(sample_a is not None and sample_b is not None and sample_a != sample_b,
      "sample loop animates without any controller command (frames differ)")

# VizImageClip.ExecuteLoadCommands: VLN of the current run, its first/last image times, init.
base = f"{VIZ}*TREE*{REF}*FUNCTION*imageClip*"
answers = block([base + "m_iExternalRemote SET 1", base + "m_iKeepUnder SET 0", base + f"imageLoadFileName SET {VLN}",
                 base + "sStartTime SET 2017_01_03_08:01", base + "sEndTime SET 2017_01_03_09:16",
                 base + "init INVOKE"])
for command, answer in zip(("m_iExternalRemote", "m_iKeepUnder", "imageLoadFileName", "sStartTime", "sEndTime", "init"), answers):
    check("ERROR" not in answer, f"imageClip {command} accepted ({answer!r})")
time.sleep(2.0)
real_a = snapshot("3-real-loop-a.png")
# The unit's 2017 cuts (77 files) are entirely transparent: no precipitation echoes that day, so the
# frame shows the bare panel. Reinitializing with a 12-frame list that covers the window and carries
# echoes (the US radar+satellite sample loop) proves the replacement and the animation. Only the first
# 12 of the scene's 35 animPos steps fall inside a 12-frame clip, hence several snapshots.
alt = VLN.rsplit("\\", 3)[0] + r"\Data\SampleData\USRadSat.vln" if "Volatile" in VLN else VLN
answers = block([base + f"imageLoadFileName SET {alt}", base + "init INVOKE"])
check(all("ERROR" not in a for a in answers), f"second init accepted ({answers!r})")
time.sleep(1.5)
# The 12-frame clip only shows while animPos (1..35 over ~4 s, looping) is inside it, and the old
# picture stays until the first new frame is displayed, so sample for a couple of loop periods.
alt_shots = []
deadline = time.time() + 9.0
while time.time() < deadline and len(alt_shots) < 24:
    alt_shots.append(snapshot(f"4-alt-loop-{len(alt_shots)}.png"))
    time.sleep(0.3)
old = (sample_a, sample_b, real_a)
distinct = {h for h in alt_shots if h and h not in old}
check(len(distinct) >= 1, "reinitializing replaces the previous frames")
check(len(distinct) >= 2, f"the reinitialized loop animates ({len(distinct)} new distinct frames in {len(alt_shots)} snapshots)")

# Pushbuttons stop / play: accepted (playMode 3 shows animPos regardless of the running flag).
stopped, played = block([base + "stop INVOKE", base + "play INVOKE"])
check("ERROR" not in stopped and "ERROR" not in played, f"stop/play pushbuttons accepted ({stopped!r}, {played!r})")
snapshot("6-after-play.png")

block(["MAIN EXIT"], respond=False)
print("FAILURES:", len(failures))
sys.exit(1 if failures else 0)
