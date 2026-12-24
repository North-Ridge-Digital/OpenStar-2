"""Load one scene through `videlicet serve`, play it, snapshot, then push
ControlDPObject inputs (i2 RenderController shapes, docs/VIZ_COMMAND_PROTOCOL.md)
and snapshot again. Used to verify data plugins end to end.

usage: python viz_scene_data_replay.py <out-dir> <scene-location> <seconds>
           [<tree-path>=<input> ...] [--host H] [--port P]
The tree path is the 1-based SCENE*TREE path of the ControlDPObject's container.
"""
import datetime
import os
import re
import socket
import sys
import time

args = sys.argv[1:]
host, port = "127.0.0.1", 6100
if "--host" in args:
    i = args.index("--host"); host = args[i + 1]; del args[i:i + 2]
if "--port" in args:
    i = args.index("--port"); port = int(args[i + 1]); del args[i:i + 2]
OUT, SCENE, SECONDS = args[0], args[1], float(args[2])
PUSHES = [a.split("=", 1) for a in args[3:]]
VIZ = "SCENE*" + SCENE
os.makedirs(OUT, exist_ok=True)
tcp = socket.create_connection((host, port), timeout=60)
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


def snapshot(name):
    path = os.path.abspath(os.path.join(OUT, name))
    print(name, block([f"RENDERER SNAPSHOT {path} RGB"])[0] or "ok")


block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
print("load:", block([f"{VIZ} LOAD"])[0][:200])
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(3)
time.sleep(1.0 + SECONDS)
snapshot("loaded.png")
for path, value in PUSHES:
    r = block([f"{VIZ}*TREE*{path}*FUNCTION*ControlDPObject*input SET {value}"])[0]
    print(f"push {path}: {r!r}")
time.sleep(0.5)
snapshot("pushed.png")
tcp.sendall(b"-1 MAIN EXIT\0")
