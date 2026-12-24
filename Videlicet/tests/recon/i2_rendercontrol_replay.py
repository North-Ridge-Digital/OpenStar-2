"""Drive `videlicet serve` with real i2 render-control documents.

This is a port of the i2 controller's document->Viz-command logic
(TWC.RenderController, decompiled in G:/i2Decompilation-33F63/TWC.RenderController)
used because running the genuine TWC.RenderController.exe was not permitted in
this environment. Class and method names mirror the C# so each step can be
checked against it: PlaylistManager, VizPlaylist, VizWindow, VizScene,
VizDirector, VizDataObject/DataTable/CWMClient/ImageClip/..., VizI2Audio,
VizScroller, VizPlaylistScroller, VizConnection.

It emulates the controller as configured without a TSII timecode board
(tsiiBoardInstalled=false): RenderTime = UTC now + 2 s, and all timers are
wall-clock timers (TSIIBoard.QueryTimeCode / RenderControllerTimer).

Deviations are listed in docs/LIVE_CONTROLLER_VALIDATION.md. The important ones:
- The RunPlaylist start time is re-based to "now" (the documents are from 2017).
- Executioner/WCF side effects (reload-and-repeat, audit/event logs) are not sent;
  they are not Viz traffic.
- Scene runtime copies go into a writable overlay pool (tests/recon/i2_live_pool.ps1).

usage:
  python i2_rendercontrol_replay.py --docs <RenderControlDocs> --pool <overlay data dir>
         --playlist <id> --out <dir> [--snap <seconds after start> ...]
         [--keep-going] [--run-seconds N] [--no-unload]
"""
import argparse
import copy
import json
import os
import random
import re
import shutil
import socket
import string
import sys
import time
import wave
import xml.etree.ElementTree as ET
from datetime import datetime, timezone

# ---------------------------------------------------------------------------
# I2AppConfig.xml (Enhanced LOT8 production) + I2Common Config defaults
SCENE_LOAD_PREROLL = 8          # <Settings preRoll="8">
PLAYLIST_CLEANUP_DELAY = 30     # cleanupDelay="30"
SCENE_LOAD_TIMEOUT = 60         # <Timeouts sceneLoadTimeout="60">
RESPONSE_TIMEOUT = 12           # responseTimeout="12"
SCENE_ASYNC_OPERATION_TIMEOUT = 30  # (I) default not found; only bounds a WORKING loop
SD_ENABLED = True               # <RenderOptions sdEnabled="true">
UNIT_VIZ_ROOT = r"C:\Program Files\vizrt\viz"   # Config.vizRoot default (not overridden)
UNIT_TWC_ROOT = r"C:\Program Files\TWC\i2"      # <RootPath>
UNIT_MAPS_ROOT = r"D:\TWC\I2\Maps"              # <MapsRoot>
DATA_DEVICE = "DEVICE*7"
AUDIO_DEVICE = "DEVICE*4"

ARGS = None
TRANSCRIPT = None
CTL_ERRORS = []


class ControllerError(Exception):
    """An exception the real controller would raise (ApplicationException etc.)."""


class EngineConnectionException(Exception):
    pass


def remove_runtime_copy(path):
    """The original controller deletes only the i2_<scene>NNNNNN.peak copy it made under
    <scene dir>\\_runtime. A scene loaded in place from a read-only pool (azul_playlist_video.py
    patches the loader that way) must never be removed: refuse anything outside _runtime."""
    if os.path.basename(os.path.dirname(path)).lower() != "_runtime":
        return
    os.remove(path)


def log(kind, text):
    TRANSCRIPT.write(json.dumps({"t": round(time.time(), 3), "k": kind, "x": text}) + "\n")
    TRANSCRIPT.flush()


def ctl_error(message):
    CTL_ERRORS.append(message)
    log("ctl-error", message)
    print("CONTROLLER ERROR:", message)


# ---------------------------------------------------------------------------
# TWC.Util.DateTimeFrames (G:/i2-jroland-checkout/.../TWC.Util/DateTimeFrames.cs)
def _round_ms(value):
    """DateTime.AddMilliseconds rounds half away from zero to whole ms."""
    return int(value + (0.5 if value >= 0 else -0.5))


class DTF:
    def __init__(self, ms):
        self.ms = ms  # UTC epoch milliseconds

    @staticmethod
    def utcnow():
        return DTF(int(time.time() * 1000))

    def add_frames(self, frames):
        return DTF(self.ms + _round_ms(frames * 1000.0 / 29.97))

    def add_seconds(self, seconds):
        return DTF(self.ms + int(seconds) * 1000)

    @property
    def frames(self):
        return int((self.ms % 1000) * 29.97 / 1000.0 + 0.5)

    @property
    def time(self):
        dt = datetime.fromtimestamp(self.ms // 1000, tz=timezone.utc)
        return dt.strftime("%H:%M:%S") + ":%02d" % self.frames

    def __sub__(self, other):
        num = (self.ms - other.ms) * 29.97 / 1000.0
        num = num + 0.5 if num > 0 else num - 0.5
        return int(num)

    def __lt__(self, o):
        return self.ms < o.ms

    def __le__(self, o):
        return self.ms <= o.ms

    def __gt__(self, o):
        return self.ms > o.ms

    def __ge__(self, o):
        return self.ms >= o.ms

    def __repr__(self):
        return self.time


def render_time():
    """TSIIBoard.QueryTimeCode without a board: render = UTC now + 2 s."""
    return DTF.utcnow().add_seconds(2)


def current_time():
    return DTF.utcnow()


# ---------------------------------------------------------------------------
# Wall-clock timers (RenderControllerTimer with useWindows / no valid board)
class Scheduler:
    def __init__(self):
        self.timers = []

    def add(self, when, name, fn):
        timer = {"when": when.ms, "name": name, "fn": fn, "stopped": False}
        self.timers.append(timer)
        log("timer", f"{name} at {when.time}")
        return timer

    @staticmethod
    def stop(timer):
        if timer:
            timer["stopped"] = True

    def run_until(self, deadline_ms, observers):
        while True:
            now = int(time.time() * 1000)
            live = [t for t in self.timers if not t["stopped"]]
            due = [t for t in live if t["when"] <= now]
            obs_due = [o for o in observers if not o["done"] and o["when"] <= now]
            if due:
                t = min(due, key=lambda t: t["when"])
                t["stopped"] = True
                log("timer-fire", t["name"])
                t["fn"]()
                continue
            if obs_due:
                o = obs_due[0]
                o["done"] = True
                o["fn"]()
                continue
            if now >= deadline_ms:
                return
            nexts = [t["when"] for t in live] + [o["when"] for o in observers if not o["done"]] + [deadline_ms]
            time.sleep(max(0.0, min(0.02, (min(nexts) - now) / 1000.0)))


SCHED = Scheduler()


# ---------------------------------------------------------------------------
# VizConnection
class VizConnection:
    def __init__(self, host, port):
        self.host, self.port = host, port
        self.sock = None
        self.udp = None
        self.cmd_number = 1
        self.info_re = re.compile(r"loc=<(?P<NAME>[\w+\/?]+)>\s+ref=(?P<REFCOUNT>[0-9]+)")
        self.answers = []  # (command, answer) for the gap tally

    # --- wire -------------------------------------------------------------
    def _send(self, wire):
        data = wire.encode("ascii", errors="replace")
        log(">", wire)
        self.sock.sendall(data)

    def _read(self, count):
        out = []
        buf = getattr(self, "_buf", b"")
        while len(out) < count:
            while b"\0" not in buf:
                chunk = self.sock.recv(16384)
                if not chunk:
                    raise EngineConnectionException("server closed the connection")
                buf += chunk
            text, buf = buf.split(b"\0", 1)
            text = text.decode("ascii", errors="replace")
            log("<", text)
            out.append(text)
        self._buf = buf
        return out

    def _build(self, cmds, numbered, respond):
        wire, numbers = "", []
        for c in cmds:
            if not numbered:
                wire += f"{c}\0"
            elif not respond:
                wire += f"-1 {c}\0"
            else:
                numbers.append(self.cmd_number)
                wire += f"{self.cmd_number} {c}\0"
                self.cmd_number += 1
        return wire, numbers

    def send_generic(self, cmds, respond=True):
        """VizCommandBlock(Generic): numbered; '-1' when no response is wanted."""
        wire, numbers = self._build(cmds, True, respond)
        self._send(wire)
        if not respond:
            return None
        raw = self._read(len(cmds))
        out = []
        for c, n, a in zip(cmds, numbers, raw):
            m = re.match(r"^(?P<n>[0-9]*) (?P<r>.*)$", a, re.S)
            if m is None or m["n"] == "" or int(m["n"]) != n:
                raise EngineConnectionException(f"Viz command number mismatch - expected {n}, parsed [{a}]")
            out.append(m["r"])
            self.answers.append((c, m["r"]))
            log("pair", {"c": c, "a": m["r"]})
        return out

    def send_generic_one(self, cmd):
        return self.send_generic([cmd])[0]

    def send_timed(self, timed_cmds):
        """VizCommandBlock(Scheduled): unnumbered, answers read raw."""
        if not timed_cmds:
            return []
        cmds = [tc.cmd for tc in timed_cmds]
        wire, _ = self._build(cmds, False, True)
        self._send(wire)
        raw = self._read(len(cmds))
        for c, a in zip(cmds, raw):
            self.answers.append((c, a))
            log("pair", {"c": c, "a": a, "timed": True})
        return raw

    def send_background_load(self, viz_path):
        """VizCommandBlock(Load) + BACKGROUND BEGIN/END wait + REPORT GET."""
        cmd = f"BACKGROUND LOAD {viz_path}"
        answer = self.send_generic([cmd])[0]
        if answer == "OK - already loaded!":
            return
        if answer not in ("OK", "OK - already waiting in background loading queue!"):
            raise EngineConnectionException(f"background load answer {answer!r}")
        deadline = time.time() + SCENE_LOAD_TIMEOUT
        began = False
        while True:
            remaining = deadline - time.time()
            if remaining <= 0:
                raise EngineConnectionException("background load timeout")
            self.udp.settimeout(remaining)
            payload = self.udp.recv(1024).decode("ascii", errors="replace")
            text = payload[:payload.index("\0")] if "\0" in payload else payload
            log("udp", text)
            if text.startswith("BACKGROUND BEGIN "):
                began = text[17:] == viz_path
            if began and text.startswith("BACKGROUND END "):
                break
        report = self.send_generic([f"BACKGROUND*REPORT GET {viz_path} REMOVE"])[0]
        tree = parse_viz_tree(report)
        if len(tree) > 1 and isinstance(tree[1], list) and tree[1] and isinstance(tree[1][0], list):
            log("ctl-log", f"Scene {viz_path} errors: {report}")

    def is_scene_loaded(self, name):
        info = self.send_generic(["SCENE INFO"])[0]
        return any(m["NAME"] == name for m in self.info_re.finditer(info))

    # --- connect ------------------------------------------------------------
    def connect(self):
        log("ctl-log", f"Connecting to Viz|Engine on {self.host}:{self.port}")
        self.sock = socket.create_connection((self.host, self.port), timeout=RESPONSE_TIMEOUT)
        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp.bind(("0.0.0.0", ARGS.udp_port))
        self.send_reset()
        self.init_engine()

    def send_reset(self):
        cmds = ["MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON",
                f"{AUDIO_DEVICE}*PARAMETER*Reset INVOKE"]
        answers = self.send_generic(cmds)
        if answers[1] != "OK":
            ctl_error("Can't reset engine. 'Background Load in progress' Re-starting engine via I2Service!")

    def init_engine(self):
        # PerformanceLoggingEnabled / PerformanceMonitorEnabled are false on the unit.
        self.send_generic(["PLAY INIT", "PLAY*MODE SET NEXT", "PLAY CLEAR",
                           f"FEEDBACK*CLIENT ADD localhost {ARGS.udp_port}",
                           f"FEEDBACK*COMMAND ADD localhost {ARGS.udp_port} BACKGROUND_LOADING"], respond=False)
        required = "I2SDRequiredScene" if SD_ENABLED else "I2RequiredScene"
        answers = self.send_generic([f"SCENE*{required} LOAD", f"REND*1 SET_OBJECT SCENE*{required}",
                                     f"SCENE*{required}*STAGE START"])
        if any("ERROR" in a for a in answers):
            raise ControllerError(f"Error loading {required}")
        # Executioner bulletinJob(Startup=true) is WCF, not Viz traffic.


def parse_viz_tree(text):
    """VizConnection.ParseVizTree."""
    parent = []

    def rec(parent, s):
        n1 = s.find("{")
        n2 = s.find("}")
        while 0 <= n1 < n2:
            if n1 > 2:
                parent.append(s[:n1 - 1])
            child = []
            s = rec(child, s[n1 + 1:])
            parent.append(child)
            n1 = s.find("{")
            n2 = s.find("}")
        if n2 > 1:
            parent.append(s[:n2 - 1])
            if len(s) > n2:
                return s[n2 + 1:]
        return ""

    rec(parent, text)
    return parent


VC = None


# ---------------------------------------------------------------------------
# Paths: unit paths -> this machine (reads only; commands keep what the unit sends)
def local_path(unit_path):
    p = unit_path
    for unit, here in ((UNIT_TWC_ROOT, ARGS.twc_root), (UNIT_VIZ_ROOT + "\\data", ARGS.pool),
                       (UNIT_VIZ_ROOT, os.path.dirname(ARGS.pool))):
        if p.lower().startswith(unit.lower()):
            return here + p[len(unit):]
    return p


def unit_data_path(relative):
    return os.path.join(UNIT_VIZ_ROOT + "\\data", relative)


# ---------------------------------------------------------------------------
class VizTimedCommand:
    def __init__(self, execute_time, cmd):
        self.id = None
        self.execute_time = execute_time
        self.cmd = cmd


TIMED_ANSWER_RE = re.compile(r"^T[0-9]+:[0-9]+:[0-9]+:[0-9]+ +(?P<cmdNumber>[0-9]*) *.*$")


class VizDirectorEvent:
    STOP, PAUSE, UNSUPPORTED = 0, 1, 2

    def __init__(self, name, etype, position, duration):
        self.name, self.type, self.position, self.default_duration = name, etype, position, duration

    def duration(self, total_default, usable):
        return 0.0 if total_default == 0 else self.default_duration * usable / total_default


class VizDirector:
    def __init__(self, name, duration, start_frame, scene):
        self.name, self.duration, self.start_frame, self.scene = name, duration, start_frame, scene
        self.events = []

    def create_event(self, name, etype, t, duration):
        if etype == "Stop":
            self.events.append(VizDirectorEvent(name, VizDirectorEvent.STOP, t, 0))
        elif etype == "Pause":
            self.events.append(VizDirectorEvent(name, VizDirectorEvent.PAUSE, t, duration))

    def get_event(self, name):
        return next((e for e in self.events if e.name == name), None)

    @property
    def default_event_duration(self):
        return sum(e.default_duration for e in self.events)

    def calc_usable_time(self, event_name, scene_duration):
        usable = float(scene_duration - self.duration)
        if usable < 0:
            log("ctl-warn", f"In CalcUsableTime, the director is longer than product duration "
                            f"(Scene: {self.scene.viz_path}, Director: {self.name})")
            usable = 0.0
        ev = self.get_event(event_name)
        if ev is None:
            raise ControllerError(f"Keyframe '{event_name}' not found in director '{self.name}'")
        if ev.type != VizDirectorEvent.PAUSE:
            raise ControllerError(f"Keyframe '{event_name}' not of type PAUSE")
        return ev.duration(self.default_event_duration, usable)

    def calc_absolute_time(self, position, scene_duration, end=False):
        usable = float(scene_duration - self.duration)
        if usable < 0:
            usable = 0.0
        total = self.default_event_duration
        num = 0.0
        for e in self.events:
            if e.position < position or (end and e.position == position):
                num += e.duration(total, usable)
        return num + position

    def calc_event_time(self, event_name, scene_duration, end=False):
        ev = self.get_event(event_name)
        if ev is None:
            raise ControllerError(f"Keyframe '{event_name}' not found in director '{self.name}'")
        return self.calc_absolute_time(ev.position, scene_duration, end)

    def schedule_events(self, start, scene_duration):
        cmds = []
        for e in self.events:
            if e.type == VizDirectorEvent.PAUSE:
                num = self.calc_usable_time(e.name, scene_duration) / 30.0
                cmds.append(VizTimedCommand(start, f"T{start.time} {self.scene.viz_path}*STAGE*DIRECTOR*"
                                                   f"{self.name}*KEY*${e.name}*PAUSE_LENGTH SET {fmt_num(num)}"))
        stop_point = None
        if len(self.events) == 1 and self.events[0].type == VizDirectorEvent.STOP:
            t = start.add_frames(scene_duration - self.events[0].position)
            stop_point = VizTimedCommand(t, self.continue_("T" + t.time))
            cmds.append(stop_point)
        return cmds, stop_point

    def continue_(self, ts):
        return f"{ts} {self.scene.viz_path}*STAGE*DIRECTOR*{self.name} CONTINUE"

    def reset(self, ts):
        return f"{ts} {self.scene.viz_path}*STAGE*DIRECTOR*{self.name} SHOW 0.0"

    def playback_section(self, ts, a, b):
        return f"{ts} {self.scene.viz_path}*STAGE*DIRECTOR*{self.name} GOTO_TRIO ${a} ${b}"

    def add_event(self, name, etype, position, duration):
        """VizDirector.AddEvent (runtime key creation)."""
        if etype == VizDirectorEvent.STOP:
            key = VC.send_generic_one(f"{self.scene.viz_path}*STAGE*DIRECTOR*{self.name} ADD "
                                      f"{fmt_num(position / 30.0)} STOP")
        else:
            key = VC.send_generic_one(f"{self.scene.viz_path}*STAGE*DIRECTOR*{self.name} ADD "
                                      f"{fmt_num(position / 30.0)} PAUSE")
            VC.send_generic_one(f"{key}*PAUSE_LENGTH SET {fmt_num(duration / 30.0)}")
        if name:
            VC.send_generic_one(f"{key}*NAME SET {name}")
        self.events.append(VizDirectorEvent(name, etype, position, duration))


def fmt_num(v):
    """C# double.ToString() (general format, round-trippable up to 15 digits)."""
    if float(v).is_integer():
        return str(int(v))
    s = "%.15g" % v
    return s


# ---------------------------------------------------------------------------
# Data references (VizEngine.DataReferenceFactory)
class VizDataReference:
    def __init__(self, name, rtype, key, template):
        self.name, self.type, self.key, self.template = name, rtype, key, template
        self.is_template = bool(template)
        if self.is_template:
            self.name = f"{name}.{key}"
        parts = name.split(".")
        if len(parts) != 4:
            raise ControllerError(f"Invalid DataReference: Reference name {name} requires four parts.")
        self.ref_type, self.ref_data, self.ref_container = parts[0], parts[1], parts[2]
        self.template_src = self.template_dst = self.template_name = None
        if self.is_template:
            tp = template.split(".")
            if len(tp) != 2:
                raise ControllerError(f"Invalid DataReference: Template name '{template}' requires two parts.")
            self.template_src, self.template_dst, self.template_name = self.ref_container, tp[0], tp[1]
        self.data = {}
        self.viz_scene_path = None
        self.parent_scene = None

    def add(self, k, v):
        self.data[k] = v

    def execute_load_commands(self, playlist):
        pass

    def update(self, immediate):
        pass


class VizDataObject(VizDataReference):
    def execute_load_commands(self, playlist):
        s = self.viz_scene_path
        target = self.ref_container
        if self.is_template:
            answer = VC.send_generic_one(f"{s}*TREE*{self.template_src} COPY {s}*TREE*{self.template_dst} RIGHT_BOTTOM")
            node = answer[answer.find("#") + 1:]
            VC.send_generic_one(f"{s}*TREE*#{node}*FUNCTION*DataObject*TypeStr SET {self.type}")
            VC.send_generic_one(f"{s}*TREE*#{node}*FUNCTION*WPosition*longitude SET {self.data['locLong']}")
            VC.send_generic_one(f"{s}*TREE*#{node}*FUNCTION*WPosition*latitude SET {self.data['locLat']}")
            VC.send_generic_one(f"{s}*TREE*#{node}*ACTIVE SET 1")
            target = f"#{node}"
        body = "".join(f'{k}=""{v if v else " "}"";' for k, v in self.data.items())
        if body:
            VC.send_generic_one(f"{s}*TREE*{target}*FUNCTION*ControlDPObject*input SET {body}")


class VizDataTable(VizDataReference):
    def execute_load_commands(self, playlist):
        body = "".join(f'{k} = ""{v}"";' for k, v in self.data.items())
        VC.send_generic_one(f"{DATA_DEVICE}*PARAMETER*Data SET {self.ref_data}[{self.key}] = {{{{{body}}}}};")

    def update(self, immediate):
        self.execute_load_commands(None)


class VizCWMClient(VizDataReference):
    def execute_load_commands(self, playlist):
        lon = self.data["longitude"].replace("W", "-").replace("E", "")
        lat = self.data["latitude"].replace("S", "-").replace("N", "")
        s, c = self.viz_scene_path, self.ref_container
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*CWMClient*CMR SET {os.path.join(UNIT_MAPS_ROOT, self.data['cmr'])}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*I2Map*CmrLon SET {lon}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*I2Map*CmrLat SET {lat}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*I2Map*CmrWidth SET {self.data['distance']}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*I2Map*getCmr INVOKE")


class VizImageClip(VizDataReference):
    def execute_load_commands(self, playlist):
        s, c = self.viz_scene_path, self.ref_container
        vln = self.data.get("VlnFile")
        if vln is None:
            log("ctl-log", f"VlnFile not present in DataView for scene {self.parent_scene.path}")
            vln = ""
        loop = self.data.get("loopValidTime", "0")
        if not loop or loop == "0":
            VC.send_generic_one(f"{s}*TREE*{c}*ACTIVE SET 0")
            return

        def fmt(v):
            return datetime.strptime(v, "%Y%m%d%H%M").strftime("%Y_%m_%d_%H:%M") if v else v
        first, last = fmt(self.data["firstImageTime"]), fmt(self.data["lastImageTime"])
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*m_iExternalRemote SET 1")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*m_iKeepUnder SET 0")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*imageLoadFileName SET {vln}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*sStartTime SET {first}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*sEndTime SET {last}")
        VC.send_generic_one(f"{s}*TREE*{c}*FUNCTION*imageClip*init INVOKE")


class VizDesignAutoLayout(VizDataReference):
    def execute_load_commands(self, playlist):
        VC.send_generic_one(f"{self.viz_scene_path}*TREE*{self.ref_container}*FUNCTION*I2DesignAutoLayout*"
                            f"MaxLabels SET {self.data['maxLabels']}")


class VizExternalImage(VizDataObject):
    def execute_load_commands(self, playlist):
        root = os.path.join(UNIT_VIZ_ROOT + "\\data", "externalImage")
        for k in ("fileName", "value"):
            if k in self.data:
                self.data[k] = os.path.join(root, self.data[k])
        super().execute_load_commands(playlist)


class VizMoViz(VizDataObject):
    def execute_load_commands(self, playlist):
        root = os.path.join(UNIT_VIZ_ROOT + "\\data", "movieClip")
        VC.send_generic_one(f"{self.viz_scene_path}*TREE*{self.ref_data}*FUNCTION*MoViz*ClipURI SET "
                            f"{os.path.join(root, self.data['clipName'])}")
        super().execute_load_commands(playlist)


class VizSingleClipAudio(VizDataObject):
    def execute_load_commands(self, playlist):
        if "value" in self.data:
            p = self.data["value"]
            full = p if os.path.isabs(p) else unit_data_path(p)
            failed, seconds = False, 0.0
            try:
                with wave.open(local_path(full), "rb") as w:   # AudioComposer.TotalTime
                    seconds = w.getnframes() / float(w.getframerate())
            except Exception as e:  # noqa: BLE001 - mirrors the C# catch-all
                log("ctl-log", f"Error loading audio clip: {e}")
                failed = True
            if failed:
                self.data["vocalClip0"] = ""
                self.data["vocalClip0Length"] = ""
            else:
                self.data["vocalClip0"] = self.data["value"]
                self.data["vocalClip0Length"] = fmt_num(seconds)
        super().execute_load_commands(playlist)


class VizPlaylistScrollerRef(VizDataReference):
    def execute_load_commands(self, playlist):
        scroll_window = self.parent_scene.window.scroll_window
        scroll = self.data["scroll"]
        target = next((w for w in playlist.windows if w.id == scroll_window), None)
        for w in playlist.windows:
            for ref in w.sequence:
                sc = w.scenes[ref["id"]]
                if sc.viz_path == self.viz_scene_path:
                    sc.update_playlist_scroller(self.ref_container, target, scroll)
                    return


REF_CLASSES = {
    "DataObject": VizDataObject, "DataImage": VizDataReference, "Data3DObject": VizDataReference,
    "DataText": VizDataReference, "DataTable": VizDataTable, "ImageClip": VizImageClip,
    "CWMClient": VizCWMClient, "MoViz": VizMoViz, "PlaylistScroller": VizPlaylistScrollerRef,
    "ExternalImage": VizExternalImage, "DesignAutoLayout": VizDesignAutoLayout,
    "SingleClipAudio": VizSingleClipAudio, "MultipleClipAudio": VizSingleClipAudio,
}


def data_reference_factory(name, rtype, key, template):
    parts = name.split(".")
    if len(parts) != 4:
        raise ControllerError(f"Invalid DataReference Name '{name}'. It must have four parts.")
    cls = REF_CLASSES.get(parts[0])
    if cls is None:
        raise ControllerError(f"Unknown DataReference Type '{parts[0]}'. Cannot process DataReference '{name}'.")
    return cls(name, rtype, key, template)


# ---------------------------------------------------------------------------
# Audio (VizAudio / VizI2Audio / VizAudioTrack)
class VizAudioTrack:
    def __init__(self, track):
        self.track = track
        self.clip = self.volume = self.balance = None
        self.director = None


class VizI2Audio:
    def __init__(self, path, volume, balance, start_frame, end_frame, track, input_volume, truncate, mode, scene):
        self.path, self.volume, self.balance = path, volume, balance
        self.start_frame, self.end_frame, self.track = start_frame, end_frame, track
        self.input_volume, self.allow_truncate, self.mode, self.scene = input_volume, truncate, mode, scene
        self.start_stop_point, self.end_stop_point = f"{start_frame}_S", f"{end_frame}_E"
        self.audio_clip, self.duration, self.clip_start = None, 0.0, 0.0
        self.loaded = False
        self.audio_track = None
        self.clip_key = None
        self.volume_keys = [None, None]
        self.balance_keys = [None, None]

    def resolve_audio_clip(self, director, duration_limit, vdr):
        if director is None:
            raise ControllerError("NullReferenceException: scene has no Default director (ResolveAudioClip)")
        n1 = director.calc_absolute_time(self.start_frame, duration_limit)
        n2 = director.calc_absolute_time(self.end_frame, duration_limit, True) - n1
        if self.mode == 3:
            n2 = float(duration_limit)
        self.duration, self.audio_clip = 0.0, None
        i, found = 0, False
        while not found:
            k1, k2 = f"vocalClip{i}", f"vocalClip{i}Length"
            if k1 not in vdr.data or k2 not in vdr.data:
                break
            s1, s2 = vdr.data[k1], vdr.data[k2]
            if s1 and s2:
                n4 = float(s2) * 30.0
                if self.allow_truncate:
                    self.duration, self.audio_clip, found = n2, s1, True
                if not found and n4 <= n2:
                    self.duration, self.audio_clip, found = n4, s1, True
            i += 1

    def start_time(self, cmd_time, director, scene_duration):
        return cmd_time.add_frames(int(director.calc_absolute_time(self.start_frame, scene_duration)))

    def schedule_playback(self, cmd_time, director, scene_duration):
        if not self.loaded:
            return []
        t = self.start_time(cmd_time, director, scene_duration)
        return [VizTimedCommand(t, self.audio_track.director.playback_section(
            "T" + t.time, self.start_stop_point, self.end_stop_point))]

    def load_audio_clip(self, offset):
        self.loaded = False
        self._load_audio_track()
        self._delete_key_frames()
        if self.audio_clip and self.duration > 0.0:
            return self._create_key_frames(offset)
        return 0.0

    def _load_audio_track(self):
        if self.audio_track is not None:
            return
        self.audio_track = self.scene.get_audio_track(self.track)
        if self.audio_track is None:
            raise ControllerError(f"Track '{self.track}' not found in Scene '{self.track}' can not add audio KeyFrame.")
        if not self.audio_track.clip:
            raise ControllerError(f"Track '{self.track}' clipname Channel not found in Scene '{self.track}'")
        if self.audio_track.director is None:
            raise ControllerError(f"Track '{self.track}' director not found in Scene '{self.track}'")

    def _delete(self, channel, key):
        if key:
            VC.send_generic_one(f"{channel}*KEY*{key} DELETE")
        return None

    def _delete_key_frames(self):
        t = self.audio_track
        self.clip_key = self._delete(t.clip, self.clip_key)
        self.volume_keys = [self._delete(t.volume, self.volume_keys[0]), self._delete(t.volume, self.volume_keys[1])]
        self.balance_keys = [self._delete(t.balance, self.balance_keys[0]), self._delete(t.balance, self.balance_keys[1])]

    def _create_key_frames(self, offset):
        t = self.audio_track
        t.director.add_event(self.start_stop_point, VizDirectorEvent.STOP, int(offset), 0)
        n1 = offset / 30.0
        a = VC.send_generic_one(f"{t.clip} ADD {fmt_num(n1)}")
        if a[:1] == "#":
            self.clip_key = a
        for i, n in ((0, n1), (1, (offset + self.duration) / 30.0)):
            if t.volume is not None:
                a = VC.send_generic_one(f"{t.volume} ADD {fmt_num(n)}")
                if a[:1] == "#":
                    self.volume_keys[i] = a
                    VC.send_generic_one(f"{a}*VALUE SET {fmt_num(self.volume * 100.0)}")
            if t.balance is not None:
                a = VC.send_generic_one(f"{t.balance} ADD {fmt_num(n)}")
                if a[:1] == "#":
                    self.balance_keys[i] = a
                    VC.send_generic_one(f"{a}*VALUE SET {fmt_num(self.balance * 100.0)}")
        offset += self.duration + 2.0
        t.director.add_event(self.end_stop_point, VizDirectorEvent.STOP, int(offset), 0)
        path = self.audio_clip if os.path.isabs(self.audio_clip) else unit_data_path(self.audio_clip)
        if os.path.exists(local_path(path)):
            if self.mode != 3:
                VC.send_generic_one(f"{self.clip_key}*CLIPNAME SET {path}")
            VC.send_generic_one(f"{self.clip_key}*START SET {fmt_num(self.clip_start / 30.0)}")
            VC.send_generic_one(f"{self.clip_key}*END SET {fmt_num((self.clip_start + self.duration) / 30.0)}")
            self.loaded = True
        else:
            log("ctl-log", f"audio clip file not found locally: {path}")
        return offset + 2.0


# ---------------------------------------------------------------------------
# Scrollers
class VizScroller(VizDataReference):
    _offset = 0

    def __init__(self, name, rtype, key, linked, tts_director, tts_path, single, scene):
        super().__init__(name, rtype, key, "")
        self.linked_object = linked or None
        self.tts_director = tts_director or None
        self.tts_path = tts_path or None
        self.single = single
        self.duration = 0
        self.parent_scene = scene
        self.viz_scene_path = scene.viz_path
        self.elements = []
        self.viz_node_id = None
        self.tts_audio = None

    def add_element(self, vdr):
        clip = vdr.data.get("vocalClip0") if "vocalClip0" in vdr.data else None
        length = vdr.data.get("vocalClip0Length") if "vocalClip0" in vdr.data else None
        self.elements.append((vdr.template_name, vdr.template_name, vdr.ref_data, vdr.key, clip, length))

    def execute_load_commands(self, playlist):
        self.load_data(True)

    def load_data(self, immediate):
        s = self.viz_scene_path
        if not self.viz_node_id:
            log("ctl-log", f"No scroller viz node id found!! Cannot talk to Viz Scroller plugin in {s} at {self.ref_container}!")
            return
        source = ""
        pick = -1
        if self.single and self.elements:
            pick = VizScroller._offset % len(self.elements)
            VizScroller._offset += 1
        node = self.ref_container
        for i, (design, dobj, table, key, clip, length) in enumerate(self.elements):
            if pick >= 0 and i != pick:
                continue
            node = VC.send_generic_one(f"{s}*TREE*{node} ADD BOTTOM")
            VC.send_generic_one(f"{s}*TREE*{node}*NAME SET ControlAction_{key}")
            VC.send_generic_one(f"{s}*TREE*{node}*FUNCTION SET BUILT_IN*FUNCTION*ControlAction")
            VC.send_generic_one(f"{s}*TREE*{node}*FUNCTION*ControlAction*field_id SET PUSH_I2Scroller_{key}")
            action = f"{s}*TREE*{self.ref_container}*FUNCTION*I2Scroller*OnScrollEvent INVOKE;"
            if clip:
                if self.tts_audio is None:
                    raise ControllerError("NullReferenceException: TTSAudio (VizScroller.LoadData)")
                action += (f"{self.tts_audio.clip_key}*CLIPNAME SET {clip};{s}*STAGE*DIRECTOR*{self.tts_director}*KEY*"
                           f"${self.tts_audio.end_stop_point}*TIME SET {length};{s}*STAGE*DIRECTOR*{self.tts_director} SHOW 0.0;"
                           f"{s}*STAGE*DIRECTOR*{self.tts_director} CONTINUE;")
            VC.send_generic_one(f"{s}*TREE*{node}*FUNCTION*ControlAction*action SET {action}")
            if not self.single and i > 0:
                source += " "
            source += f"({design} (,onEnter, {s}*TREE*{node}*FUNCTION*ControlAction*input SET 1)"
            source += f" ({dobj},DPVariable,{table}[{key}])"
            if self.linked_object:
                source += f" ({self.linked_object},DPVariable,{table}[{key}])"
            source += ")"
        source += ";"
        VC.send_generic_one(f"{s}*TREE*{self.ref_container}*FUNCTION*I2Scroller*ScrollTime SET {self.duration})")
        VC.send_generic_one(f"GEOM*#{self.viz_node_id}*active SET 1")
        VC.send_generic_one(f"GEOM*#{self.viz_node_id}*source SET {source}")
        if immediate:
            VC.send_generic_one(f"GEOM*#{self.viz_node_id}*reinitialize INVOKE")
        else:
            VC.send_generic_one(f"{s}*TREE*{self.ref_container}*FUNCTION*I2Scroller*OnElementSourceChanged INVOKE")


class VizPlaylistScroller:
    TEXT, IMAGE, PROGRESS_BAR = 0, 1, 2

    def __init__(self, scene, path, director, table, play_offset, ptype, intro_products, intro_frames,
                 outro_products, outro_frames, delay_visibility, initial_transition, final_truncated, repeated):
        self.scene, self.path, self.director, self.table = scene, path, director, table
        self.play_offset, self.type = play_offset, ptype
        self.playlist = None
        self.containers, self.items = [], []
        self.intro_products, self.intro_frames = intro_products, intro_frames
        self.outro_products, self.outro_frames = outro_products, outro_frames
        self.initial_hidden = self.final_hidden = -1
        self.initial_transition, self.final_truncated = initial_transition, final_truncated
        self.repeated = repeated
        if repeated > 0 and (intro_products or intro_frames or outro_products or outro_frames):
            self.intro_products = self.intro_frames = self.outro_products = self.outro_frames = 0

    def update_playlist(self, window, scroll):
        self.items = []
        self.playlist = self.scene.window.playlist
        scroll = scroll.lower()
        name, duration = None, 0
        if window is None:
            return
        for ref in window.sequence:
            sc = window.scenes[ref["id"]]
            s = ""
            if self.type in (self.TEXT, self.PROGRESS_BAR):
                if scroll in ("displayproduct", "displayname", "name"):
                    s = sc.display_name
                elif scroll in ("displaybucket", "bucketname", "bucket"):
                    s = sc.display_bucket
            elif self.type == self.IMAGE:
                s = sc.display_icon
            if s == name:
                duration += ref["duration"]
            else:
                if name is not None:
                    self.items.append(PlItem(name, duration))
                name, duration = s, ref["duration"]
        if name is not None:
            self.items.append(PlItem(name, duration))

    def examine(self, window, start):
        if self.playlist is None:
            raise ControllerError(f"NullReferenceException: playlist scroller {self.path} was never bound "
                                  "by a PlaylistScroller ref (VizPlaylistScroller.UpdateDataTable)")
        self._intro_outro(window)
        self._update_data_table()

    def _intro_outro(self, window):
        self.initial_hidden = self.intro_frames
        for i in range(min(self.intro_products, len(window.sequence))):
            self.initial_hidden += window.sequence[i]["duration"]
        if self.initial_hidden > 0:
            left = self.initial_hidden
            for i, it in enumerate(self.items):
                intro = min(it.duration, left)
                self.items[i] = PlItem(it.name, it.duration, intro)
                left -= intro
                if left == 0:
                    break
            self.scene.extra_delay_frames = max(0, self.initial_hidden - self.initial_transition)
        self.final_hidden = self.outro_frames
        idx = len(window.sequence) - 1
        for _ in range(self.outro_products):
            self.final_hidden += window.sequence[idx]["duration"]
            idx -= 1
            if idx < 0:
                break
        if self.final_hidden > 0:
            self.final_hidden += self.final_truncated
            left = self.final_hidden
            idx = len(self.items) - 1
            for _ in range(len(self.items)):
                it = self.items[idx]
                outro = min(it.duration, left)
                self.items[idx] = PlItem(it.name, it.duration, it.intro, outro)
                left -= outro
                if left != 0:
                    idx -= 1
                else:
                    break
        while self.items and self.items[-1].visible <= 0:
            self.items.pop()

    def _update_data_table(self):
        pid = self.playlist.id
        text = f'{DATA_DEVICE}*PARAMETER*Data SET {self.table}[{pid}_0] = {{{{value = """";}}}};\r\n'
        for i, it in enumerate(self.items, 1):
            text += f'{self.table}[{pid}_{i}] = {{{{value = ""{it.name}"";duration = ""{it.visible}"";}}}};\r\n'
        VC.send_generic_one(text)

    def schedule_commands(self, scene_start):
        t = scene_start.add_frames(-self.scene.extra_delay_frames)
        cmds = []
        if self.playlist is None:
            return cmds
        s, pid = self.scene.viz_path, self.playlist.id
        if self.type == self.PROGRESS_BAR:
            for n, it in enumerate(self.items, 1):
                at = t.add_frames(it.intro)
                cmds.append(VizTimedCommand(at, f"T{at.time} {s}*TREE*{self.containers[0][0]}*FUNCTION*ControlDPObject*input SET {pid}_{n}"))
                cmds.append(VizTimedCommand(at, self.director.reset(f"T{at.time}")))
                cmds.append(VizTimedCommand(at, self.director.continue_(f"T{at.time}")))
                t = t.add_frames(it.duration)
        else:
            count = len(self.items)
            for n1, it in enumerate(self.items):
                if n1 == 0:
                    for path, off in self.containers:
                        num = (n1 + off) % count + 1 if n1 + off < count + self.repeated else 0
                        cmds.append(VizTimedCommand(t, f"T{t.time} {s}*TREE*{path}*FUNCTION*ControlDPObject*input SET {pid}_{num}"))
                start = t
                end = start.add_frames(it.duration)
                t = start.add_frames(max(it.duration + self.play_offset, 0))
                for path, off in self.containers:
                    num = (n1 + off) % count + 1 if n1 + off < count + self.repeated else 0
                    cmds.append(VizTimedCommand(t, f"T{t.time} {s}*TREE*{path}*FUNCTION*ControlDPObject*input SET {pid}_{num}"))
                cmds.append(VizTimedCommand(t, self.director.playback_section(f"T{t.time}", "Start", "End")))
                t = end
            if count == 0:
                for path, off in self.containers:
                    # (sic) the C# omits the leading "T" here.
                    cmds.append(VizTimedCommand(t, f"{t.time} {s}*TREE*{path}*FUNCTION*ControlDPObject*input SET {pid}_0"))
        if self.final_hidden > 0:
            at = t.add_frames(-self.final_hidden)
            cmds.append(VizTimedCommand(at, f"T{at.time} {s}*TREE*{self.path}*ACTIVE SET 0"))
        return cmds


class PlItem:
    def __init__(self, name, duration, intro=0, outro=0):
        self.name, self.duration = name, duration
        self.intro = self.outro = 0
        if intro + outro <= duration:
            self.intro = min(duration, intro)
            self.outro = min(duration - self.intro, outro)

    @property
    def visible(self):
        return self.duration - (self.intro + self.outro)


# ---------------------------------------------------------------------------
# VizScene
def rand6():
    return "".join(random.choice(string.ascii_uppercase + string.digits) for _ in range(6))


class VizScene:
    def __init__(self, sid, path, display_name, bucket, icon, hide):
        self.id, self.path = sid, path
        self.display_name, self.display_bucket, self.display_icon = display_name, bucket, icon
        self.hide_in_transition = hide
        self.refs = []
        self.window = None
        self.loaded = False
        self.run_time_name = self.viz_path = None
        self.directors, self.audio_clips, self.sorted_audio = [], {}, []
        self.auto_layouts, self.road_label_managers, self.scrollers = [], [], []
        self.playlist_scrollers, self.warning_polygons, self.movies = [], [], []
        self.min_max, self.data_writers, self.pause_points = [], [], []
        self.scene_preload = None
        self.transition_info = ("", 0, "", 0)
        self.audio_tracks = None
        self.extra_delay_frames = 0

    @property
    def default_director(self):
        return self.get_director("Default")

    def get_director(self, name):
        return next((d for d in self.directors if d.name == name), None)

    def add_ref(self, r):
        r.parent_scene = self
        self.refs.append(r)

    # --- LoadScene(noEngine) ------------------------------------------------
    def _load_scene_files(self):
        if self.run_time_name is None:
            root = os.path.join(ARGS.pool, "scene")
            full = os.path.join(root, self.path + ".peak")
            self.layout_file = os.path.join(root, self.path + "_SceneLayout.xml")
            rt_dir = os.path.join(os.path.dirname(full), "_runtime")
            rel = rt_dir.replace(root + "\\", "")
            os.makedirs(rt_dir, exist_ok=True)
            base = os.path.splitext(os.path.basename(full))[0]
            while True:
                name = os.path.join(rt_dir, f"i2_{base}{rand6()}.peak")
                if not os.path.exists(name):
                    break
            shutil.copyfile(full, name)
            self.run_time_name = name
            self.viz_path = f"SCENE*{rel.replace(os.sep, '/')}/{os.path.splitext(os.path.basename(name))[0]}"
            self.viz_short_name = self.viz_path.rsplit("/", 1)[-1]
            self._load_scene_layout()
            for r in self.refs:
                r.viz_scene_path = self.viz_path
        VC.send_background_load(self.viz_path)

    def _load_scene_layout(self):
        try:
            doc = ET.parse(self.layout_file).getroot()
        except Exception as e:  # noqa: BLE001
            raise ControllerError(f"Error reading scene layout file {self.layout_file}: {e}")
        for tl in doc.findall("Timeline"):
            d = VizDirector(tl.get("name"), int(tl.get("duration")), int(tl.get("start")), self)
            for ev in tl.findall("Event"):
                d.create_event(ev.get("name"), ev.get("type"), int(ev.get("time")), int(ev.get("duration", "-1")))
            self.directors.append(d)
        for a in doc.findall("Audio/Audio"):
            clip = VizI2Audio(a.get("path"), float(a.get("level", "1")), float(a.get("balance", "0")),
                              int(a.get("startFrame", "0")), int(a.get("endFrame", "0")), int(a.get("track")),
                              float(a.get("mix", "0.2")), a.get("truncate", "False").lower() == "true",
                              int(a.get("mode", "-1")), self)
            self.audio_clips.setdefault(a.get("refName"), []).append(clip)
            self.sorted_audio.append(clip)
        self.sorted_audio.sort(key=lambda c: c.start_frame)
        for a in doc.findall("DesignAutoLayouts/DesignAutoLayout"):
            self.auto_layouts.append((a.get("path"), int(a.get("layoutFrame", "0"))))
        for r in doc.findall("RoadLabelManagers/RoadLabelManager"):
            self.road_label_managers.append(r.get("path"))
        for s in doc.findall("Scrollers/Scroller"):
            self.scrollers.append(VizScroller(s.get("name"), s.get("type"), s.get("key"), s.get("linkedObject", ""),
                                              s.get("ttsAudioDirector", ""), s.get("ttsAudioPath", ""),
                                              s.get("mode", "Multi") == "Single", self))
        for p in doc.findall("PlaylistScrollers/PlaylistScroller"):
            st = p.get("scrollType", "text").lower()
            ptype = {"text": 0, "image": 1, "progressbar": 2}.get(st, 0)
            ps = VizPlaylistScroller(self, p.get("path"), self.get_director(p.get("timeline")), p.get("dataTable"),
                                     int(p.get("offset", "0")), ptype, int(p.get("delay", "0")),
                                     int(p.get("delayOffset", "0")), int(p.get("leadOutDelay", "0")),
                                     int(p.get("leadOutDelayOffset", "0")), int(p.get("delayVisibilityFrames", "12")),
                                     int(p.get("initialTransitionFrames", "7")), int(p.get("finalTruncatedFrames", "4")),
                                     int(p.get("repeatedItemCount", "0")))
            for c in p.findall("Container"):
                ps.containers.append((c.get("path"), int(c.get("offset"))))
            self.playlist_scrollers.append(ps)
        self.warning_polygons = [w.get("path") for w in doc.findall("WarningPolygons/WarningPolygons")]
        self.movies = doc.findall("Movies/Movie")
        self.min_max = doc.findall("MinMaxControllers/MinMaxController")
        self.data_writers = doc.findall("DataWriters/DataWriter")
        self.pause_points = doc.findall("PausePointControllers/PausePointController")
        sp = doc.find("ScenePreload/ScenePreload")
        if sp is not None:
            self.scene_preload = sp.get("useStartTime", "False").lower() == "true"
        for t in doc.findall("SceneTransitionInfo"):
            self.transition_info = (t.get("initialPausePoint", ""), int(t.get("initialOffsetFrames", "0")),
                                    t.get("finalPausePoint", ""), int(t.get("finalOffsetFrames", "0")))
        for feature, items in (("Movies", self.movies), ("MinMaxControllers", self.min_max),
                               ("DataWriters", self.data_writers), ("PausePointControllers", self.pause_points)):
            if items:
                raise ControllerError(f"replay port: {feature} not ported (scene {self.path})")

    def load_scene(self, playlist, load_audio, duration_limit):
        if self.loaded:
            log("ctl-log", f"{self.viz_path} already loaded!")
            return False
        self._load_scene_files()
        self._load_data(playlist, load_audio, duration_limit)
        self._load_warning_data()
        self._layout_maps()
        self.loaded = True
        return True

    def _load_data(self, playlist, load_audio, duration_limit):
        self._init_scrollers(duration_limit)
        for r in self.refs:
            r.execute_load_commands(playlist)
            for clip in self.audio_clips.get(r.name, []):
                clip.resolve_audio_clip(self.default_director, duration_limit, r)
        if load_audio:
            offset = 0.0
            for clip in self.sorted_audio:
                offset += keep_going(lambda: clip.load_audio_clip(offset), 0.0,
                                     f"VizAudio.LoadAudioClip {self.path}")
        for sc in self.scrollers:
            for clip in self.sorted_audio:
                if sc.tts_path == clip.path:
                    sc.tts_audio = clip
            sc.execute_load_commands(playlist)

    def _init_scrollers(self, duration):
        for sc in self.scrollers:
            for r in self.refs:
                if r.is_template and r.template_dst == sc.ref_container:
                    sc.add_element(r)
            sc.duration = duration
            sc.viz_scene_path = self.viz_path
            answer = VC.send_generic_one(f"{self.viz_path}*TREE*{sc.ref_container}*GEOM GET")
            m = re.match(r"^GEOM\*#(?P<nodeId>[0-9]+)$", answer)
            if m:
                sc.viz_node_id = m["nodeId"]
            else:
                log("ctl-log", f"No scroller viz node id found!! ({answer})")

    def _load_warning_data(self):
        pvx = r"C:\Program Files\TWC\i2\Data\WarningMaps\bulletins.pvx"
        for w in self.warning_polygons:
            VC.send_generic_one(f"{self.viz_path}*TREE*{w}*FUNCTION*GeoPolygonManager*FileName SET {pvx}")
            VC.send_generic_one(f"{self.viz_path}*TREE*{w}*FUNCTION*GeoPolygonManager*Rebuild INVOKE")

    def _layout_maps(self):
        for m in self.road_label_managers:
            VC.send_generic_one(f"{self.viz_path}*TREE*{m}*FUNCTION*I2RoadLabelManager*Cut INVOKE")
            deadline = time.time() + SCENE_ASYNC_OPERATION_TIMEOUT
            while True:
                if VC.send_generic_one(f"{self.viz_path}*TREE*{m}*FUNCTION*I2RoadLabelManager*Place INVOKE") != "WORKING":
                    break
                if time.time() >= deadline:
                    raise ControllerError("I2RoadLabelManager cut timeout")
        for path, frame in self.auto_layouts:
            VC.send_generic_one(f"{self.viz_path}*STAGE SHOW {fmt_num(frame / 30.0)}")
            VC.send_generic_one(f"{self.viz_path}*TREE*{path}*FUNCTION*I2DesignAutoLayout*Place INVOKE")

    def get_audio_track(self, track):
        if self.audio_tracks is None:
            self._read_tracks()
        return self.audio_tracks.get(track)

    def _read_tracks(self):
        """VizScene.ReadTracks: parse GET_DIRECTOR_DATA exactly as the C# does."""
        self.audio_tracks = {}
        s = VC.send_generic_one(f"{self.viz_path}*STAGE*ANIMATION GET_DIRECTOR_DATA")
        index = s.find("{ SOUND ")
        while index >= 0:
            n1 = s.find("{ Track ", index + 1)
            if n1 >= 0:
                n2 = s.find(" ", n1 + 8)
                tr = VizAudioTrack(int(s[n1 + 8:n2]))
                n3 = s.rfind("{ DIRECTOR ", max(0, index - index + 1), index + 1)
                if n3 >= 0:
                    n4 = s.find(" ", n3 + 11)
                    if n4 >= 0:
                        n5 = s.find(" ", n4 + 1)
                        if n5 >= 0:
                            n6 = s.find(" ", n5 + 1)
                            if n6 >= 0:
                                name = s[n5 + 1:n6]
                                tr.director = self.get_director(name)
                                if tr.director is None:
                                    raise ControllerError(f"Director '{name}' not found in Scene '{name}' can not read tracks.")
                n7 = s.find("{Clipname} #", index + 1)
                if n7 >= 0:
                    n8 = s.find(" ", n7 + 12)
                    tr.clip = s[n7 + 11:n8]
                n9 = s.find("{Volume} #", index + 1)
                if n9 >= 0:
                    n10 = s.find(" ", n9 + 9)
                    tr.volume = s[n9 + 8:n10]
                n11 = s.find("{Balance} #", index + 1)
                if n11 >= 0:
                    n12 = s.find(" ", n11 + 11)
                    tr.balance = s[n11 + 10:n12]
                self.audio_tracks[tr.track] = tr
            index = s.find("{ SOUND ", index + 1)

    def examine_timeline_before_scheduling(self, window, start):
        for w in self.window.playlist.windows:
            if w.id == self.window.scroll_window:
                for ps in self.playlist_scrollers:
                    ps.examine(w, start)
                break

    def update_playlist_scroller(self, path, window, scroll):
        for ps in self.playlist_scrollers:
            if ps.path == path:
                ps.update_playlist(window, scroll)

    def find_timeline_event(self, name):
        for d in self.directors:
            e = d.get_event(name)
            if e is not None:
                return e
        return None

    def schedule_timeline_events(self, start, duration):
        if self.default_director is not None:
            cmds, stop_point = self.default_director.schedule_events(start, duration)
        else:
            cmds, stop_point = [], None
        cmds += self._schedule_audio(start, duration)
        for ps in self.playlist_scrollers:
            cmds += ps.schedule_commands(start)
        return cmds, stop_point

    def _schedule_audio(self, start, duration):
        cmds = []
        for clip in self.sorted_audio:
            cmds += clip.schedule_playback(start, self.default_director, duration)
        first = last = None
        vol = 20.0
        for clip in self.sorted_audio:
            if not clip.loaded:
                continue
            a = clip.start_time(start, self.default_director, duration)
            b = a.add_frames(int(clip.duration))
            v = clip.input_volume * 100.0
            if first is None:
                first, last, vol = a, b, v
            elif (a.ms - last.ms) / 1000.0 > 2.0:
                cmds.append(VizTimedCommand(first, f"T{first.time} {AUDIO_DEVICE}*PARAMETER*PlayUntil SET "
                                                   f"{self.window.playlist.id}-{last.time}*{fmt_num(vol)}"))
                first, last = a, b
            else:
                last = b
        if first is not None:
            cmds.append(VizTimedCommand(first, f"T{first.time} {AUDIO_DEVICE}*PARAMETER*PlayUntil SET "
                                               f"{self.window.playlist.id}-{last.time}*{fmt_num(vol)}"))
        return cmds

    def safe_close_scene(self, delete):
        try:
            if self.loaded:
                VC.send_generic_one(f"{self.viz_path} CLOSE")
                if not VC.is_scene_loaded(self.viz_path):
                    self.loaded = False
        except EngineConnectionException:
            pass
        finally:
            if self.run_time_name and delete and os.path.exists(self.run_time_name):
                remove_runtime_copy(self.run_time_name)


# ---------------------------------------------------------------------------
class VizWindow:
    def __init__(self, wid, transition, scroll_window, immediate_replace):
        self.id, self.transition, self.scroll_window = wid, transition, scroll_window
        self.immediate_replace = immediate_replace
        try:
            layer = int(wid)
        except ValueError:
            raise ControllerError(f"Unknown window id {wid}. Cannot load playlist.")
        if layer < 1 or layer > 11:
            raise ControllerError(f"Unknown window id {wid}. Cannot load playlist.")
        self.viz_layer = layer + 1
        if transition:
            raise ControllerError(f"replay port: window transition '{transition}' not ported")
        self.scenes, self.sequence = {}, []
        self.playlist = None
        self.initial_hidden_frames = 0
        self.clear_cmd_number = None
        self.pre_roll_timer = None
        self.all_loaded = False
        self.next_index = 0
        self.end_time = None

    def add_scene(self, s):
        self.scenes[s.id] = s
        s.window = self

    def load(self):
        limit = SCENE_LOAD_PREROLL * 30
        total = 0
        for ref in self.sequence:
            self.scenes[ref["id"]].load_scene(self.playlist, True, ref["duration"])
            total += ref["duration"]
            if total > limit:
                break

    def run(self, start, delay):
        cmd_time = start.add_frames(-delay)
        for ref in self.sequence:
            ref["start"] = cmd_time
            cmd_time = cmd_time.add_frames(ref["duration"])
        if not self.playlist.params.get("ReloadAndRepeat", "False").lower() == "true":
            self.clear_at(cmd_time)
        self.next_index = 0
        if not self.sequence:
            return
        self.load_and_schedule_scenes(self.playlist.initial_timed, cmd_time)

    def load_and_schedule_scenes(self, timed, end_cmd_time):
        if self.playlist.is_cancelled:
            return
        more = True
        schedule_next = True
        start = self.sequence[self.next_index]["start"]
        horizon = start.add_seconds(SCENE_LOAD_PREROLL)
        while more:
            ref = self.sequence[self.next_index]
            scene = self.scenes[ref["id"]]
            scene.load_scene(self.playlist, True, ref["duration"])
            rt = render_time()
            if rt > start:
                log("ctl-warn", f"LOADING: PRE-ROLL EXCEEDED! {scene.viz_path} start {start}, render {rt}")
            duration = ref["duration"]
            end = start.add_frames(duration)
            if rt >= end:
                ctl_error(f"LOADING: LOAD time failure! Skipping Product Playback of {scene.viz_path}!")
                scene.safe_close_scene(True)
            else:
                self._gen_timed_cmds(timed, start, scene, duration)
            if self.playlist.is_cancelled:
                scene.safe_close_scene(True)
                return
            self.next_index += 1
            if self.next_index < len(self.sequence):
                start = self.sequence[self.next_index]["start"]
                if start > horizon:
                    more = False
            else:
                more = schedule_next = False
                self.all_loaded = True
        if schedule_next:
            self._schedule_pre_roll_callback(timed)

    def _gen_timed_cmds(self, timed, start, scene, duration):
        scene.examine_timeline_before_scheduling(self, start)
        start = start.add_frames(scene.extra_delay_frames)
        cmds = self._schedule_scene_playback(scene, start)
        more, stop_point = scene.schedule_timeline_events(start, duration)
        cmds += more
        if stop_point is not None and stop_point.cmd:
            self.playlist.stop_point_cmd = stop_point.cmd
        if timed is not None:
            timed.extend(cmds)
        else:
            self.playlist.send_timed_cmds(cmds)

    def _schedule_pre_roll_callback(self, timed):
        ref = self.sequence[self.next_index]
        when = ref["start"].add_seconds(-SCENE_LOAD_PREROLL)
        idx = self.next_index
        if 0 < idx < len(self.sequence):
            prev = self.scenes[self.sequence[idx - 1]["id"]]
            if prev.scene_preload:
                when = self.sequence[idx - 1]["start"]
        rt = render_time()
        if rt > when:
            when = rt

        def fire():
            try:
                self.load_and_schedule_scenes(None, None)
            except EngineConnectionException as e:
                ctl_error(f"Pre-Roll Timer CallBack: EngineConnectionException ({e}). Will call Reset.")
            except ControllerError as e:
                ctl_error(f"Pre-Roll Timer CallBack: Error while calling LoadAndScheduleScenes. "
                          f"Will call CancelPlaylist. Exception: {e}")
                if not ARGS.keep_going:
                    PLM.cancel_playlist_now(self.playlist.id)
        self.pre_roll_timer = SCHED.add(when, f"pre-roll window {self.id} scene {ref['id']}", fire)

    def _schedule_scene_playback(self, vs, start):
        p = vs.viz_path
        cmds = []
        self.initial_hidden_frames = 0
        if vs.hide_in_transition:
            ipp, ioff = vs.transition_info[0], vs.transition_info[1]
            if ipp.strip():
                ev = vs.find_timeline_event(ipp)
                if ev is not None:
                    self.initial_hidden_frames += ev.position
                else:
                    ctl_error(f"The scene {vs.path} does not have an event named {ipp}")
            self.initial_hidden_frames += ioff
        if self.initial_hidden_frames == 0:
            cmds.append(VizTimedCommand(start, f"T{start.time} {p}*STAGE SHOW 0.0"))
            cmds.append(VizTimedCommand(start, f"T{start.time} REND*{self.viz_layer} SET_OBJECT_ONCE {p}"))
            cmds.append(VizTimedCommand(start, f"T{start.time} {p}*STAGE START"))
        else:
            shown = start
            start = start.add_frames(-self.initial_hidden_frames)
            cmds.append(VizTimedCommand(start, f"T{start.time} {p}*STAGE SHOW 0.0"))
            cmds.append(VizTimedCommand(start, f"T{start.time} {p}*STAGE START"))
            cmds.append(VizTimedCommand(shown, f"T{shown.time} REND*{self.viz_layer} SET_OBJECT_ONCE {p}"))
        return cmds

    def clear_at(self, t):
        self.cancel_pending_clear()
        answer = VC.send_timed([VizTimedCommand(t, f"T{t.time} REND*{self.viz_layer} SET_OBJECT")])[0]
        m = TIMED_ANSWER_RE.match(answer)
        self.clear_cmd_number = m["cmdNumber"] if m else None

    def cancel_pending_clear(self):
        if self.clear_cmd_number:
            self.playlist.cancel_timed_cmd(self.clear_cmd_number)
        self.clear_cmd_number = ""

    def unload(self):
        current = ""
        if self.playlist.is_running:
            current = VC.send_generic_one(f"REND*{self.viz_layer} GET_OBJECT")
        for ref in self.sequence:
            if current == self.scenes[ref["id"]].viz_path:
                VC.send_generic_one(f"REND*{self.viz_layer} SET_OBJECT")
        self.close_all_scenes(True)

    def close_all_scenes(self, delete):
        loaded = {}
        for ref in self.sequence:
            sc = self.scenes[ref["id"]]
            if sc.viz_path and sc.loaded:
                loaded[sc.viz_path[6:]] = sc
        cmds = [f"{sc.viz_path} CLOSE" for sc in loaded.values()] + ["SCENE INFO"]
        answers = VC.send_generic(cmds)
        still = {m["NAME"] for m in VC.info_re.finditer(answers[-1])}
        for key, sc in loaded.items():
            if key not in still:
                sc.loaded = False
        if delete:
            for ref in self.sequence:
                sc = self.scenes[ref["id"]]
                if sc.run_time_name and os.path.exists(sc.run_time_name):
                    remove_runtime_copy(sc.run_time_name)


class VizPlaylist:
    def __init__(self, pid, duration):
        self.id, self.duration = pid, duration
        self.windows = []
        self.params = {}
        self.is_running = self.is_cancelled = self.is_cancel_pending = False
        self.initial_timed = []
        self.stop_point_cmd = None
        self.stop_point_number = None
        self.command_log = []
        self.start_time = None
        self.unload_timer = None

    def load(self):
        # VizDpFileManager.SendUpdatedDPFiles: no pending DP files in this replay.
        for w in self.windows:
            w.load()

    def run(self, start, delay):
        self.is_running = True
        self.start_time = start
        for w in self.windows:
            w.end_time = start.add_frames(self.duration - delay - w.initial_hidden_frames)
            w.run(start, delay)
        self.send_timed_cmds(self.initial_timed)
        self.initial_timed = []

    def send_timed_cmds(self, cmds):
        if self.is_cancelled or not cmds:
            return
        answers = VC.send_timed(cmds)
        for c, a in zip(cmds, answers):
            m = TIMED_ANSWER_RE.match(a)
            n = m["cmdNumber"] if m else None
            c.id = n
            self.command_log.append(c)
            if self.stop_point_cmd == c.cmd:
                if self.stop_point_number:
                    self.cancel_timed_cmd(self.stop_point_number)
                self.stop_point_number = n

    def cancel_timed_cmd(self, number):
        VC.send_generic([f"MAIN*GLOBAL*TIMED_COMMAND DELETE {number}"], respond=False)

    def cancel(self):
        self.is_cancelled = True
        cmds = [f"MAIN*GLOBAL*TIMED_COMMAND DELETE {c.id}" for c in self.command_log]
        if cmds:
            cmds.append(f"{AUDIO_DEVICE}*PARAMETER*CancelPlaylist SET {self.id}")
            VC.send_generic(cmds, respond=False)
        for w in self.windows:
            w.cancel_pending_clear()
        if self.is_running:
            for w in self.windows:
                VC.send_generic_one(f"REND*{w.viz_layer} SET_OBJECT")
        self.is_running = False

    def unload(self):
        try:
            for w in self.windows:
                w.unload()
        finally:
            self.is_running = False


# ---------------------------------------------------------------------------
class PlaylistManager:
    def __init__(self):
        self.playlists = {}

    def load_playlist(self, el):
        pid = el.get("id")
        log("ctl-log", f"Processing LoadPlaylist XML tag for playlist {pid}")
        p = VizPlaylist(pid, int(el.get("totalDuration")))
        params = el.find("PlaylistParameters")
        p.params = {c.tag: (c.text or "") for c in params} if params is not None else {}
        for w_el in el.findall("Window"):
            p.windows.append(self.process_window(w_el))
            p.windows[-1].playlist = p
        self.playlists[pid] = p
        log("ctl-log", f"Loading playlist {pid} in Viz|Engine")
        try:
            p.load()
        except (ControllerError, EngineConnectionException) as e:
            ctl_error(f"Error loading playlist {pid}. Reason: {e}")
            if not ARGS.keep_going:
                self.cancel_playlist_now(pid)
                raise
        return p

    def process_window(self, el):
        w = VizWindow(el.get("id"), el.get("transition", ""), el.get("scrollWindow", ""),
                      el.get("immediateReplace", "True").lower() == "true")
        defs = {}
        for s_el in el.findall("Scenes/Scene"):
            path = s_el.get("path")
            name = s_el.get("name", "") or (path.rsplit("\\", 1)[-1] if "\\" in path else path)
            sc = VizScene(s_el.get("id"), path, name, s_el.get("displayBucket", ""), s_el.get("displayIcon", ""),
                          s_el.get("hideInTransition", "false").lower() == "true")
            for r_el in s_el.findall("Refs/Ref"):
                dr = data_reference_factory(r_el.get("name"), r_el.get("type"), r_el.get("resolvedKey"),
                                            r_el.get("template"))
                body = r_el.find(r_el.get("type"))
                for child in (list(body) if body is not None else []):
                    dr.add(child.tag, "".join(child.itertext()))
                sc.add_ref(dr)
            defs[sc.id] = sc
        seq_el = el.find("SceneSequence")
        if seq_el is None:
            raise ControllerError(f"Invalid Playlist Error: No Sequence Blocks Defined for window {w.id}")
        counts = {}

        def process_sequence(seq):
            repeat = int(seq.get("repeat", "0"))
            while True:
                for child in seq:
                    if child.tag == "SceneRef":
                        sid = child.get("sceneId")
                        if sid not in counts:
                            counts[sid] = 1
                            sc = defs[sid]
                        else:
                            counts[sid] += 1
                            # VizScene(VizScene) dereferences scenePreload, which is null
                            # before the layout is loaded.
                            raise ControllerError("NullReferenceException cloning repeated scene "
                                                  f"{sid} (VizScene copy constructor)")
                        new_id = f"{sid}-{counts[sid]}"
                        w.sequence.append({"id": new_id, "duration": int(child.get("duration")), "start": None})
                        sc.id = new_id
                        w.add_scene(sc)
                    elif child.tag == "SceneSequence":
                        process_sequence(child)
                if repeat <= 0:
                    break
                repeat -= 1
        process_sequence(seq_el)
        return w

    def run_playlist(self, pid, start):
        p = self.playlists.get(pid)
        if p is None:
            ctl_error(f"Could not find a playlist with id {pid}. Cannot run! Did we miss the LOAD?")
            return
        rt = render_time()
        delay = 0
        if rt > start:
            delay = rt - start
            log("ctl-warn", f"Late trigger: {delay} frames")
            start = rt
        log("ctl-log", f"Running playlist {pid} at {start.time} in Viz|Engine")
        if not ARGS.no_unload:
            unload_at = start.add_seconds(p.duration // 30 + PLAYLIST_CLEANUP_DELAY)
            p.unload_timer = SCHED.add(unload_at, f"unload playlist {pid}", lambda: self.unload_playlist(pid))
        try:
            p.run(start, delay)
        except (ControllerError, EngineConnectionException) as e:
            ctl_error(f"Error running playlist {pid}. Reason: {e}")
            if not ARGS.keep_going:
                self.cancel_playlist_now(pid)
                raise
        if p.params.get("ReloadAndRepeat", "False").lower() == "true":
            log("ctl-log", "ReloadAndRepeat: next iteration is requested from the Executioner (not Viz traffic)")

    def unload_playlist(self, pid):
        p = self.playlists.pop(pid, None)
        if p is None:
            return
        log("ctl-log", f"Unloading playlist {pid} in Viz|Engine")
        try:
            p.unload()
        except (ControllerError, EngineConnectionException) as e:
            ctl_error(f"Error unloading playlist {pid}. Reason: {e}")

    def cancel_playlist_now(self, pid):
        p = self.playlists.pop(pid, None)
        if p is None:
            return
        log("ctl-log", f"Now cancelling playlist {pid} in Viz|Engine")
        try:
            p.cancel()
            p.unload()
        except (ControllerError, EngineConnectionException) as e:
            ctl_error(f"Error cancelling playlist {pid}. Reason: {e}")


PLM = PlaylistManager()


def keep_going(fn, fallback, where):
    """Faithful by default (the exception propagates); --keep-going records it and continues."""
    try:
        return fn()
    except ControllerError as e:
        if not ARGS.keep_going:
            raise
        ctl_error(f"[keep-going] {where}: {e}")
        return fallback


# ---------------------------------------------------------------------------
def find_documents(docs, pid):
    load = run = None
    for name in sorted(os.listdir(docs)):
        if not name.startswith("presentation-") or not name.endswith(".xml"):
            continue
        try:
            root = ET.parse(os.path.join(docs, name)).getroot()
        except ET.ParseError:
            continue
        for el in root:
            if el.get("id") != pid:
                continue
            if el.tag == "LoadPlaylist":
                load = (name, el)
            elif el.tag == "RunPlaylist":
                run = (name, el)
    return load, run


def snapshot(label):
    path = os.path.abspath(os.path.join(ARGS.out, f"{label}.png"))
    log("obs", f"snapshot {label}")
    answer = VC.send_generic_one(f"RENDERER SNAPSHOT {path} RGB")
    layers = VC.send_generic([f"REND*{n} GET_OBJECT" for n in range(1, 14)])
    on = {n: v for n, v in zip(range(1, 14), layers) if v}
    log("obs", {"snapshot": label, "layers": on})
    print(f"snapshot {label}: {answer!r} layers={ {n: v.rsplit('/', 1)[-1] for n, v in on.items()} }")


def main():
    global ARGS, TRANSCRIPT, VC
    ap = argparse.ArgumentParser()
    ap.add_argument("--docs", required=True)
    ap.add_argument("--pool", required=True)
    ap.add_argument("--twc-root", default=r"L:\Program Files (x86)\TWC\i2")
    ap.add_argument("--playlist", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=6100)
    ap.add_argument("--udp-port", type=int, default=7100, help="loading-callback port (the controller uses 7100)")
    ap.add_argument("--lead", type=float, default=2.0, help="seconds between load end and playlist start")
    ap.add_argument("--snap", type=float, action="append", default=[],
                    help="snapshot N seconds after the playlist start")
    ap.add_argument("--run-seconds", type=float, default=None, help="stop after this many seconds of playout")
    ap.add_argument("--keep-going", action="store_true",
                    help="record controller exceptions and continue instead of cancelling (deviation)")
    ap.add_argument("--no-unload", action="store_true")
    ARGS = ap.parse_args()
    ARGS.pool = os.path.abspath(ARGS.pool)
    os.makedirs(ARGS.out, exist_ok=True)
    TRANSCRIPT = open(os.path.join(ARGS.out, "transcript.jsonl"), "w", encoding="utf-8")
    load, run = find_documents(ARGS.docs, ARGS.playlist)
    if load is None:
        sys.exit(f"no LoadPlaylist document for {ARGS.playlist}")
    log("doc", f"load {load[0]}" + (f", run {run[0]} (original start {run[1].get('startTime')})" if run else ""))
    VC = VizConnection(ARGS.host, ARGS.port)
    VC.connect()
    snapshot("00-connected")
    playlist = None
    try:
        playlist = PLM.load_playlist(load[1])
    except (ControllerError, EngineConnectionException):
        pass
    start = None
    if playlist is not None and run is not None and ARGS.playlist in PLM.playlists:
        start = render_time().add_seconds(0).add_frames(int(ARGS.lead * 29.97))
        try:
            PLM.run_playlist(ARGS.playlist, start)
        except (ControllerError, EngineConnectionException):
            pass
    observers = []
    if start is not None:
        for s in ARGS.snap:
            observers.append({"when": start.ms + int(s * 1000), "done": False,
                              "fn": (lambda s=s: snapshot(f"t{s:07.2f}"))})
        total = playlist.duration / 29.97
        end_s = ARGS.run_seconds if ARGS.run_seconds is not None else total + PLAYLIST_CLEANUP_DELAY + 3
        SCHED.run_until(start.ms + int(end_s * 1000), observers)
    snapshot("99-final")
    errors = [(c, a) for c, a in VC.answers if "ERROR" in a]
    summary = {"playlist": ARGS.playlist, "documents": [load[0], run[0] if run else None],
               "commands": len(VC.answers), "error_answers": len(errors),
               "controller_errors": CTL_ERRORS}
    with open(os.path.join(ARGS.out, "summary.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, indent=2)
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
