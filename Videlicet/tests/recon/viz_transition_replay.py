"""Replay an i2 window-1 transition against `videlicet serve`.

Command shapes follow G:/i2Decompilation-33F63/TWC.RenderController/RenderController/Viz:
VizConnection.InitEngine ("PLAY INIT", "PLAY*MODE SET NEXT", "PLAY CLEAR"),
VizWindow.LoadTransition (background load of the TransitionMap scene) and the
vizLayer == 2 branch of VizWindow.ScheduleScenePlayback (PLAY*MAIN_LAYER SET BACK,
PLAY*SCENE*NAME/SWITCH/DURATION*ACTIVE/DURATION*TIME SET, PLAY TAKE).

The real TransitionMap.xml (C:/D:\\Program Files\\TWC\\I2\\Managed\\Config) maps
every transition to a transitions/HD* scene with duration 2, but no local pool
contains those scenes. A corpus scene therefore stands in for the transition
scene. It does not texture from IMAGE*dynamic/layer1/2, so mid-transition
frames show only the stand-in.
See docs/TRANSITIONS.md.

usage: python viz_transition_replay.py <out-dir> [host] [port]
"""
import datetime
import hashlib
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
HOST = sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1"
PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 6100
FIRST = "SCENE*domesticSD/Azul/Main/7DayForecastHigh"
SECOND = "SCENE*domesticSD/Azul/Main/AirQualityForecast"
TRANSITION = "SCENE*domesticSD/Azul/Back/Back"  # stand-in for a TransitionMap scene
MISSING = "SCENE*transitions/HDFade"  # TransitionMap "Fade"; not in the local pool
DURATION = 2  # TransitionInfo.duration is an int (Convert.ToInt32), sent as seconds
os.makedirs(OUT, exist_ok=True)

udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
udp.bind(("0.0.0.0", 7100))
udp.settimeout(30)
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
        answers.append(text.decode("ascii"))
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
        check(match is not None and int(match["n"]) == n, f"answer numbered {n}: {answer!r}")
        out.append(match["r"] if match else answer)
    return out


def timed(commands):
    tcp.sendall(b"".join(f"{c}\0".encode("ascii") for c in commands))
    return read_answers(len(commands))


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


def snapshot(name):
    path = os.path.abspath(os.path.join(OUT, name))
    r = block([f"RENDERER SNAPSHOT {path} RGB"])[0]
    check(r == "" and os.path.exists(path), f"snapshot {name} ({r!r})")
    return hashlib.sha256(open(path, "rb").read()).hexdigest() if os.path.exists(path) else None


def background_load(viz):
    loaded = block([f"BACKGROUND LOAD {viz}"])[0]
    if not loaded.startswith("OK"):
        return loaded
    end = False
    while not end:
        payload = udp.recv(1024).decode("ascii")
        end = payload[:payload.index("\0")] == f"BACKGROUND END {viz}"
    return block([f"BACKGROUND*REPORT GET {viz} REMOVE"])[0]


def play_transition(viz, transition, seconds_ahead=1.0):
    """VizWindow.ScheduleScenePlayback, vizTransition != null && vizLayer == 2."""
    start = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=seconds_ahead)
    t = "T" + tc(start)
    return timed([f"{t} PLAY*MAIN_LAYER SET BACK",
                  f"{t} PLAY*SCENE*NAME SET {viz}",
                  f"{t} PLAY*SCENE*SWITCH SET {transition}",
                  f"{t} PLAY*SCENE*DURATION*ACTIVE SET ON",
                  f"{t} PLAY*SCENE*DURATION*TIME SET {DURATION}",
                  f"{t} PLAY TAKE"]), start


def layer(n):
    return block([f"REND*{n} GET_OBJECT"])[0]


def wait_until(when, extra):
    delay = (when - datetime.datetime.now(datetime.timezone.utc)).total_seconds() + extra
    if delay > 0:
        time.sleep(delay)


# VizConnection.SendReset + InitEngine
block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
block(["PLAY INIT", "PLAY*MODE SET NEXT", "PLAY CLEAR",
       "FEEDBACK*CLIENT ADD localhost 7100",
       "FEEDBACK*COMMAND ADD localhost 7100 BACKGROUND_LOADING"], respond=False)
block(["SCENE*I2SDRequiredScene LOAD", "REND*1 SET_OBJECT SCENE*I2SDRequiredScene",
       "SCENE*I2SDRequiredScene*STAGE START"])
check(block(["PLAY*MODE GET"])[0] == "NEXT", "play mode NEXT")
check(block(["PLAY*MAIN_LAYER GET"])[0] == "MIDDLE", "playlist main layer defaults to MIDDLE (6)")
required = snapshot("0-required.png")

# Missing transition scene: the switch is abandoned and the product never airs.
play_transition("SCENE*domesticSD/Azul/Main/7DayForecastHigh", MISSING)
time.sleep(2.5)
check(layer(1) == "SCENE*I2SDRequiredScene", "missing transition scene: back layer unchanged")
check(layer(7) == "", "missing transition scene: main layer unchanged")

# VizWindow.LoadTransition + VizScene.LoadScene background loads.
for viz in (TRANSITION, FIRST, SECOND):
    print("report:", background_load(viz).strip())

# First product through the transition.
_, start1 = play_transition(FIRST, TRANSITION)
wait_until(start1, 0.4)
mid1 = layer(1)
check(mid1 == TRANSITION, f"during the switch the transition scene is on BACK ({mid1!r})")
snapshot("1-first-transition.png")
wait_until(start1, DURATION + 1.0)
after1 = layer(1)
check(after1 == FIRST, f"after endSwitch the first product holds BACK ({after1!r})")
first = snapshot("2-first-on-air.png")
check(first is not None and first != required, "first product frame differs from the required-scene frame")

# Second product: outgoing = first, incoming = second.
_, start2 = play_transition(SECOND, TRANSITION)
wait_until(start2, 0.4)
check(layer(1) == TRANSITION, "second switch: transition scene on BACK")
snapshot("3-second-transition.png")
wait_until(start2, DURATION + 1.0)
check(layer(1) == SECOND, "after the second switch the second product holds BACK")
second = snapshot("4-second-on-air.png")
check(second is not None and second not in (first, required), "second product frame differs")
info = block(["SCENE INFO"])[0]
print("scene info:", info)
check("loc=<domesticSD/Azul/Back/Back>" in info, "transition scene stays loaded in the pool")

block(["MAIN EXIT"], respond=False)
print("FAILURES:", len(failures))
sys.exit(1 if failures else 0)
