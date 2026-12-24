"""Drive DataAction/DataActionTable/DataCondition through `videlicet serve`.

Same i2 RenderController command shapes as viz_client_replay.py (see
docs/VIZ_COMMAND_PROTOCOL.md), but the per-day ControlDPObject input carries
full day names and severeWxQualifierDay codes so 7DayForecastHigh's action
plugins run (docs/DATA_EXPRESSION.md). Prints the scene's DataPool values
the actions write and snapshots the playing frame.

usage: python viz_data_action_replay.py <out-dir> [host] [port]
"""
import datetime
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
HOST = sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1"
PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 6100
SCENE = "domesticSD/Azul/Main/7DayForecastHigh"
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
    wire, numbers = b"", []
    for c in commands:
        number += 1
        numbers.append(number)
        wire += f"{number} {c}\0".encode("latin-1")
    tcp.sendall(wire)
    return [re.sub(r"^[0-9]+ ", "", a, count=1) for a in read_answers(len(commands))]


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
print("load:", block([f"{VIZ} LOAD"])[0][:200])
days = ["MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY", "SUNDAY"]
severe = {0: "Q9355", 2: "Q9005"}
for i, day in enumerate(days):
    fields = {"dayOfWeek": day, "tempHigh": str(90 - 3 * i), "tempLow": str(60 - 2 * i),
              "shortFcst": "Sunny", "iconCode": "32", "severeWxQualifierDay": severe.get(i, "")}
    payload = "".join(f'{k}=""{v}"";' for k, v in fields.items())
    r = block([f"{VIZ}*TREE*1/1/3/1/{i + 2}*FUNCTION*ControlDPObject*input SET {payload}"])[0]
    print(f"day {i + 1}: {r!r}")
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE*DIRECTOR*Default*KEY*$7-DayForecastPause*PAUSE_LENGTH SET 10.0",
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(4)
time.sleep(4.0)
path = os.path.abspath(os.path.join(OUT, "playing.png"))
print("snapshot:", block([f"RENDERER SNAPSHOT {path} RGB"])[0] or "ok")
# A repeated push: handlers fire in registration order (DataField::fireHandlers
# 1000B880), so DataActionTable's $(#misc_6) sees the value DataAction wrote
# on the previous change, not the one it writes in the same change.
for i, day in enumerate(days):
    code = severe.get(i, "")
    block([f"{VIZ}*TREE*1/1/3/1/{i + 2}*FUNCTION*ControlDPObject*input SET severeWxQualifierDay=\"\"{code}\"\";"])
time.sleep(0.5)
path = os.path.abspath(os.path.join(OUT, "repeated.png"))
print("snapshot:", block([f"RENDERER SNAPSHOT {path} RGB"])[0] or "ok")
tcp.sendall(b"-1 MAIN EXIT\0")
