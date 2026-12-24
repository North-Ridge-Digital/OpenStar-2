"""Drive a Scroller through `videlicet serve` the way the i2 controller does.

Command shapes follow G:/i2Decompilation-33F63/TWC.RenderController/RenderController/Viz
(VizDataTable.ExecuteLoadCommands, VizScene.InitScrollers, VizScroller.LoadData),
including the ControlAction onEnter -> I2Scroller OnScrollEvent -> reinitialize chain.
See docs/SCROLLER_EVIDENCE.md and docs/VIZ_COMMAND_PROTOCOL.md.

usage: python viz_scroller_replay.py <out-dir> [host] [port]
"""
import os
import re
import socket
import sys
import time

OUT = sys.argv[1]
HOST = sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1"
PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 6100
SCENE = "domesticSD/BulletinCrawl/BulletinCrawl"
VIZ = "SCENE*" + SCENE
# VIDELICET_REPLAY_NO_SOURCE_CHANGE=1: skip OnElementSourceChanged (negative control).
NEGATIVE = os.environ.get("VIDELICET_REPLAY_NO_SOURCE_CHANGE") == "1"
os.makedirs(OUT, exist_ok=True)
tcp = socket.create_connection((HOST, PORT), timeout=60)
number = 0
failures = []


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message)
    if not ok:
        failures.append(message)


def block(commands):
    global number
    wire, numbers = b"", []
    for c in commands:
        number += 1
        numbers.append(number)
        wire += f"{number} {c}\0".encode("latin-1")
    tcp.sendall(wire)
    data, out = b"", []
    while len(out) < len(commands):
        while b"\0" not in data:
            data += tcp.recv(16384)
        text, data = data.split(b"\0", 1)
        match = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", text.decode("latin-1"), re.S)
        check(match is not None and int(match["n"]) == numbers[len(out)], f"answer numbered {numbers[len(out)]}")
        out.append(match["r"] if match else text.decode("latin-1"))
    return out


def one(command):
    return block([command])[0]


def snapshot(name):
    path = os.path.abspath(os.path.join(OUT, name))
    if os.path.exists(path):
        os.remove(path)
    check(one(f"RENDERER SNAPSHOT {path} RGB") == "" and os.path.exists(path), f"snapshot {name}")
    return path


block(["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON"])

# VizScene.LoadScene first, then VizDataTable.ExecuteLoadCommands:
# "<device>*PARAMETER*Data SET Table[key] = {{field = ""value"";...}};"
check(one(f"SCENE*{SCENE} LOAD") == "1", "scene load")
rows = {1: ("VIDELICET CRAWL ONE", "FIRST"), 2: ("VIDELICET CRAWL TWO", "SECOND"), 3: ("VIDELICET CRAWL THREE", "THIRD")}
for key, (text, label) in rows.items():
    r = one(f'DEVICE*7*PARAMETER*Data SET LocalBulletinTable[{key}] = {{{{text = ""{text}"";label = ""{label}"";}}}};')
    check("ERROR" not in r, f"table row {key} ({r!r})")

# VizScene.InitScrollers: "<scene>*TREE*<ref>*GEOM GET" answers GEOM*#<nodeId>.
geom = one(f"{VIZ}*TREE*$Scroller*GEOM GET")
match = re.match(r"^GEOM\*#(?P<nodeId>[0-9]+)$", geom)
check(match is not None, f"GEOM GET node id ({geom!r})")
node = match["nodeId"] if match else "0"

def load_data(rows, immediate):
    """VizScroller.LoadData: one ControlAction container per element, chained
    ADD BOTTOM from the previous one, then ScrollTime/active/source and either
    reinitialize (immediateReplace) or I2Scroller OnElementSourceChanged."""
    base, parts, added = "$Scroller", [], []
    for key in rows:
        path = one(f"{VIZ}*TREE*{base} ADD BOTTOM")
        check(re.match(r"^[0-9]+(/[0-9]+)*$", path) is not None, f"ADD BOTTOM answers a level path ({path!r})")
        base = path
        check(one(f"{VIZ}*TREE*{path}*NAME SET ControlAction_{key}") == "", f"NAME SET ControlAction_{key}")
        check(one(f"{VIZ}*TREE*{path}*NAME GET") == f"ControlAction_{key}", "NAME GET")
        check(one(f"{VIZ}*TREE*{path}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction") == "",
              f"FUNCTION SET BUILT_IN*FUNCTION*ControlAction on {path}")
        check(one(f"{VIZ}*TREE*{path}*FUNCTION*ControlAction*field_id SET PUSH_I2Scroller_{key}") == "", "field_id SET")
        # The controller's action (I2Scroller OnScrollEvent INVOKE), plus an ACTIVE SET 0
        # marker so this client can observe that this ControlAction's action ran.
        # The controller addresses the ControlAction container by its numeric level
        # path; a later LoadData inserts after $Scroller and shifts those paths, so
        # an old element's onEnter could reach a new container. Addressing it by
        # its unique name keeps each batch's onEnter on its own ControlAction.
        named = "$ControlAction_" + str(key)
        action = f"{VIZ}*TREE*$Scroller*FUNCTION*I2Scroller*OnScrollEvent INVOKE;{VIZ}*TREE*{named}*ACTIVE SET 0;"
        check(one(f"{VIZ}*TREE*{path}*FUNCTION*ControlAction*action SET {action}") == "", "action SET")
        parts.append(f"(design1 (,onEnter, {VIZ}*TREE*{named}*FUNCTION*ControlAction*input SET 1)"
                     f" (design1,DPVariable,LocalBulletinTable[{key}]) (linkedObject,DPVariable,LocalBulletinTable[{key}]))")
        added.append((key, named))
    source = " ".join(parts) + ";"
    # cmd6 exactly as the controller formats it, including the stray ')'.
    check(one(f"{VIZ}*TREE*$Scroller*FUNCTION*I2Scroller*ScrollTime SET 1800)") == "", "I2Scroller ScrollTime SET")
    check(one(f"GEOM*#{node}*active SET 1") == "", "active SET")
    check(one(f"GEOM*#{node}*source SET {source}") == "", "source SET")
    check(one(f"GEOM*#{node}*source GET") == source, "source GET round trip")
    if immediate:
        check(one(f"GEOM*#{node}*reinitialize INVOKE") == "", "reinitialize INVOKE")
    elif NEGATIVE:
        print("NOTE negative control: OnElementSourceChanged not sent")
    else:
        check(one(f"{VIZ}*TREE*$Scroller*FUNCTION*I2Scroller*OnElementSourceChanged INVOKE") == "",
              "I2Scroller OnElementSourceChanged INVOKE")
    return added


def wait_for_markers(added, seconds):
    deadline, pending = time.time() + seconds, dict(added)
    while pending and time.time() < deadline:
        for key, path in list(pending.items()):
            if one(f"{VIZ}*TREE*{path}*ACTIVE GET") == "0":
                del pending[key]
        time.sleep(0.5)
    return pending


# VizScroller.LoadData with immediateReplace.
first_batch = load_data(list(rows), True)
block([f"REND*2 SET_OBJECT {VIZ}", f"{VIZ}*STAGE START"])
missing = wait_for_markers(first_batch, 30)
check(not missing, f"element onEnter ran each ControlAction's action (missing {sorted(missing)})")
time.sleep(1.0)
first = snapshot("scroller-1.png")
time.sleep(6.0)
second = snapshot("scroller-2.png")
check(open(first, "rb").read() != open(second, "rb").read(), "crawl moved between snapshots")

# Replacement after the next scroll event: new rows, no immediate reinitialize.
# The second batch's onEnter markers can only appear once an entering first-batch
# element's ControlAction invoked I2Scroller OnScrollEvent and the per-field
# GEOM*#n*reinitialize INVOKE restarted the Scroller on the new source.
more = {4: ("VIDELICET CRAWL FOUR", "FOURTH"), 5: ("VIDELICET CRAWL FIVE", "FIFTH")}
for key, (text, label) in more.items():
    r = one(f'DEVICE*7*PARAMETER*Data SET LocalBulletinTable[{key}] = {{{{text = ""{text}"";label = ""{label}"";}}}};')
    check("ERROR" not in r, f"table row {key} ({r!r})")
second_batch = load_data(list(more), False)
check(all(one(f"{VIZ}*TREE*{p}*ACTIVE GET") == "1" for _, p in second_batch), "second batch not yet entered")
if NEGATIVE:
    missing = wait_for_markers(second_batch, 45)
    check(len(missing) == len(second_batch), "negative control: without OnElementSourceChanged the new source never runs")
else:
    missing = wait_for_markers(second_batch, 120)
    check(not missing, f"next OnScrollEvent reinitialized the Scroller on the new source (missing {sorted(missing)})")
snapshot("scroller-3.png")

tcp.sendall(b"-1 MAIN EXIT\0")
print("FAILURES:", len(failures))
sys.exit(1 if failures else 0)
