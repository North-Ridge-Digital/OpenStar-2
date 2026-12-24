"""Drive Data3DObject weather-animation swaps through `videlicet serve`.

Loads 36hrAnimatedForecast2, pushes an i2-style ControlDPObject input with a
new skyIconCode for the first daypart (Data3DObject then sends
"#id*GEOM SET GEOM*domesticSD/icons/weather_animations/<code>"), sends the
same CONTAINER GEOM SET directly for the second daypart's icon container,
plays the stage and snapshots. See docs/DATA3DOBJECT_GEOM_SWAP.md.

usage: python viz_geom_swap_replay.py <out-dir> [code1] [code2] [host] [port]
"""
import datetime
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
CODE1 = sys.argv[2] if len(sys.argv) > 2 else "Cld"
CODE2 = sys.argv[3] if len(sys.argv) > 3 else "Fog"
HOST = sys.argv[4] if len(sys.argv) > 4 else "127.0.0.1"
PORT = int(sys.argv[5]) if len(sys.argv) > 5 else 6100
SCENE = "domesticSD/Azul/Main/36hrAnimatedForecast2"
VIZ = "SCENE*" + SCENE
ROTATION1 = "1/1/1/2/2/2/1/2/1"             # DataObject + ControlDPObject, first daypart
ICON1 = "1/1/1/2/2/2/1/2/1/1/1/1"           # Data3DObject container, first daypart
ICON2 = "1/1/1/2/2/2/1/2/2/1/1/1"           # Data3DObject container, second daypart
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
print("push:", repr(block([f'{VIZ}*TREE*{ROTATION1}*FUNCTION*ControlDPObject*input SET skyIconCode=""{CODE1}"";'])[0]))
if os.environ.get("VIDELICET_REPLAY_DIRECT_ICON1"):
    print("geom set 1:", repr(block([f"{VIZ}*TREE*{ICON1}*GEOM SET GEOM*domesticSD/icons/weather_animations/{CODE1}"])[0]))
print("geom set:", repr(block([f"{VIZ}*TREE*{ICON2}*GEOM SET GEOM*domesticSD/icons/weather_animations/{CODE2}"])[0]))
print("geom get:", repr(block([f"{VIZ}*TREE*{ICON2}*GEOM GET"])[0]))
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(3)
for label, wait in (("t2", 2.0), ("t4", 2.0)):
    time.sleep(wait)
    path = os.path.abspath(os.path.join(OUT, f"{label}.png"))
    print(label, "snapshot:", block([f"RENDERER SNAPSHOT {path} RGB"])[0] or "ok")
tcp.close()
