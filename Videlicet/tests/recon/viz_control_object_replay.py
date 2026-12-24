"""ControlAction method 1 -> ControlObject deferred queue -> ControlObject `in`, through `videlicet serve`.

The controller never addresses ControlObject, so this drives the plugin directly with the
same command shapes it uses for ControlAction (docs/CONTROL_ACTION.md) and checks the
evidenced behavior in docs/CONTROL_OBJECT.md. Run the server with --verbose and pass its
stderr log so the deferred commands (which have no protocol-visible effect on a scene
with empty entry tables) can be observed:

  videlicet serve <pool> --port 6311 --verbose 2> serve.log
  python viz_control_object_replay.py <scene-location> <host> <port> <serve.log>

Checks:
  * a ControlAction (action_method=1) placed under the scene's ControlObject defers its
    action text; nothing executes until the next `ControlObject*in SET`;
  * that `in` runs the incoming command first, then the deferred ones, once;
  * FIRST/MORE/LAST chunks reassemble before running;
  * a ControlAction with no ControlObject above it logs the engine's error.
"""
import re
import socket
import sys
import time

SCENE = sys.argv[1] if len(sys.argv) > 1 else "domesticSD/Azul/Main/7DayForecastHigh"
HOST = sys.argv[2] if len(sys.argv) > 2 else "127.0.0.1"
PORT = int(sys.argv[3]) if len(sys.argv) > 3 else 6100
LOG = sys.argv[4] if len(sys.argv) > 4 else None
VIZ = "SCENE*" + SCENE
tcp = socket.create_connection((HOST, PORT), timeout=60)
number = 0
failures = []
NO_PARENT = "cannot find parent container with ControlObject"
UNRECOGNIZED = "ControlObject: Unrecognized command: "


def check(ok, message):
    print(("PASS " if ok else "FAIL ") + message)
    if not ok:
        failures.append(message)


def one(command):
    global number
    number += 1
    tcp.sendall(f"{number} {command}\0".encode("latin-1"))
    data = b""
    while b"\0" not in data:
        data += tcp.recv(16384)
    text = data.split(b"\0", 1)[0].decode("latin-1")
    match = re.match(r"^(?P<n>[0-9]*) ?(?P<r>.*)$", text, re.S)
    check(match is not None and int(match["n"]) == number, f"answer numbered {number}")
    return match["r"] if match else text


def log_count(needle):
    if not LOG:
        return None
    time.sleep(0.5)
    with open(LOG, encoding="latin-1", errors="replace") as f:
        return sum(1 for line in f if needle in line and not line.startswith(("<", ">")))


one("MAIN SWITCH_EXTERNAL")
one("MAIN CLEANUP")
check(one(f"SCENE*{SCENE} LOAD") == "1", "scene load")
co = f"{VIZ}*TREE*$TopNode*FUNCTION*ControlObject"

# TREE ADD BOTTOM adds a sibling after the base. Next to $TopNode that is a second
# top-level node, with no ControlObject above it; next to $7Day it is a child of TopNode.
orphan = one(f"{VIZ}*TREE*$TopNode ADD BOTTOM")
check(re.match(r"^[0-9]+(/[0-9]+)*$", orphan) is not None, f"top-level ADD BOTTOM answers a path ({orphan!r})")
one(f"{VIZ}*TREE*{orphan}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction")
oca = f"{VIZ}*TREE*{orphan}*FUNCTION*ControlAction"
one(f"{oca}*action_method SET 1")
one(f"{oca}*action SET LIST;")
before = log_count(NO_PARENT)
one(f"{oca}*input SET 1")
after = log_count(NO_PARENT)
if LOG:
    check(after == before + 1, "a ControlAction with no ControlObject above it logs the engine's error")

child = one(f"{VIZ}*TREE*$7Day ADD BOTTOM")
check(re.match(r"^[0-9]+(/[0-9]+)*$", child) is not None, f"child ADD BOTTOM answers a path ({child!r})")
check(one(f"{VIZ}*TREE*{child}*NAME SET ca_test") == "", "NAME SET")
check(one(f"{VIZ}*TREE*{child}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction") == "", "FUNCTION SET ControlAction")
ca = f"{VIZ}*TREE*{child}*FUNCTION*ControlAction"
check(one(f"{ca}*action_method SET 1") == "", "action_method SET 1 (ControlObject)")
check(one(f"{ca}*action SET BOGUS_ONE;BOGUS_TWO;") == "", "action SET")

# Firing the ControlAction only defers: nothing runs and no error is logged.
before = log_count(UNRECOGNIZED)
no_parent = log_count(NO_PARENT)
check(one(f"{ca}*input SET 1") == "", "ControlAction input SET (defers)")
if LOG:
    check(log_count(UNRECOGNIZED) == before, "the deferred commands did not run at ControlAction input")
    check(log_count(NO_PARENT) == no_parent, "the ControlObject above the child was found")
check(one(f"{co}*pending_result_chunks GET") == "0", "no result chunks yet")

# The next `in` runs the incoming command (an unrecognized one) and then the two deferred ones.
check(one(f"{co}*in SET BOGUS_IN 1") == "", "ControlObject in SET <unrecognized command>")
check(one(f"{co}*result GET") == "", "the last (unrecognized) command leaves an empty result")
check(one(f"{co}*error GET") == "", "no error text")
if LOG:
    check(log_count(UNRECOGNIZED + "BOGUS_ONE") == 1 and log_count(UNRECOGNIZED + "BOGUS_TWO") == 1,
          "both deferred commands ran at the next in")
    # A second `in` does not replay the queue.
    one(f"{co}*in SET BOGUS_IN 2")
    check(log_count(UNRECOGNIZED + "BOGUS_ONE") == 1, "the deferred queue was cleared")
# LIST writes the manual entries and the automatic entries of every ControlDPObject bound to this ControlObject
# (redirector_base::list 1000CF80); this scene has such bindings, so the empty listing would be wrong.
# (Until 2026-10-06 the engine answered an empty listing here; docs/PLUGIN_BUTTONS_EVIDENCE.md section 5.)
check("not reconstructed" in one(f"{co}*in SET LIST"), "LIST with bound ControlDPObjects is an explicit gap")

# Chunked command input (FIRST/MORE/LAST) reassembles before running.
one(f"{co}*in SET FIRST job1 BOGUS_")
one(f"{co}*in SET MORE job1 CHUNK")
if LOG:
    check(log_count(UNRECOGNIZED + "BOGUS_CHUNK") == 0, "FIRST and MORE run nothing")
one(f"{co}*in SET LAST job1 ED")
if LOG:
    check(log_count(UNRECOGNIZED + "BOGUS_CHUNKED") == 1, "LAST runs the reassembled command")

print("FAILURES: %d" % len(failures))
sys.exit(1 if failures else 0)
