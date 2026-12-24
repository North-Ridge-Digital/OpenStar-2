"""Full Azul HD (i2HD) playlist video, deterministic and offline.

Pipeline (docs/AZUL_HD_PLAYLIST.md):
  1. plan     - evaluate the HD unit's Azul product rules (Managed\\Products\\
                domestic\\Azul\\{Back,Main,AdCrawl,SideBar_top,SideBar_radar})
                with the i2 DynamicPlaylistEngine rules (priority-ordered
                seeding with mutual exclusions, final order by displayOrder;
                durations in 1/30 s frames).
  2. document - synthesize a RenderControl LoadPlaylist document for the HD Azul
                theme's five windows, read from Managed\\Themes\\domestic\\Azul.xml:
                window 4 Back, 5 Main, 6 SideBar_top (repeat), 7 SideBar_radar,
                8 AdCrawl. Scene Refs come from each scene's _SceneRefs.xml and
                the product _DfltCfg.xml templates.
  3. run      - drive `videlicet program-host` (the engine on a virtual clock)
                with the unmodified i2 RenderController port
                (i2_rendercontrol_replay.py), whose wall clock, socket and UDP
                are replaced by a virtual transport.
  4. mux      - ffmpeg: program video + mixed engine audio -> MP4 (1920x1080).

Sources: the HD unit (this machine's D:, i2 at Program Files\\TWC\\I2, Viz data
at Program Files\\vizrt\\viz\\data) is read-only. Its Volatile\\RenderControlDocs
is empty - no captured on-air state was on that box - so the record bodies come
from the SD unit's saved Jan-2017 documents (L:\\Program Files (x86)\\TWC\\i2\\
Volatile\\RenderControlDocs), the same real records the SD i2Jr playlist video
used: scenario Pecos NM, local 2017-01-02 10:05 MST. Only records are shared;
scenes, products, theme and pool are the HD unit's own.

Output goes under --out (default renders/azul-hd-playlist).
"""
import argparse
import datetime as dt
import importlib.util
import json
import os
import pickle
import re
import socket
import subprocess
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
# The HD unit (i2HD): i2 at D:\Program Files\TWC\I2, Viz 2.8 data on the same
# drive. Originally the unit's C: and D: partitions; its D: (maps/movies/volatile)
# is the M: mount here.
MANAGED = r"D:\Program Files\TWC\I2\Managed"
TWC_ROOT = r"D:\Program Files\TWC\I2"
UNIT_SCENES = r"D:\Program Files\vizrt\viz\data\scene"
POOL = r"D:\Program Files\vizrt\viz\data"
THEME = os.path.join(MANAGED, "Themes", "domestic", "Azul.xml")
PLANT = "domestic"
GROUP_ROOT = os.path.join(MANAGED, "Products", PLANT, "Azul")
# Record bodies: the SD unit's saved documents (the HD unit has none).
RECORD_DOCS_ROOT = r"L:\Program Files (x86)\TWC\i2"
MAPS = r"M:\TWC\I2\Maps"
DATAPOOL_CONFIG = r"G:\VizPeak_Azul_RE\ref\i2\datapool"
FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"
# The runtime DLLs (zlib/libtiff/libstdc++) come from Strawberry GCC. When this
# script runs under a shell whose PATH has MSYS2/Git's mingw64 ahead of it, the
# child fails to start (0xC0000139, entry point not found), so the GCC bin
# directory is put first for the engine process.
GCC_BIN = r"C:\Strawberry\c\bin"
FRAME_RATE = 30.0  # PlaylistProps durations and SceneRef durations are in 1/30 s (PlaylistBuilder.cs:363)
WIDTH, HEIGHT, ASPECT, KEY_MODE = 1920, 1080, "1.777778", "0"
PLAYLIST_ID = "azuli2hd0001"

# ---------------------------------------------------------------------------
# Scenario: what the i2 would know "now". The saved record snapshot is Pecos NM
# (the SD unit's evidence set - the only real i2-side record store available).
SCENARIO = {
    "location": "1_US_USNM0229",
    "others": ["1_US_USNM0170", "1_US_USNM0210", "1_US_USNM0292"],
    "local": dt.datetime(2017, 1, 2, 10, 5, 0),
    "utc_offset": -7,
    "keywords": [],
    "have_types": {"LocalDailyFcst", "LocalHourlyFcst", "LocalObs", "LocalLocationProps",
                   "LocalDaypartCompositeFcst", "LocalDaypartCompositeFcstAudio"},
}


def scenario_epoch_ms():
    utc = SCENARIO["local"] - dt.timedelta(hours=SCENARIO["utc_offset"])
    return int(utc.replace(tzinfo=dt.timezone.utc).timestamp() * 1000)


# ---------------------------------------------------------------------------
# 1. plan
def load_record_index():
    path = os.path.join(REPO, "build", "recon", "azul", "record_index.pkl")
    if not os.path.exists(path):
        subprocess.check_call([sys.executable, os.path.join(HERE, "azul_record_index.py")], cwd=REPO)
    return pickle.load(open(path, "rb"))["idx"]


class Rules:
    def __init__(self, idx):
        self.idx = idx
        self.unknown = set()

    def field(self, name, source):
        if name == "keywords":
            return SCENARIO["keywords"]
        if name == "time":
            return SCENARIO["local"].strftime("%H:%M:%S")
        if name == "minute":
            return SCENARIO["local"].minute
        if name == "timeUTC":
            return (SCENARIO["local"] - dt.timedelta(hours=SCENARIO["utc_offset"])).strftime("%H:%M:%S")
        if name == "precipChance":
            hour1 = SCENARIO["local"].replace(minute=0) + dt.timedelta(hours=1)
            key = f"{SCENARIO['location']}-{hour1:%Y%m%d-%H%M%S}-FcstIconMapping-WxManMapping"
            body = self.idx.get(("LocalHourlyFcst", key), "")
            m = re.search(r"<precipChance>([\d.]+)</precipChance>", body)
            return float(m.group(1)) if m else 0.0
        self.unknown.add(name)
        return None

    def ev(self, e):
        t = e.tag
        if t == "Literal":
            v = e.find("Value")
            text = v.text if v is not None and v.text is not None else ""
            return float(text) if re.fullmatch(r"-?\d+(\.\d+)?", text) else text
        if t == "Field":
            return self.field(e.get("name"), e.get("source"))
        if t == "Function":
            n = e.get("name")
            a = [self.ev(c) for c in e]
            if n == "if":
                return bool(a[0]) if a else False
            if n in ("equal", "strEqual"):
                return a[0] == a[1]
            if n == "contains":
                return a[1] in (a[0] or [])
            if n in ("timeBefore", "timeOnOrAfter"):
                lhs, rhs = a[0], a[1]
                if lhs is None or rhs is None:
                    return False
                return (lhs < rhs) if n == "timeBefore" else (lhs >= rhs)
            if n == "and":
                return all(a)
            if n == "or":
                return any(a)
            if n == "not":
                return not a[0]
            if n == "exists":
                src = a[0] if isinstance(a[0], str) else ""
                m = re.match(r"DataSourceI2_(\w+?)_\d+$", src)
                return bool(m) and ("Local" + m.group(1)) in SCENARIO["have_types"]
            if n in ("greaterThan", "lessThan", "greaterThanEqual"):
                if a[0] is None or a[1] is None:
                    return False
                return {"greaterThan": a[0] > a[1], "lessThan": a[0] < a[1], "greaterThanEqual": a[0] >= a[1]}[n]
            if n.startswith("date"):
                return False
            self.unknown.add(n)
            return False
        if t == "Code":
            return self.ev(e[0])
        raise ValueError(t)


def plan(idx, group):
    """DynamicPlaylistEngine: products whose first true rule is active, seeded by priority
    with two-way exclusions, then ordered by displayOrder (name as tiebreak)."""
    rules = Rules(idx)
    root = os.path.join(GROUP_ROOT, group)
    products = []
    for fn in sorted(os.listdir(root)):
        if fn.endswith("_DfltCfg.xml") or not fn.endswith(".xml"):
            continue
        tr = ET.parse(os.path.join(root, fn)).getroot()
        scene = tr.findtext("ScenePath")
        chosen = None
        for rule in tr.iter("Rule"):
            pp = rule.find("PlaylistProps")
            code = rule.find("Code")
            if pp is None or code is None:
                continue
            if rules.ev(code):
                chosen = pp.attrib
                break
        if chosen is None or chosen.get("active") != "true":
            continue
        products.append({"name": fn[:-4], "scene": scene, "priority": int(chosen["priority"]),
                         "order": int(chosen["displayOrder"]), "duration": int(chosen["duration"]),
                         "excl": [x.strip() for x in chosen.get("exclusiveProducts", "").split(",") if x.strip()]})
    products.sort(key=lambda p: (p["priority"], p["order"], p["name"]))
    seeded = []
    for p in products:
        if all(p["name"] not in q["excl"] and q["name"] not in p["excl"] for q in seeded):
            seeded.append(p)
    seeded.sort(key=lambda p: (p["order"], p["name"]))
    return seeded, sorted(rules.unknown)


def theme_windows():
    """Managed\\Themes\\domestic\\Azul.xml: window id -> product group. Window ids
    are Viz scene slots (the engine composites in slot order), so the ids sort
    back-to-front: 4 Back < 5 Main < 6 SideBar_top < 7 SideBar_radar < 8 AdCrawl."""
    wins = []
    for w in ET.parse(THEME).getroot().findall("Window"):
        g = w.find("ProdGroup")
        if g is None or not (g.text or "").strip():
            continue
        wins.append({"id": int(w.get("id")), "repeat": (w.get("repeat") or "false") == "true",
                     "group": g.text.strip().replace("\\", "/").rsplit("/", 1)[-1]})
    return sorted(wins, key=lambda w: w["id"])


# ---------------------------------------------------------------------------
# 2. document
def tokens():
    loc, now = SCENARIO["location"], SCENARIO["local"]
    others = SCENARIO["others"]
    t = {"PrimaryLocation": loc, "PrimaryLatitudeLongitude": "W105.68-N35.57"}
    for i, name in enumerate(("DayPlusZero", "DayPlusOne", "DayPlusTwo", "DayPlusThree", "DayPlusFour",
                              "DayPlusFive", "DayPlusSix", "DayPlusSeven")):
        t[name] = f"{now + dt.timedelta(days=i):%Y%m%d}"
    t["DayMinusOne"] = f"{now - dt.timedelta(days=1):%Y%m%d}"
    for i, name in enumerate(("HourPlusOne", "HourPlusTwo", "HourPlusThree", "HourPlusFour", "HourPlusFive",
                              "HourPlusSix", "HourPlusSeven", "HourPlusEight", "HourPlusNine", "HourPlusTen"), 1):
        t[name] = f"{now.replace(minute=0) + dt.timedelta(hours=i):%Y%m%d-%H%M%S}"
    nxt = lambda hour, days=0: (now.replace(hour=hour, minute=0) + dt.timedelta(days=days)).strftime("%Y%m%d-%H0000")
    for name, hour in (("First_12pm", 12), ("First_3pm", 15), ("First_5pm", 17), ("First_8pm", 20)):
        t[name] = nxt(hour)
    t["First_12am"] = nxt(0, 1)
    t["First_6am"] = nxt(6, 1)
    # Daypart composite keys: 07:00 / 19:00 dayparts (derived: the saved records use these keys).
    t.update({"Today": nxt(7), "Tonight": nxt(19), "Tomorrow": nxt(7, 1), "Tomorrow_Night": nxt(19, 1),
              "Next_12_Hours": nxt(19), "Next_12_to_24_Hours": nxt(7, 1),
              "Next_24_to_36_Hours": nxt(19, 1), "Next_36_to_48_Hours": nxt(7, 2)})
    t["TodayName"], t["TomorrowName"] = f"{now:%A}", f"{now + dt.timedelta(days=1):%A}"
    pool = [loc] + others
    for prefix, n in (("NearbyLocation", 4), ("MetroMapCity", 8), ("LocalRadarCity", 8), ("RegionalMapCity", 8),
                      ("Airport", 3)):
        for i in range(1, n + 1):
            t[f"{prefix}{i}"] = pool[i % len(pool)]
    return t


def resolve(value, tok):
    return re.sub(r"\{(\w+)\}", lambda m: tok.get(m.group(1), m.group(0)), value)


def synthesize(dtype, key, idx):
    """Records that are pure functions of their key (no fetched data)."""
    if dtype == "LocalSingleClipAudio":
        return f"<LocalSingleClipAudio><value>{key}</value></LocalSingleClipAudio>"
    if dtype == "LocalTextLabel":
        return f"<LocalTextLabel><value>{key}</value></LocalTextLabel>"
    if dtype == "LocalMapView":
        m = re.match(r"([WE][\d.]+)-([NS][\d.]+)-(\d+)-?(.*)$", key)
        if m:
            return (f"<LocalMapView><longitude>{m[1]}</longitude><latitude>{m[2]}</latitude>"
                    f"<distance>{m[3]}</distance><cmr>{m[4]}</cmr></LocalMapView>")
    if dtype == "LocalMapLayout":
        return "<LocalMapLayout><maxLabels>12</maxLabels></LocalMapLayout>"
    return None


def config_items(cfg_root):
    """ConfigItem key -> value over every ConfigDef, last wins, plus inline
    ConfigRecords (records a product carries in its own template)."""
    items = {ci.get("key"): ci.get("value") for ci in cfg_root.iter("ConfigItem")}
    records = {}
    for cr in cfg_root.iter("ConfigRecord"):
        for child in cr:
            records[cr.get("key")] = ET.tostring(child, encoding="unicode")
    return items, records


def build_refs(product, tok, idx, gaps):
    scene_dir = os.path.join(UNIT_SCENES, product["scene"])
    refs_xml = scene_dir + "_SceneRefs.xml"
    group = product["scene"].split("\\")[-2]
    cfg_xml = os.path.join(GROUP_ROOT, group, product["name"] + "_DfltCfg.xml")
    items, records = config_items(ET.parse(cfg_xml).getroot())
    out = []
    if not os.path.exists(refs_xml):
        return out
    for ref in ET.parse(refs_xml).getroot().iter("Ref"):
        dtype = ref.get("dataType")
        raw = items.get((ref.get("key") or "").strip("{}"))
        if raw is None:
            gaps.append((product["name"], ref.get("desc"), dtype, "no config value"))
            continue
        key = resolve(raw, tok)
        body = idx.get((dtype, key)) or records.get(key)
        if body is None and dtype == "LocalDaypartCompositeFcst":
            # The i2 keeps a daypart composite forecast (fields plus its audio
            # section) under the ...Audio record type, while the scene's data
            # object declares the plain type; re-tag the root so the document
            # ref carries the element name the data object expects.
            body = idx.get(("LocalDaypartCompositeFcstAudio", key))
            if body is not None:
                el = ET.fromstring(body.strip())
                el.tag = dtype
                body = ET.tostring(el, encoding="unicode")
        if body is None:
            body = synthesize(dtype, key, idx)
        if body is None and dtype in ("LocalDailyFcst", "LocalHourlyFcst"):
            # nearest available key for the same location prefix (day/hour outside the saved window)
            prefix = key.rsplit("-FcstIconMapping", 1)[0].rsplit("-", 1)[0]
            cands = sorted(k for t, k in idx if t == dtype and k.startswith(prefix.split("-")[0]))
            if cands:
                body, key = idx[(dtype, cands[-1] if key > cands[-1] else cands[0])], key
        if body is None:
            gaps.append((product["name"], ref.get("desc"), dtype, f"no record for {key}"))
            continue
        out.append((ref.get("name"), dtype, key, body))
    return out


def build_document(products, idx, out_dir):
    tok = tokens()
    gaps = []
    total = sum(p["duration"] for p in products)
    root = ET.Element("RenderControl")
    lp = ET.SubElement(root, "LoadPlaylist", id=PLAYLIST_ID, totalDuration=str(total))
    pp = ET.SubElement(lp, "PlaylistParameters")
    for k, v in (("PresentationId", PLAYLIST_ID), ("Flavor", "domestic/Azul"), ("Duration", str(total)),
                 ("Iteration", "0"), ("ReloadAndRepeat", "False")):
        ET.SubElement(pp, k).text = v

    def window(wid, scenes):
        w = ET.SubElement(lp, "Window", id=str(wid), transition="")
        sc = ET.SubElement(w, "Scenes")
        seq = ET.SubElement(w, "SceneSequence")
        for i, (path, dur, prod) in enumerate(scenes, 1):
            s = ET.SubElement(sc, "Scene", id=str(i), path=path, name="", displayBucket="", displayIcon="",
                              hideInTransition="False")
            r = ET.SubElement(s, "Refs")
            for name, dtype, key, body in (build_refs(prod, tok, idx, gaps) if prod else []):
                re_ = ET.SubElement(r, "Ref", name=name, type=dtype, resolvedKey=key)
                re_.append(ET.fromstring(body if body.lstrip().startswith("<") else f"<{dtype}>{body}</{dtype}>"))
            ET.SubElement(seq, "SceneRef", sceneId=str(i), duration=str(dur))

    windows = []
    for w in theme_windows():
        if w["group"] == "Main":
            chosen = [(p["scene"], p["duration"], p) for p in products]
        else:
            group_products, _ = plan(idx, w["group"])
            if not group_products:
                continue
            p = group_products[0]
            # A theme window is a scene slot; the product holds it for the whole
            # playlist (the theme's repeat flag on window 6 means the same group
            # keeps the slot, so one full-length scene is the equivalent here).
            chosen = [(p["scene"], total, p)]
        windows.append({"id": w["id"], "group": w["group"], "repeat": w["repeat"],
                        "scenes": [(c[0], c[1], c[2]["name"]) for c in chosen]})
        window(w["id"], chosen)
    ET.SubElement(root, "RunPlaylist", id=PLAYLIST_ID, startTime="2017-01-02T17:05:00")
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, "presentation-azuli2hd.xml")
    ET.ElementTree(root).write(path, encoding="utf-8")
    return path, total, gaps, windows


# ---------------------------------------------------------------------------
# 3. virtual transport
class Host:
    def __init__(self, exe, pool, out, base_ms, extra):
        os.makedirs(out, exist_ok=True)
        self.video = os.path.join(out, "azul-hd-program-video.mp4")
        self.audio = os.path.join(out, "azul-hd-program-audio.wav")
        cmd = [exe, "program-host", pool, "--video", str(WIDTH), str(HEIGHT), ASPECT, KEY_MODE,
               "--base-epoch-ms", str(base_ms), "--out-video", self.video, "--out-audio", self.audio,
               "--ffmpeg", FFMPEG] + extra
        self.err = open(os.path.join(out, "program-host.log"), "wb")
        env = dict(os.environ, TZ="MST7")  # Pecos, NM (the saved data snapshot's location), no DST in January
        if os.path.isdir(GCC_BIN) and not env["PATH"].lower().startswith(GCC_BIN.lower()):
            env["PATH"] = GCC_BIN + os.pathsep + env["PATH"]
        self.p = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self.err, env=env)
        self.replies = b""
        self.datagrams = []
        self.virtual_us = 0

    def _roundtrip(self, request):
        self.p.stdin.write(request)
        self.p.stdin.flush()
        head = self.p.stdout.readline().decode().split()
        if not head or head[0] != "OK":
            raise RuntimeError("program-host died: " + repr(head))
        self.virtual_us = int(head[1])
        rl, dl = int(head[2]), int(head[3])
        replies = self.p.stdout.read(rl) if rl else b""
        dgrams = self.p.stdout.read(dl) if dl else b""
        return replies, dgrams

    def _absorb(self, replies, dgrams):
        self.replies += replies
        for part in dgrams.split(b"\0"):
            if part:
                self.datagrams.append(part + b"\0")

    def send(self, data):
        self._absorb(*self._roundtrip(b"S %d\n" % len(data) + data))

    def advance(self, us):
        self._absorb(*self._roundtrip(b"A %d\n" % int(us)))

    def record(self, on):
        self._absorb(*self._roundtrip(b"R %d\n" % (1 if on else 0)))

    def quit(self):
        self.p.stdin.write(b"Q\n")
        self.p.stdin.flush()
        self.p.stdout.readline()
        self.p.wait(timeout=600)


FIELD_US = 1e6 * 1001 / 60000


class VClock:
    def __init__(self, host, base_ms):
        self.host, self.base = host, base_ms / 1000.0

    def time(self):
        return self.base + self.host.virtual_us / 1e6

    def sleep(self, seconds):
        if seconds > 0:
            self.host.advance(seconds * 1e6)


class VSock:
    def __init__(self, host):
        self.host = host
        self.timeout = 12.0

    def settimeout(self, t):
        self.timeout = t

    def sendall(self, data):
        self.host.send(data)

    def recv(self, n):
        waited = 0.0
        while not self.host.replies:
            if waited > self.timeout:
                raise socket.timeout("virtual receive timeout")
            self.host.advance(FIELD_US)
            waited += FIELD_US / 1e6
        chunk, self.host.replies = self.host.replies[:n], self.host.replies[n:]
        return chunk


class VUdp:
    def __init__(self, host):
        self.host = host
        self.timeout = 12.0

    def settimeout(self, t):
        self.timeout = t

    def recv(self, n):
        waited = 0.0
        while not self.host.datagrams:
            if waited > self.timeout:
                raise socket.timeout("virtual udp timeout")
            self.host.advance(FIELD_US)
            waited += FIELD_US / 1e6
        return self.host.datagrams.pop(0)


def load_controller():
    spec = importlib.util.spec_from_file_location("i2ctl", os.path.join(HERE, "i2_rendercontrol_replay.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def patch_controller(mod, host, clock, pool, out):
    mod.time = clock
    # The HD unit's I2AppConfig.xml has <TwcPlatform>I2HD</TwcPlatform> and no
    # sdEnabled attribute (the SD unit sets sdEnabled="true"), so the required
    # startup scene is I2RequiredScene, which is what this pool carries.
    mod.SD_ENABLED = False

    def connect(self):
        mod.log("ctl-log", "Connecting to Viz|Engine (virtual transport)")
        self.sock, self.udp = VSock(host), VUdp(host)
        self.send_reset()
        self.init_engine()
    mod.VizConnection.connect = connect

    def load_scene_files(self):
        # Same as VizScene._load_scene_files but never copies the scene into the pool's
        # _runtime folder (the pool is read-only reference data): the scene loads in place.
        if self.run_time_name is None:
            root = os.path.join(mod.ARGS.pool, "scene")
            self.layout_file = os.path.join(root, self.path + "_SceneLayout.xml")
            self.run_time_name = os.path.join(root, self.path + ".peak")
            self.viz_path = "SCENE*" + self.path.replace("\\", "/")
            self.viz_short_name = self.viz_path.rsplit("/", 1)[-1]
            self._load_scene_layout()
            for r in self.refs:
                r.viz_scene_path = self.viz_path
        mod.VC.send_background_load(self.viz_path)
    mod.VizScene._load_scene_files = load_scene_files
    mod.ARGS = argparse.Namespace(pool=pool, twc_root=TWC_ROOT, out=out, udp_port=7100,
                                  keep_going=True, lead=2.0, host="virtual", port=0, playlist=PLAYLIST_ID,
                                  snap=[], run_seconds=None, no_unload=False, docs=out)
    mod.TRANSCRIPT = open(os.path.join(out, "controller-transcript.jsonl"), "w", encoding="utf-8")


def run(args):
    idx = load_record_index()
    products, unknown = plan(idx, "Main")
    if args.limit:
        products = products[:args.limit]  # smoke-test shortcut, not part of the deliverable
    out = os.path.abspath(args.out)
    doc, total, gaps, windows = build_document(products, idx, os.path.join(out, "doc"))
    summary = {"scenario": {"local": str(SCENARIO["local"]), "location": SCENARIO["location"],
                            "records": RECORD_DOCS_ROOT},
               "unit": {"twc": TWC_ROOT, "pool": POOL, "theme": THEME},
               "windows": windows,
               "products": [{k: p[k] for k in ("name", "order", "priority", "duration")} for p in products],
               "total_frames_30": total, "total_seconds": round(total / FRAME_RATE, 2),
               "unevaluated_functions": unknown, "data_gaps": gaps}
    json.dump(summary, open(os.path.join(out, "plan.json"), "w"), indent=2)
    print(f"plan: {len(products)} Main products, {total} frames = {total / FRAME_RATE:.1f}s; data gaps: {len(gaps)}")
    for w in windows:
        for scene, dur, name in w["scenes"]:
            print(f"  win{w['id']} repeat={str(w['repeat']):5s} {name:28s} {dur:5d} f  {scene}")
    if args.plan_only:
        return
    base_ms = scenario_epoch_ms()
    extra = []
    for m in args.maps:
        extra += ["--maps", m]
    if args.datapool_config:
        extra += ["--datapool-config", args.datapool_config]
    extra += ["--samples", str(args.samples)]
    # The unit stores clip paths under its own installs; map them onto the local mounts.
    extra += ["--path-alias", r"C:\Program Files\vizrt\viz\data=" + POOL]
    extra += ["--path-alias", r"C:\Program Files\TWC\i2=" + TWC_ROOT]
    host = Host(args.exe, POOL, out, base_ms, extra)
    clock = VClock(host, base_ms)
    mod = load_controller()
    patch_controller(mod, host, clock, POOL, out)
    root = ET.parse(doc).getroot()
    load_el = root.find("LoadPlaylist")
    mod.VC = mod.VizConnection("virtual", 0)
    mod.VC.connect()
    playlist = mod.PLM.load_playlist(load_el)
    start = mod.render_time().add_frames(int(2.0 * 29.97))
    mod.PLM.run_playlist(PLAYLIST_ID, start)
    obs = [{"when": start.ms - 500, "done": False, "fn": lambda: host.record(True)},
           {"when": start.ms + int(total / 29.97 * 1000) + 1500, "done": False, "fn": lambda: host.record(False)}]
    end_ms = start.ms + int(total / 29.97 * 1000) + 3000
    mod.SCHED.run_until(end_ms, obs)
    errors = [(c, a) for c, a in mod.VC.answers if "ERROR" in a]
    host.quit()
    final = os.path.join(out, "azul-hd-playlist.mp4")
    subprocess.check_call([FFMPEG, "-y", "-loglevel", "error", "-i", host.video]
                          + (["-i", host.audio, "-c:a", "aac", "-b:a", "192k", "-shortest"]
                             if os.path.exists(host.audio) else []) + ["-c:v", "copy", "-movflags", "+faststart", final])
    summary.update({"video": final, "commands": len(mod.VC.answers), "error_answers": len(errors),
                    "controller_errors": mod.CTL_ERRORS, "has_audio": os.path.exists(host.audio)})
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=2)
    print(json.dumps({k: summary[k] for k in ("video", "commands", "error_answers", "has_audio")}, indent=2))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(REPO, "renders", "azul-hd-playlist"))
    ap.add_argument("--exe", default=os.path.join(REPO, "build", "videlicet.exe"))
    ap.add_argument("--maps", action="append", default=[MAPS])
    ap.add_argument("--datapool-config", default=DATAPOOL_CONFIG)
    ap.add_argument("--samples", type=int, default=8)
    ap.add_argument("--limit", type=int, default=0, help="smoke test: first N Main products only")
    ap.add_argument("--plan-only", action="store_true")
    run(ap.parse_args())
