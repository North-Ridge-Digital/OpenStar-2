"""Targeted probe of the stack command shapes the controller-port replays do not reach (docs/STACK_COMMANDS.md).

Each shape is sent the way its RenderController / VizTwcPlugins source builds it, against runtime copies of
real scenes of the pool (the copies are made in the pool's _runtime folders, as the controller does, and
DELETEd at the end). Pairs are written as the replay transcript ({"k":"pair","x":{"c":..,"a":..}}), so
stack_commands.py merges them with the replays.

The pool must be a scratch copy (never a unit's own data folder, never a junction overlay): the probe writes
and deletes runtime scenes in it.

usage: py -3 -I stack_probe.py --pool <scratch pool data dir> --exe <videlicet.exe> --out <probe.jsonl> [--port 6150]
"""
import argparse
import json
import os
import re
import shutil
import socket
import subprocess
import sys

# scene (pool-relative, no extension) -> what it is probed for; all are on the i2xD unit (I:)
SCENES = {
    "director": "domestic/Enhanced/LOT8/Main/7DayForecast",
    "datakey": "domestic/Enhanced/LOT8/Main/HourlyForecast",
    "scroller": "domestic/Enhanced/LOT8/AdCrawl/AdCrawl",
    "movie": "domestic/Azul/Main/VideoFrame16x9",
}


class Wire:
    def __init__(self, port, out):
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=120)
        self.n, self.buf, self.out = 1, b"", out

    def send(self, cmd):
        n = self.n
        self.n += 1
        self.sock.sendall(f"{n} {cmd}\0".encode("latin-1"))
        while b"\0" not in self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise RuntimeError("server closed the connection")
            self.buf += chunk
        raw, self.buf = self.buf.split(b"\0", 1)
        raw = raw.decode("latin-1")
        num, _, ans = raw.partition(" ")
        assert int(num) == n, raw
        self.out.write(json.dumps({"k": "pair", "x": {"c": cmd, "a": ans}}) + "\n")
        self.out.flush()
        print(f"{cmd[:110]!s:112} => {ans[:100]}")
        return ans


def tree_paths(exe, peak):
    """container index -> (Viz TREE path, name, function plugins) from `videlicet inspect-scene`."""
    text = subprocess.run([exe, "inspect-scene", peak], capture_output=True, text=True, errors="replace").stdout
    parent, name, kids, funcs = {}, {}, {}, {}
    for line in text.splitlines():
        m = re.match(r"^container=(\d+) name=(\S*) parent=(\S+)", line)
        if m:
            c, p = int(m[1]), m[3]
            name[c] = m[2]
            parent[c] = None if p == "none" else int(p)
            kids.setdefault(parent[c], []).append(c)
        m = re.match(r"^function_plugin=(\w+) container=(\d+)", line)
        if m:
            funcs.setdefault(int(m[2]), []).append(m[1])
    path = {}
    for c in sorted(parent):
        p = parent[c]
        index = kids[p].index(c) + 1
        path[c] = str(index) if p is None else f"{path[p]}/{index}"
    return {c: (path[c], name[c], funcs.get(c, [])) for c in path}


def cs(v):
    """C# double.ToString(): 1.0 -> "1", 1.5 -> "1.5"."""
    return format(v, ".15g")


def with_plugin(tree, plugin):
    return next(v[0] for c, v in sorted(tree.items()) if plugin in v[2])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pool", required=True)
    ap.add_argument("--exe", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--port", type=int, default=6150)
    args = ap.parse_args()
    if os.path.realpath(args.pool) != os.path.abspath(args.pool):
        sys.exit("the pool must be a plain copy, not a junction")

    runtime, trees = {}, {}
    for key, rel in SCENES.items():
        src = os.path.join(args.pool, "scene", rel + ".peak")
        folder, base = os.path.split(rel)
        os.makedirs(os.path.join(args.pool, "scene", folder, "_runtime"), exist_ok=True)
        copy = f"{folder}/_runtime/i2_probe{base}"
        shutil.copyfile(src, os.path.join(args.pool, "scene", copy + ".peak"))
        runtime[key] = "SCENE*" + copy
        trees[key] = tree_paths(args.exe, src)

    with open(args.out, "w", encoding="utf-8") as out:
        w = Wire(args.port, out)
        # VizConnection.SendReset (on air: renderPreview="false" in the unit's I2AppConfig.xml)
        for c in ("MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON", "DEVICE*4*PARAMETER*Reset INVOKE"):
            w.send(c)
        for s in runtime.values():
            w.send(f"{s} LOAD")

        # connection (VizConnection.InitEngine)
        w.send("MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE SET 1")

        # stage and directors. VizDirector.CopyToScene (STAGE ADD) and AddContainer (*OBJECT SET) have no callers in the
        # controller; they are probed once for the record. The verbs the controller does send go to the scene's own director.
        s = runtime["director"]
        w.send(f"{s}*STAGE ADD ProbeDirector")
        d = f"{s}*STAGE*DIRECTOR*Default"
        pause = w.send(f"{d} ADD {cs(30 / 30.0)} PAUSE")
        w.send(f"{pause}*PAUSE_LENGTH SET {cs(45 / 30.0)}")
        w.send(f"{pause}*NAME SET ProbePause")
        stop = w.send(f"{d} ADD {cs(90 / 30.0)} STOP")
        w.send(f"{stop}*NAME SET ProbeEnd")
        w.send(f"{d} GOTO_TRIO $ProbePause $ProbeEnd")
        w.send(f"{d} CONTINUE")
        w.send(f"{d} SHOW 0.0")
        w.send(f"{d}*KEY*$ProbeEnd*TIME SET 2.5")
        w.send(f"{d}*OBJECT SET #1")

        # audio keys (VizAudio.CreateKeyFrames / DeleteKeyFrames on the channels GET_DIRECTOR_DATA lists)
        data = w.send(f"{s}*STAGE*ANIMATION GET_DIRECTOR_DATA")
        clip = re.search(r"\{Clipname\}\s+(#\d+)", data)
        volume = re.search(r"\{Volume\}\s+(#\d+)", data)
        if clip:
            key = w.send(f"{clip[1]} ADD 0.5")
            w.send(f"{key}*CLIPNAME SET audio/probe_missing.wav")
            w.send(f"{key}*START SET 0")
            w.send(f"{key}*END SET 1")
            w.send(f"{clip[1]}*KEY*{key} DELETE")
        if volume:
            key = w.send(f"{volume[1]} ADD 0.5")
            w.send(f"{key}*VALUE SET {cs(0.8 * 100.0)}")
            w.send(f"{volume[1]}*KEY*{key} DELETE")

        # data (VizDataTable.ExecuteLoadCommands / VizDpFileManager / VizScene data ranges)
        w.send('DEVICE*7*PARAMETER*Data SET probeTable[probeKey] = {{temp = ""72"";phrase = ""Sunny"";}};')
        dp = os.path.join(os.path.dirname(os.path.abspath(args.out)), "probe_onthefly.dp")
        with open(dp, "w", encoding="utf-8") as f:
            f.write("probeTable[probeKey2] = {{temp = \"\"73\"\";}};\n")
        w.send(f"DEVICE*7*PARAMETER*OnTheFlyDPFile SET {dp}")
        s = runtime["datakey"]
        for plugin in ("DataKeyFrame", "DataGraphPoint"):
            p = with_plugin(trees["datakey"], plugin)
            w.send(f"{s}*TREE*{p}*FUNCTION*{plugin}*dataMin SET 10")
            w.send(f"{s}*TREE*{p}*FUNCTION*{plugin}*dataMax SET 95")
        # GeoPolygonManager: no scene of the unit carries it; the original answers "Invalid Location" (FUNCTION 5C5C00)
        w.send(f"{s}*TREE*1*FUNCTION*GeoPolygonManager*FileName SET probe.shp")
        w.send(f"{s}*TREE*1*FUNCTION*GeoPolygonManager*Rebuild INVOKE")

        # movies (VizMoViz / VizMovie)
        s = runtime["movie"]
        p = with_plugin(trees["movie"], "MoViz")
        w.send(f"{s}*TREE*{p}*FUNCTION*MoViz*ClipURI SET movieclip/probe_missing.avi")
        w.send(f"{s}*TREE*{p}*FUNCTION*MoViz*ButtonPlayFromStart INVOKE")

        # scroller (VizScene.ReadScrollers + VizScroller.Update)
        s = runtime["scroller"]
        ref = with_plugin(trees["scroller"], "I2Scroller")
        node = w.send(f"{s}*TREE*{ref}*GEOM GET")
        node_id = node.split("#")[-1]
        container = w.send(f"{s}*TREE*{ref} ADD BOTTOM")
        w.send(f"{s}*TREE*{container}*NAME SET ControlAction_probe")
        w.send(f"{s}*TREE*{container}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction")
        w.send(f"{s}*TREE*{container}*FUNCTION*ControlAction*field_id SET PUSH_I2Scroller_probe")
        w.send(f"{s}*TREE*{container}*FUNCTION*ControlAction*action SET {s}*TREE*{ref}*FUNCTION*I2Scroller*OnScrollEvent INVOKE;")
        w.send(f"{s}*TREE*{ref}*FUNCTION*I2Scroller*ScrollTime SET 30)")
        w.send(f"GEOM*#{node_id}*active SET 1")
        w.send(f"GEOM*#{node_id}*source SET (Design (,onEnter, {s}*TREE*{container}*FUNCTION*ControlAction*input SET 1) (Text,DPVariable,probeTable[probeKey]));")
        w.send(f"GEOM*#{node_id}*reinitialize INVOKE")
        w.send(f"{s}*TREE*{ref}*FUNCTION*I2Scroller*OnElementSourceChanged INVOKE")
        w.send(f"{s}*TREE*{container}*FUNCTION*ControlAction*input SET 1")
        w.send(f"{s}*TREE*{ref}*FUNCTION*I2Scroller*OnScrollEvent INVOKE")

        # playlist cancel (VizPlaylist.Cancel): a timed command, its deletion, the audio device's cancel
        w.send("MAIN*GLOBAL*TIMED_COMMAND DELETE 1")
        w.send("DEVICE*4*PARAMETER*CancelPlaylist SET probePlaylist")

        for s in runtime.values():
            w.send(f"{s} CLOSE")
            w.send(f"{s} DELETE")


if __name__ == "__main__":
    main()
