"""Push i2-style ControlDPObject data (no direct GEOM SET) into the Azul
weather-animation scenes through `videlicet serve` and snapshot.

The refs come from each scene's *_SceneRefs.xml ("DataObject.<data>.<container>.");
the command and value quoting are VizDataObject.ExecuteLoadCommands:
  <scene>*TREE*<container>*FUNCTION*ControlDPObject*input SET key=""value"";...
Data3DObject then issues its own "#id*GEOM SET GEOM*<prefix><code>".
See docs/DATA3DOBJECT_SCHEMA_GENERATION.md.

usage: python viz_skyicon_push_replay.py <out-dir> <scene> [host] [port]
  scene: 36hr (36hrAnimatedForecast2) or now (NowWeatherAnimation)
"""
import datetime
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
WHICH = sys.argv[2]
HOST = sys.argv[3] if len(sys.argv) > 3 else "127.0.0.1"
PORT = int(sys.argv[4]) if len(sys.argv) > 4 else 6100
if WHICH == "36hr":
    SCENE = "domesticSD/Azul/Main/36hrAnimatedForecast2"
    PUSHES = [("1/1/1/2/2/2/1/2/1", {"skyIconCode": "Ra", "altDayPart": "Tonight", "tempHigh": "71"}),
              ("1/1/1/2/2/2/1/2/2", {"skyIconCode": "NClr", "altDayPart": "Tomorrow", "tempLow": "49"})]
    TIMES = (("t2", 2.0), ("t9", 7.0))
elif WHICH == "now":
    SCENE = "domesticSD/Azul/Main/NowWeatherAnimation"
    PUSHES = [("1/1/1", {"skyIconCode": "Sn", "temp": "28", "pressureTrend": "rising"})]
    TIMES = (("t3", 3.0),)
else:
    raise SystemExit("scene must be 36hr or now")
VIZ = "SCENE*" + SCENE
os.makedirs(OUT, exist_ok=True)
tcp = socket.create_connection((HOST, PORT), timeout=30)
number = 0


def read_answers(count, data=b""):
    answers = []
    while len(answers) < count:
        while b"\0" not in data:
            chunk = tcp.recv(16384)
            if not chunk:
                raise RuntimeError("server closed the connection")
            data += chunk
        text, data = data.split(b"\0", 1)
        answers.append(text.decode("latin-1"))
    return answers


def block(commands):
    global number
    wire = b""
    for c in commands:
        number += 1
        wire += f"{number} {c}\0".encode("latin-1")
    tcp.sendall(wire)
    return [re.sub(r"^[0-9]+ ", "", a, count=1) for a in read_answers(len(commands))]


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
print("load:", block([f"{VIZ} LOAD"])[0][:200])
for container, values in PUSHES:
    payload = "".join(f'{k}=""{v}"";' for k, v in values.items())
    print("push", container, repr(block([f"{VIZ}*TREE*{container}*FUNCTION*ControlDPObject*input SET {payload}"])[0]))
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(3)
for label, wait in TIMES:
    time.sleep(wait)
    path = os.path.abspath(os.path.join(OUT, f"{label}.png"))
    print(label, "snapshot:", block([f"RENDERER SNAPSHOT {path} RGB"])[0] or "ok")
tcp.close()
