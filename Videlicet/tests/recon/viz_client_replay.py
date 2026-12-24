"""Replay i2 RenderController traffic against `videlicet serve`.

Command shapes follow G:/i2Decompilation-33F63/TWC.RenderController/RenderController/Viz
(VizConnection.SendReset/InitEngine, VizScene.LoadScene/SendBackgroundLoad,
VizDataObject.ExecuteLoadCommands, VizWindow.ScheduleScenePlayback,
VizDirector.ScheduleEvents). See docs/VIZ_COMMAND_PROTOCOL.md.

usage: python viz_client_replay.py <out-dir> [scene-location] [host] [port]
"""
import datetime
import hashlib
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
SCENE = sys.argv[2] if len(sys.argv) > 2 else "domesticSD/Azul/Main/7DayForecastHigh"
HOST = sys.argv[3] if len(sys.argv) > 3 else "127.0.0.1"
PORT = int(sys.argv[4]) if len(sys.argv) > 4 else 6100
VIZ = "SCENE*" + SCENE
os.makedirs(OUT, exist_ok=True)

udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
udp.bind(("0.0.0.0", 7100))
udp.settimeout(30)
tcp = socket.create_connection((HOST, PORT), timeout=30)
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
    """VizConnection.BuildVizCommandString: "<n> cmd\\0" or "-1 cmd\\0"."""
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
    """VizCommandBlock(Scheduled): "T<hh:mm:ss:ff> cmd\\0", raw answers."""
    tcp.sendall(b"".join(f"{c}\0".encode("ascii") for c in commands))
    answers = read_answers(len(commands))
    for a in answers:
        check(re.match(r"^T[0-9]+:[0-9]+:[0-9]+:[0-9]+ +(?P<id>[0-9]*) *.*$", a) is not None,
              f"timed answer shape {a!r}")
    return answers


def tc(when):
    """TWC.Util.DateTimeFrames.Time, UTC."""
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


def snapshot(name):
    path = os.path.abspath(os.path.join(OUT, name))
    r = block([f"RENDERER SNAPSHOT {path} RGB"])[0]
    check(r == "" and os.path.exists(path), f"snapshot {name} ({r!r})")
    return hashlib.sha256(open(path, "rb").read()).hexdigest() if os.path.exists(path) else None


# VizConnection.SendReset + InitEngine
reset = block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON", "DEVICE*4*PARAMETER*Reset INVOKE"])
check(reset[1] == "OK", f"CLEANUP answers OK ({reset!r})")
block(["PLAY INIT", "PLAY*MODE SET NEXT", "PLAY CLEAR",
       "FEEDBACK*CLIENT ADD localhost 7100",
       "FEEDBACK*COMMAND ADD localhost 7100 BACKGROUND_LOADING"], respond=False)
required = block(["SCENE*I2SDRequiredScene LOAD", "REND*1 SET_OBJECT SCENE*I2SDRequiredScene",
                  "SCENE*I2SDRequiredScene*STAGE START"])
check(all("ERROR" not in a for a in required), f"required scene loads ({required!r})")
before = snapshot("0-required-only.png")

# VizScene.LoadScene -> SendBackgroundLoad
loaded = block([f"BACKGROUND LOAD {VIZ}"])[0]
check(loaded in ("OK", "OK - already loaded!"), f"background load answer {loaded!r}")
begin = end = False
while not end:
    payload = udp.recv(1024).decode("ascii")
    text = payload[:payload.index("\0")]
    begin |= text == f"BACKGROUND BEGIN {VIZ}"
    end = text == f"BACKGROUND END {VIZ}"
check(begin and end, "BACKGROUND BEGIN/END datagrams")
report = block([f"BACKGROUND*REPORT GET {VIZ} REMOVE"])[0]
print("report:", report.strip())
check(report.startswith("#") and f"<{VIZ}>" in report, "load report tree")

# VizDataObject.ExecuteLoadCommands: one ControlDPObject input per day panel.
days = ["MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"]
for i, day in enumerate(days):
    fields = {"dayOfWeek": day, "tempHigh": str(90 - 3 * i), "tempLow": str(60 - 2 * i),
              "shortFcst": "Sunny", "iconCode": "32"}
    payload = "".join(f'{k}=""{v}"";' for k, v in fields.items())
    r = block([f"{VIZ}*TREE*1/1/3/1/{i + 2}*FUNCTION*ControlDPObject*input SET {payload}"])[0]
    check("ERROR" not in r, f"day {i + 1} data ({r!r})")

# VizWindow.ScheduleScenePlayback (window 1 -> REND*2) + VizDirector.ScheduleEvents
start = datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.5)
t = "T" + tc(start)
answers = timed([f"{t} {VIZ}*STAGE*DIRECTOR*Default*KEY*$7-DayForecastPause*PAUSE_LENGTH SET 10.0",
                 f"{t} {VIZ}*STAGE SHOW 0.0",
                 f"{t} REND*2 SET_OBJECT_ONCE {VIZ}",
                 f"{t} {VIZ}*STAGE START"])
time.sleep(5.0)
layer = block(["REND*2 GET_OBJECT"])[0]
check(layer == VIZ, f"layer 2 holds the scene ({layer!r})")
info = block(["SCENE INFO"])[0]
check(f"loc=<{SCENE}> ref=1" in info, f"scene info reference count ({info!r})")
after = snapshot("1-playing.png")
check(before is not None and after is not None and before != after, "frame changed after playback")

# VizWindow.Clear(time) + VizScene.ScheduleClose (without DELETE: Videlicet never deletes pool files)
clear = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=0.5))
timed([f"{clear} REND*2 SET_OBJECT", f"{clear} {VIZ} CLOSE", f"{clear} SCENE INFO"])
time.sleep(1.5)
info = block(["SCENE INFO"])[0]
check(f"loc=<{SCENE}>" not in info, f"scene closed after SET_OBJECT_ONCE layer clear ({info!r})")
cleared = snapshot("2-cleared.png")
check(cleared == before, "cleared frame matches the required-scene-only frame")

block(["MAIN EXIT"], respond=False)
print("FAILURES:", len(failures))
sys.exit(1 if failures else 0)
