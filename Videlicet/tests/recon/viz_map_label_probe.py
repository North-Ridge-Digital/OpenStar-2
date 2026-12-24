"""Replay one scene's controller commands from a saved controller-transcript.jsonl through `videlicet serve` and
snapshot it, to see the map label layout (cities and roads) without a 10 minute playlist render.

usage: python viz_map_label_probe.py <controller-transcript.jsonl> <scene, e.g. domestic/Azul/Main/RegionalDoppler>
           <out.png> [port] [--wait seconds]

The commands are the controller's own (`>` records mentioning the scene), minus the timed STAGE / REND ones, with the
`#id` of copied containers rewritten to the ids this server hands out. Start the server first, e.g.
    set LABEL_DEBUG=1
    build\\videlicet.exe serve <pool> --maps <maps\\TWC\\I2\\Maps> --video 1920 1080 1.777778 0
"""
import datetime
import json
import os
import re
import socket
import sys
import time

transcript, scene, out = sys.argv[1:4]
port = int(sys.argv[4]) if len(sys.argv) > 4 and not sys.argv[4].startswith("--") else 6100
wait = float(sys.argv[sys.argv.index("--wait") + 1]) if "--wait" in sys.argv else 4.0
VIZ = "SCENE*" + scene
tcp = socket.create_connection(("127.0.0.1", port), timeout=120)
number = 0


buffer = b""


def read_message():
    global buffer
    while b"\0" not in buffer:
        chunk = tcp.recv(16384)
        if not chunk:
            raise RuntimeError("server closed the connection")
        buffer += chunk
    text, buffer = buffer.split(b"\0", 1)
    return text.decode("latin-1")


def read_answers(count):
    return [read_message() for _ in range(count)]


def block(commands):
    """Send the commands and return the answers by command number (messages that carry another number are skipped)."""
    global number
    wire, wanted = b"", []
    for c in commands:
        number += 1
        wanted.append(number)
        wire += f"{number} {c}\0".encode("latin-1")
    tcp.sendall(wire)
    answers = {}
    while len(answers) < len(wanted):
        message = read_message()
        head, _, rest = message.partition(" ")
        if head.isdigit() and int(head) in wanted:
            answers[int(head)] = rest
        elif message.startswith("ERROR"):
            answers[wanted[len(answers)]] = message
    return [answers[n] for n in wanted]


def tc(when):
    frames = int(when.microsecond / 1000 * 29.97 / 1000 + 0.5)
    return when.strftime("%H:%M:%S") + ":%02d" % frames


records = [json.loads(line) for line in open(transcript, encoding="utf-8")]
sent, answers = {}, {}
for r in records:
    if r["k"] in (">", "<"):
        head, _, rest = r["x"].partition(" ")
        (sent if r["k"] == ">" else answers)[head] = rest
commands = []
for head, command in sent.items():
    if not command.startswith(VIZ) or re.match(r"T\d", command):
        continue
    if "STAGE START" in command or "SET_OBJECT_ONCE" in command or "*STAGE*DIRECTOR" in command:
        continue
    commands.append((command, answers.get(head, "")))
block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])
print("load:", block([f"{VIZ} LOAD"])[0][:200])
ids = {}
for command, expected in commands:
    command = re.sub(r"#(\d+)", lambda m: ids.get(m.group(0), m.group(0)), command)
    answer = block([command])[0]
    if " COPY " in command and expected.startswith("#") and answer.startswith("#"):
        ids[expected.split()[0]] = answer.split()[0]
    print(command[len(VIZ):][:150], "->", repr(answer[:80]))
start = "T" + tc(datetime.datetime.now(datetime.timezone.utc) + datetime.timedelta(seconds=1.0))
tcp.sendall("".join(f"{c}\0" for c in [
    f"{start} {VIZ}*STAGE SHOW 0.0", f"{start} REND*2 SET_OBJECT_ONCE {VIZ}", f"{start} {VIZ}*STAGE START"]).encode())
read_answers(3)
time.sleep(wait)
print("snapshot:", block([f"RENDERER SNAPSHOT {os.path.abspath(out)} RGB"])[0] or "ok")
tcp.close()
