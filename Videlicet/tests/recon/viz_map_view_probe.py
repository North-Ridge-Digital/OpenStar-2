"""Push an i2-style CWM map view (CMR path, I2Map lon/lat/width, getCmr) into a map scene through
`videlicet serve` and snapshot, to see whether a location's basemap renders.

usage: python viz_map_view_probe.py <out.png> <scene as in the pool, e.g. domestic/Azul/Main/NowMetroMap>
           <cmr file name> <lon> <lat> <width> [port] [--manager <tree path> --layout <tree path>]
--manager/--layout: also send what the controller sends after a map push (VizScene.cs), I2RoadLabelManager Cut and
Place on the manager container and I2DesignAutoLayout Place on the layout container, e.g. for
domestic/Azul/Main/NowMetroMap: --manager 1/1/1/4/2/1 --layout 1/1/1/3 (TREE paths, 1-based child indices).
"""
import datetime
import os
import re
import socket
import sys
import time

out, scene, cmr, lon, lat, width = sys.argv[1:7]
port = int(sys.argv[7]) if len(sys.argv) > 7 and not sys.argv[7].startswith("--") else 6100
manager = sys.argv[sys.argv.index("--manager") + 1] if "--manager" in sys.argv else None
layout = sys.argv[sys.argv.index("--layout") + 1] if "--layout" in sys.argv else None
VIZ = "SCENE*" + scene
tcp = socket.create_connection(("127.0.0.1", port), timeout=120)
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
for c in (f"{VIZ}*TREE*1/1/1*FUNCTION*CWMClient*CMR SET D:\\TWC\\I2\\Maps\\{cmr}",
          f"{VIZ}*TREE*1/1/1*FUNCTION*I2Map*CmrLon SET {lon}",
          f"{VIZ}*TREE*1/1/1*FUNCTION*I2Map*CmrLat SET {lat}",
          f"{VIZ}*TREE*1/1/1*FUNCTION*I2Map*CmrWidth SET {width}",
          f"{VIZ}*TREE*1/1/1*FUNCTION*I2Map*getCmr INVOKE"):
    print(c.split("*FUNCTION*")[-1], repr(block([c])[0]))
if manager:
    print("Cut:", repr(block([f"{VIZ}*TREE*{manager}*FUNCTION*I2RoadLabelManager*Cut INVOKE"])[0]))
    print("Place:", repr(block([f"{VIZ}*TREE*{manager}*FUNCTION*I2RoadLabelManager*Place INVOKE"])[0]))
if layout:
    print("Layout:", repr(block([f"{VIZ}*TREE*{layout}*FUNCTION*I2DesignAutoLayout*Place INVOKE"])[0]))
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(3)
time.sleep(4)
print("snapshot:", block([f"RENDERER SNAPSHOT {os.path.abspath(out)} RGB"])[0] or "ok")
tcp.close()
