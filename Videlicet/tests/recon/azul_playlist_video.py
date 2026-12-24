"""Full Azul playlist video (SD i2Jr or HD i2HD/i2xD), deterministic and offline.

Pipeline (docs/AZUL_I2JR_PLAYLIST.md, docs/AZUL_HD_PLAYLIST.md):
  1. plan     - evaluate the unit's Azul product rules (Managed\\Products, the unit's Azul
                theme) for a scenario time/data set, then fit every theme window to the
                requested duration exactly as the i2 DynamicPlaylistEngine does (priority-
                ordered seeding with mutual exclusions, repeat seeding for repeat windows,
                Remove/AddTimeToPlaylist fitting inside each product's min/max/step, final
                order by iteration/displayOrder/name; durations in 1/30 s frames).
  2. document - synthesize a RenderControl LoadPlaylist document with one window per theme
                window; scene Refs resolved from each scene's _SceneRefs.xml + the product
                _DfltCfg.xml templates, filled with REAL records saved by an i2 controller
                (Volatile\\RenderControlDocs, Jan 2017, Pecos NM et al.).
  3. run      - drive `videlicet program-host` (the engine on a virtual clock) with the
                unmodified i2 RenderController port (i2_rendercontrol_replay.py), whose
                wall clock, socket and UDP are replaced by a virtual transport.
  4. mux      - ffmpeg: program video + mixed engine audio -> MP4.

Drive letters are NOT stable between sessions: pass --unit-root and the script confirms the
unit by CONTENT (VIZ.cfg output_system, scene dirs, theme and Azul scenes) before doing
anything, and refuses to run if the content does not match --expect.

All source drives are read-only. The script checks that the unit pool is byte-for-byte
unchanged (file count, bytes, newest mtime) before and after the run. Output goes under --out.
"""
import argparse
import datetime as dt
import glob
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
sys.path.insert(0, HERE)
import narration_records  # noqa: E402
FFMPEG = os.environ.get("FFMPEG") or r"C:\Users\Susie Jones\AppData\Local\Microsoft\WinGet\Packages\Gyan.FFmpeg_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.1-full_build\bin\ffmpeg.exe"


class _Cfg:
    """Filled in by configure(): everything that used to be a hard-coded drive letter."""
    managed = unit_scenes = pool = viz_root = twc_root = None
    group = None          # scene/product folder: "domestic" (HD) or "domesticSD"
    theme = None          # theme file stem, e.g. "Azul" or "Azul I2 JR"
    theme_windows = None  # [(id, repeat, product group)]
    width, height, aspect = 720, 480, "1.333333"
    maps = ()             # CWM maps folders (--maps), for the CMRDefs FileName / DefaultFileName choice
    narrator = None       # narration_records.Narrator: rebuilds vocalClipN fields (docs/NARRATION_EVIDENCE.md)


CFG = _Cfg()


def _first_existing(*paths):
    for p in paths:
        if os.path.isdir(p):
            return p
    return None


def detect_unit(unit_root, expect, theme):
    """Identify an i2 unit by content (read-only, shallow) and verify it is what was asked for."""
    root = unit_root if unit_root.endswith(("\\", "/")) else unit_root + "\\"
    viz = _first_existing(root + r"Program Files (x86)\vizrt\viz", root + r"Program Files\vizrt\viz")
    twc = _first_existing(root + r"Program Files (x86)\TWC\i2", root + r"Program Files\TWC\I2",
                          root + r"Program Files (x86)\TWC\I2", root + r"Program Files\TWC\i2")
    if not viz or not twc:
        sys.exit(f"{unit_root}: no vizrt\\viz / TWC\\i2 install found")
    cfg_path = os.path.join(viz, "VIZ.cfg")
    output = ""
    for line in open(cfg_path, encoding="utf-8", errors="ignore"):
        if line.startswith("output_system"):
            output = line.split("=", 1)[1].strip()
            break
    is_hd = "1080" in output or "720P" in output.upper()
    is_sd = output.startswith("USER_DEFINED 720 480") or "NTSC" in output.upper()
    if expect == "hd" and not is_hd or expect == "sd" and not is_sd:
        sys.exit(f"{unit_root}: VIZ.cfg output_system '{output}' does not match --expect {expect}; refusing to run")
    scene_root = os.path.join(viz, "data", "scene")
    group = next((g for g in (("domestic",) if expect == "hd" else ("domesticSD",))
                  if os.path.isdir(os.path.join(scene_root, g, "Azul"))), None)
    if group is None:
        sys.exit(f"{unit_root}: no Azul scene folder for a {expect.upper()} unit under {scene_root}")
    theme_file = os.path.join(twc, "Managed", "Themes", group, theme + ".xml")
    if not os.path.exists(theme_file):
        sys.exit(f"{unit_root}: theme '{theme}' not found at {theme_file}")
    images = sum(len(f) for _, _, f in os.walk(os.path.join(viz, "data", "image")))
    print(f"unit {unit_root}: output_system={output} group={group} viz={viz}\n"
          f"  twc={twc} theme={theme} images={images}")
    windows = [(int(w.get("id")), (w.get("repeat") or "false").lower() == "true", w.findtext("ProdGroup").strip())
               for w in ET.parse(theme_file).getroot().iter("Window")]
    return viz, twc, group, windows, output, images


def tree_snapshot(path):
    """(files, bytes, newest mtime, per-top-level file counts) of a directory tree, never following links."""
    files = total = 0
    newest = 0.0
    tops = {}
    stack = [(path, None)]
    while stack:
        cur, top = stack.pop()
        try:
            it = os.scandir(cur)
        except OSError:
            continue
        with it:
            for e in it:
                t = top or e.name
                if e.is_symlink():
                    continue
                if e.is_dir(follow_symlinks=False):
                    stack.append((e.path, t))
                else:
                    st = e.stat(follow_symlinks=False)
                    files += 1
                    total += st.st_size
                    newest = max(newest, st.st_mtime)
                    tops[t] = tops.get(t, 0) + 1
    return {"files": files, "bytes": total, "newest_mtime": newest, "tops": tops}
FRAME_RATE = 30.0  # PlaylistProps durations and SceneRef durations are in 1/30 s (PlaylistBuilder.cs:363)

# ---------------------------------------------------------------------------
# Scenario: what the i2Jr would know "now". The saved data snapshot is Pecos NM,
# procTm 2017-01-02 17:51 UTC (10:51 local); the playlist is evaluated at 10:05
# local (minute in [1,12], where the 36hr animated product rotates in).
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
# The data snapshot the scenario models (procTm of the saved Pecos NM records): the DAL answers a query with what it
# held at that moment. The saved documents were captured over days; "latest document wins" would pick the next-day
# captures, in which the day-part fields of 2017-01-02 are already blank (LocalDailyFcst tempHigh -> DataText "NO DATA").
SNAPSHOT_UTC = dt.datetime(2017, 1, 2, 17, 51, tzinfo=dt.timezone.utc)
RECORD_POLICY = "nearest-capture-v1"


def build_record_index(doc_dirs, cache_path):
    """(type, resolvedKey) -> record xml, from saved RenderControl documents (read-only). For a key held by several
    documents the capture (file mtime) nearest to SNAPSHOT_UTC wins; ties go to the later document / later directory."""
    sig = [(d, len(glob.glob(os.path.join(d, "presentation-*.xml")))) for d in doc_dirs] + [RECORD_POLICY, SNAPSHOT_UTC.isoformat()]
    if os.path.exists(cache_path):
        cached = pickle.load(open(cache_path, "rb"))
        if cached.get("sig") == sig:
            return cached["idx"]
    snapshot = SNAPSHOT_UTC.timestamp()
    idx, best = {}, {}
    for d in doc_dirs:
        docs = sorted(glob.glob(os.path.join(d, "presentation-*.xml")), key=os.path.getmtime)
        for f in docs:
            distance = abs(os.path.getmtime(f) - snapshot)
            t = open(f, encoding="utf-8", errors="ignore").read()
            for m in re.finditer(r'<Ref name="([^"]*)" type="(\w+)"(?: resolvedKey="([^"]*)")?[^>]*>(.*?)</Ref>', t, re.S):
                _, ty, key, body = m.groups()
                if key is not None and ((ty, key) not in best or distance <= best[(ty, key)]):
                    best[(ty, key)] = distance
                    idx[(ty, key)] = body.strip()
    os.makedirs(os.path.dirname(cache_path), exist_ok=True)
    pickle.dump({"sig": sig, "idx": idx}, open(cache_path, "wb"))
    return idx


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
            if n == "equal":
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


class PlaylistError(Exception):
    pass


def _name_key(p):
    return (p["name"].lower(), p["name"])  # .NET string.Compare is culture-aware, case-insensitive first


def prio_key(p):   # DynamicPlaylistEngine.PriorityComparer (all buckets equal: no display buckets in the theme)
    return (-p["iteration"], p["priority"], p["order"]) + _name_key(p)


def final_key(p):  # FinalPlaylistOrderComparer
    return (p["iteration"], p["order"]) + _name_key(p)


def available_products(idx, group, skipped=None):
    """GetAvailableProducts: products whose scene files all exist and whose first true rule is
    active with min <= max, sorted by the priority comparer."""
    rules = Rules(idx)
    root = os.path.join(CFG.managed, "Products", CFG.group, "Azul", group)
    products = []
    for fn in sorted(os.listdir(root)):
        if fn.endswith("_DfltCfg.xml") or not fn.endswith(".xml"):
            continue
        tr = ET.parse(os.path.join(root, fn)).getroot()
        scene = tr.findtext("ScenePath")
        base = os.path.join(CFG.unit_scenes, scene)
        if not all(os.path.exists(base + s) for s in (".peak", "_SceneLayout.xml", "_SceneRefs.xml")):
            if skipped is not None:
                skipped.append((fn[:-4], "missing viz files"))
            continue
        stem = os.path.join(root, fn[:-4])
        if not (os.path.exists(stem + "_DfltCfg.xml") or os.path.exists(stem + "_Cfg.xml")):
            if skipped is not None:
                skipped.append((fn[:-4], "no default config"))   # ProductConfig.LoadConfig: "no default config found"
            continue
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
        geti = lambda k: int(chosen.get(k) or 0)   # XmlSerializer: a missing attribute is 0
        if geti("min") > geti("max"):
            if skipped is not None:
                skipped.append((fn[:-4], "min > max"))
            continue
        products.append({"name": fn[:-4], "dir": root, "scene": scene, "priority": geti("priority"), "order": geti("displayOrder"),
                         "duration": geti("duration"), "min": geti("min"), "max": geti("max"), "step": geti("step"),
                         "repeat_start": geti("repeatStart"), "repeat_interval": geti("repeatInterval"),
                         "excl": [x.strip() for x in (chosen.get("exclusiveProducts") or "").split(",")],
                         "iteration": 0})
    products.sort(key=prio_key)
    for i, p in enumerate(products, 1):
        p["id"] = i   # Product.Config.ID: position in the priority-sorted list
    return products, sorted(rules.unknown)


def _compatible(cur, p):
    return all(q["name"] not in p["excl"] and p["name"] not in q["excl"] for q in cur)


def _seed(avail, duration):
    """SeedProductList"""
    cur, num = [], 0
    for p in avail:
        if _compatible(cur, p):
            q = dict(p, iteration=0, dur=p["duration"])
            num += q["dur"]
            cur.append(q)
            if num >= duration:
                break
    return cur, num


def _seed_repeating(avail, duration):
    """SeedProductListWithRepeatingProducts (ReloadAndRepeat = false)"""
    cur, num1, idle, iteration = [], 0, 0, 0
    while True:
        before = num1
        for p in avail:
            if not _compatible(cur, p):
                continue
            ri, rs = p["repeat_interval"], p["repeat_start"]
            if ri == 0:
                if iteration != rs:
                    continue
            elif iteration < rs or (iteration != rs and (iteration - rs) % ri != 0):
                continue
            q = dict(p, iteration=iteration, dur=p["duration"])
            num1 += q["dur"]
            cur.append(q)
            if num1 >= duration:
                return cur, num1
        if num1 < duration:
            if before != num1:
                idle = 0
            else:
                idle += 1
                if idle >= 5:
                    break
            iteration += 1
        else:
            break
    return cur, num1


def _reset(cur):
    for c in cur:
        c["dur"] = c["duration"]
    return sum(c["dur"] for c in cur)


def _remove_time(duration, total, cur, use_step):
    n = 1
    for c in reversed(cur):
        if use_step:
            n = c["step"]
        if c["dur"] - n >= c["min"] and n > 0 and total - n >= duration:
            k = min((total - duration) // n, (c["dur"] - c["min"]) // n)
            c["dur"] -= n * k
            total -= n * k
        if total == duration:
            break
    return total


def _add_time(duration, total, cur, use_step):
    n = 1
    for c in cur:
        if use_step:
            n = c["step"]
        if c["dur"] + n <= c["max"] and n > 0 and total + n <= duration:
            k = min((duration - total) // n, (c["max"] - c["dur"]) // n)
            c["dur"] += n * k
            total += n * k
        if total == duration:
            break
    return total


def fit_window(avail, duration, repeat):
    """GeneratePlaylist: seed, fit to the requested duration exactly, order for display."""
    cur, total = (_seed_repeating if repeat else _seed)(avail, duration)
    if total > duration:
        total = _remove_time(duration, total, cur, True)
        if total != duration:
            total = _remove_time(duration, _reset(cur), cur, False)
    elif total < duration:
        cur.sort(key=prio_key)
        total = _add_time(duration, total, cur, True)
        if total != duration:
            total = _add_time(duration, _reset(cur), cur, False)
    if total != duration:
        raise PlaylistError(f"unable to build playlist at requested duration ({total} != {duration})")
    cur.sort(key=final_key)
    return cur


def natural_duration(avail):
    """Length of the unconstrained playlist: every compatible product, natural durations."""
    return _seed(avail, 10 ** 12)[1]


def plan_windows(idx):
    """Fit every window of the unit's Azul theme to the Main window's natural length.

    A non-repeating window whose products cannot fill that length (e.g. Back, max 3000 frames)
    would get no sequence at all. Instead the target is lowered to that window's ceiling and every
    window is refitted, so all layers share one, shorter duration.
    """
    notes, skipped = [], []
    avail = {}
    unknown = set()
    for wid, repeat, grp in CFG.theme_windows:
        folder = grp.replace("/", "\\").split("\\")[-1]
        avail[wid], unk = available_products(idx, folder, skipped)
        unknown.update(unk)
    main = next((w for w in CFG.theme_windows if w[2].replace("/", "\\").endswith("\\Main")), CFG.theme_windows[0])
    total = natural_duration(avail[main[0]])
    for _attempt in range(len(CFG.theme_windows)):
        windows = []
        retry = None
        for wid, repeat, grp in CFG.theme_windows:
            try:
                seq = fit_window(avail[wid], total, repeat)
            except PlaylistError as e:
                ceiling = natural_duration(avail[wid]) if not repeat else total
                if 0 < ceiling < total:
                    notes.append(f"window {wid} ({grp}): {e}; refitting every window to {ceiling}")
                    retry = ceiling
                    break
                notes.append(f"window {wid} ({grp}): {e}")
                seq = []
            windows.append({"id": wid, "repeat": repeat, "group": grp, "seq": seq})
        if retry is None:
            break
        total = retry
    return windows, total, notes, skipped, sorted(unknown)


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
            # City 1 is the primary location (the saved RegionalRadar / LocalRadar documents list it first, then the
            # neighbours); slots past the known cities repeat and are skipped by build_refs.
            t[f"{prefix}{i}"] = pool[(i - 1) % len(pool)] if prefix.endswith("City") else pool[i % len(pool)]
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


_CMR_DEFS = []


def map_key(subtype, key):
    """DynamicPlaylistEngine.LoadSceneRefs: a LocalMapView key gets "-<CMRDef.FileName>" for the CMRDef of the
    ref's subType whose box holds the view's centre; GeoImageTable.CheckForCMRDefFileName falls back to
    DefaultFileName when FileName is not in the maps folder."""
    if not _CMR_DEFS:
        path = os.path.join(CFG.managed, "Config", "CMRDefs.xml")
        for d in ET.parse(path).getroot().iter("CMRDef"):
            _CMR_DEFS.append({"type": d.get("type"), "box": [float(d.findtext(k)) for k in
                              ("LowerLeftLong", "LowerLeftLat", "UpperRightLong", "UpperRightLat")],
                              "file": d.findtext("FileName"), "default": d.findtext("DefaultFileName")})
    m = re.match(r"([WE])([\d.]+)-([NS])([\d.]+)", key)
    if not m:
        return key
    lon = float(m[2]) * (-1 if m[1] == "W" else 1)
    lat = float(m[4]) * (-1 if m[3] == "S" else 1)
    for d in _CMR_DEFS:
        x0, y0, x1, y1 = d["box"]
        if d["type"] == subtype and x0 <= lon <= x1 and y0 <= lat <= y1:
            name = d["file"]
            if d["default"] and not any(os.path.exists(os.path.join(m_, name)) for m_ in CFG.maps) \
                    and any(os.path.exists(os.path.join(m_, d["default"])) for m_ in CFG.maps):
                name = d["default"]
            return key + "-" + name
    return key


def config_records(cfg_xml):
    """ConfigRecords of a product config: key -> serialized record element (served instead of fetched data)."""
    out = {}
    for rec in ET.parse(cfg_xml).getroot().iter("ConfigRecord"):
        kids = list(rec)
        if kids:
            out[rec.get("key")] = ET.tostring(kids[0], encoding="unicode")
    return out


def build_refs(product, tok, idx, gaps):
    scene_dir = os.path.join(CFG.unit_scenes, product["scene"])
    refs_xml = scene_dir + "_SceneRefs.xml"
    prod_root = product.get("dir") or os.path.join(CFG.managed, "Products", CFG.group, "Azul",
                                                   product["scene"].split("\\", 3)[-2])
    cfg_xml = os.path.join(prod_root, product["name"] + "_DfltCfg.xml")
    items = {ci.get("key"): ci.get("value") for ci in ET.parse(cfg_xml).getroot().iter("ConfigItem")}
    recs = config_records(cfg_xml)
    out = []
    if not os.path.exists(refs_xml):
        return out
    for ref in ET.parse(refs_xml).getroot().iter("Ref"):
        dtype = ref.get("dataType")
        template = ref.get("template")
        if template:
            # DynamicPlaylistEngine.LoadData: an array ref (maxItems="-1") becomes one ref per config item
            # <key>_0, <key>_1, ... under the same ref name, each carrying the template attribute.
            base, n, seen = (ref.get("key") or "").strip("{}"), 0, set()
            while f"{base}_{n}" in items:
                key = resolve(items[f"{base}_{n}"], tok)
                n += 1
                # NOT engine behaviour: DynamicPlaylistEngine.LoadData emits one ref per config slot. The scenario knows
                # 4 cities for 8 token slots and tokens() fills the rest cyclically; the real DAL resolves 8 distinct
                # cities, so repeats are skipped here (two copies of one city would be laid out as two labels).
                if key in seen:
                    continue
                seen.add(key)
                body = recs.get(key) or idx.get((dtype, key))
                if body is None:
                    gaps.append((product["name"], ref.get("desc"), dtype, f"no record for array item {key}"))
                    continue
                out.append((ref.get("name"), dtype, key, body, template))
            if not n:
                gaps.append((product["name"], ref.get("desc"), dtype, "no array items in config"))
            continue
        raw = items.get((ref.get("key") or "").strip("{}"))
        if raw is None:
            gaps.append((product["name"], ref.get("desc"), dtype, "no config value"))
            continue
        key = resolve(raw, tok)
        if dtype == "LocalMapView":
            key = map_key(ref.get("subType"), key)
        body = recs.get(key) or idx.get((dtype, key))
        if body is None and dtype == "LocalDaypartCompositeFcst":
            body = idx.get(("LocalDaypartCompositeFcstAudio", key))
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
        out.append((ref.get("name"), dtype, key, body, None))
    return out


PRESENTATION_ID = "azulplaylist0001"


def build_document(windows, total, idx, out_dir, flavor):
    tok = tokens()
    gaps = []
    root = ET.Element("RenderControl")
    lp = ET.SubElement(root, "LoadPlaylist", id=PRESENTATION_ID, totalDuration=str(total))
    pp = ET.SubElement(lp, "PlaylistParameters")
    for k, v in (("PresentationId", PRESENTATION_ID), ("Flavor", flavor), ("Duration", str(total)),
                 ("Iteration", "0"), ("ReloadAndRepeat", "False")):
        ET.SubElement(pp, k).text = v
    for win in windows:
        if not win["seq"]:
            continue
        w = ET.SubElement(lp, "Window", id=str(win["id"]), transition="")
        sc = ET.SubElement(w, "Scenes")
        seq = ET.SubElement(w, "SceneSequence")
        for n, prod in enumerate(win["seq"], 1):
            # One Scene per sequence item with its own id, as the saved documents have it: the controller
            # throws a NullReferenceException (VizScene copy constructor) for a sceneId used twice in a window.
            s = ET.SubElement(sc, "Scene", id=str(n), path=prod["scene"], name="", displayBucket="",
                              displayIcon="", hideInTransition="False")
            r = ET.SubElement(s, "Refs")
            for name, dtype, key, body, template in build_refs(prod, tok, idx, gaps):
                if CFG.narrator is not None:
                    body = CFG.narrator.apply(dtype, body)
                re_ = ET.SubElement(r, "Ref", name=name, type=dtype, resolvedKey=key)
                if template:
                    re_.set("template", template)
                rec = ET.fromstring(body if body.lstrip().startswith("<") else f"<{dtype}>{body}</{dtype}>")
                rec.tag = dtype   # a composite forecast is saved as ...Audio; the port reads the child named after the ref type
                re_.append(rec)
            ET.SubElement(seq, "SceneRef", sceneId=str(n), duration=str(prod["dur"]))
    ET.SubElement(root, "RunPlaylist", id=PRESENTATION_ID, startTime="2017-01-02T17:05:00")
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, "presentation-azul.xml")
    ET.ElementTree(root).write(path, encoding="utf-8")
    return path, gaps


# ---------------------------------------------------------------------------
# 3. virtual transport
class Host:
    def __init__(self, exe, pool, out, base_ms, extra):
        os.makedirs(out, exist_ok=True)
        self.video = os.path.join(out, "azul-program-video.mp4")
        self.audio = os.path.join(out, "azul-program-audio.wav")
        cmd = [exe, "program-host", pool, "--video", str(CFG.width), str(CFG.height), CFG.aspect, "0",
               "--base-epoch-ms", str(base_ms), "--out-video", self.video, "--out-audio", self.audio,
               "--ffmpeg", FFMPEG] + extra
        self.err = open(os.path.join(out, "program-host.log"), "wb")
        env = dict(os.environ, TZ="MST7")  # Pecos, NM (the saved data snapshot's location), no DST in January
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
    mod.ARGS = argparse.Namespace(pool=pool, twc_root=CFG.twc_root, out=out, udp_port=7100,
                                  keep_going=True, lead=2.0, host="virtual", port=0, playlist=PRESENTATION_ID,
                                  snap=[], run_seconds=None, no_unload=False, docs=out)
    mod.TRANSCRIPT = open(os.path.join(out, "controller-transcript.jsonl"), "w", encoding="utf-8")


def discover_doc_dirs(unit_root=None):
    """Saved RenderControl document folders (shallow probes, read-only).

    Drive letters are not stable and one of them can be a unit that must never be read (the fan-built SD
    unit), so this probes only the unit root given on the command line plus letters the user lists in
    VIDELICET_UNIT_LETTERS (e.g. "DL"). It never scans letters on its own.
    """
    found = []
    roots = [unit_root.rstrip("\\/")[:2]] if unit_root else []
    roots += [c + ":" for c in os.environ.get("VIDELICET_UNIT_LETTERS", "").upper() if c.isalpha()]
    for letter in dict.fromkeys(r[0] for r in roots if r):
        for rel in (r"Program Files (x86)\TWC\i2\Volatile\RenderControlDocs", r"Program Files\TWC\I2\Volatile\RenderControlDocs"):
            d = f"{letter}:\\{rel}"
            if os.path.isdir(d):
                n = len(glob.glob(os.path.join(d, "presentation-*.xml")))
                if n:
                    found.append((n, d))
                break
    return [d for n, d in sorted(found)]   # richest last: it wins key collisions


def configure(args):
    expect = args.expect or ("hd" if (args.width or 0) >= 1280 else "sd")
    theme = args.theme or ("Azul" if expect == "hd" else "Azul I2 JR")
    viz, twc, group, windows, output, images = detect_unit(args.unit_root, expect, theme)
    CFG.viz_root, CFG.twc_root, CFG.group, CFG.theme, CFG.theme_windows = viz, twc, group, theme, windows
    CFG.managed = os.path.join(twc, "Managed")
    CFG.pool = args.pool or os.path.join(viz, "data")
    CFG.unit_scenes = os.path.join(CFG.pool, "scene")
    CFG.maps = list(getattr(args, "maps", None) or [])
    CFG.width = args.width or (1920 if expect == "hd" else 720)
    CFG.height = args.height or (1080 if expect == "hd" else 480)
    CFG.aspect = args.aspect or ("1.777778" if expect == "hd" else "1.333333")
    return expect, output, images


def run(args):
    expect, output, images = configure(args)
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    doc_dirs = args.records_from or discover_doc_dirs(args.unit_root)
    print("record sources:", doc_dirs)
    idx = build_record_index(doc_dirs, os.path.join(out, "record_index.pkl"))
    SCENARIO["have_types"] |= {t for (t, k) in idx if k.startswith(SCENARIO["location"])}
    if not args.no_narration:
        # VocalLocal narration (docs/NARRATION_EVIDENCE.md): the saved records name phrase files that are not on the
        # unit disks, so rebuild them from the unit's AudioConfig and phrase clips with the C++ VocalClipManager port.
        CFG.narrator = narration_records.Narrator(args.exe, CFG.managed, os.path.join(CFG.pool, "audio"), os.path.join(out, "vocal"))
    windows, total, notes, skipped, unknown = plan_windows(idx)
    doc, gaps = build_document(windows, total, idx, os.path.join(out, "doc"), f"{CFG.group}/Azul")
    summary = {"unit_root": args.unit_root, "output_system": output, "theme": CFG.theme, "group": CFG.group,
               "resolution": [CFG.width, CFG.height],
               "scenario": {"local": str(SCENARIO["local"]), "location": SCENARIO["location"]},
               "windows": [{"id": w["id"], "group": w["group"], "repeat": w["repeat"],
                            "items": [{k: p[k] for k in ("name", "id", "iteration", "dur", "priority", "order")} for p in w["seq"]]}
                           for w in windows],
               "total_frames_30": total, "total_seconds": round(total / FRAME_RATE, 2),
               "plan_notes": notes, "skipped_products": skipped, "unevaluated_functions": unknown,
               "record_sources": doc_dirs, "data_gaps": gaps}
    if CFG.narrator is not None:
        summary["narration"] = {"records": CFG.narrator.records, "note": "slots of 12/8/6 s per record; the controller picks the first that fits the scene's audio span"}
        for rec in CFG.narrator.records:
            print("narration %-12s %-58s %s%s" % (rec["kind"], rec["code"], [c["length"] for c in rec["clips"]],
                                                  ("  ERROR " + rec["error"]) if rec["error"] else ""))
    json.dump(summary, open(os.path.join(out, "plan.json"), "w"), indent=2)
    print(f"plan: {total} frames = {total / FRAME_RATE:.1f}s per window; data gaps: {len(gaps)}; notes: {notes}")
    for w in windows:
        print(f" window {w['id']} {w['group']} repeat={w['repeat']}: {len(w['seq'])} items, {sum(p['dur'] for p in w['seq'])} f")
        for p in w["seq"]:
            print(f"    it{p['iteration']} {p['order']:4d} {p['name']:30s} {p['dur']:5d} f  ({p['dur'] / FRAME_RATE:5.1f}s)")
    if skipped:
        print("skipped products:", skipped)
    if unknown:
        print("unevaluated rule functions/fields:", unknown)
    if args.plan_only:
        return
    # Hard pool-safety check: nothing under the unit's pool/Managed may change during the run.
    watch = {"pool": CFG.pool, "managed": CFG.managed}
    before = {k: tree_snapshot(v) for k, v in watch.items()}
    print("pool before:", {k: (v["files"], v["bytes"], v["newest_mtime"]) for k, v in before.items()})
    base_ms = scenario_epoch_ms()
    extra = []
    for m in args.maps:
        extra += ["--maps", m]
    if args.datapool_config:
        extra += ["--datapool-config", args.datapool_config]
    extra += ["--samples", str(args.samples)]
    # The unit stores clip/image paths under its own Viz install; map them onto the pool (reads only).
    for unit_data in (r"C:\Program Files\vizrt\viz\data", r"C:\Program Files (x86)\vizrt\viz\data"):
        extra += ["--path-alias", unit_data + "=" + CFG.pool]
    host = Host(args.exe, CFG.pool, out, base_ms, extra)
    clock = VClock(host, base_ms)
    mod = load_controller()
    mod.SD_ENABLED = expect == "sd"   # Config.sdEnabled: picks I2SDRequiredScene vs I2RequiredScene (HD pools have only the latter)
    patch_controller(mod, host, clock, CFG.pool, out)
    root = ET.parse(doc).getroot()
    load_el = root.find("LoadPlaylist")
    mod.VC = mod.VizConnection("virtual", 0)
    mod.VC.connect()
    playlist = mod.PLM.load_playlist(load_el)
    narration_choices = []
    for w in playlist.windows:
        for sc in w.scenes.values():
            for a in sc.sorted_audio:
                narration_choices.append({"window": w.id, "scene": sc.path, "track": a.track, "start_frame": a.start_frame,
                                          "end_frame": a.end_frame, "clip": a.audio_clip, "frames": a.duration,
                                          "keyed": a.loaded, "mode": a.mode})
    start = mod.render_time().add_frames(int(2.0 * 29.97))
    mod.PLM.run_playlist(PRESENTATION_ID, start)
    obs = [{"when": start.ms - 500, "done": False, "fn": lambda: host.record(True)},
           {"when": start.ms + int(total / 29.97 * 1000) + 1500, "done": False, "fn": lambda: host.record(False)}]
    end_ms = start.ms + int(total / 29.97 * 1000) + 3000
    mod.SCHED.run_until(end_ms, obs)
    errors = [(c, a) for c, a in mod.VC.answers if "ERROR" in a]
    host.quit()
    final = os.path.join(out, args.final_name or f"azul-{expect}-playlist.mp4")
    subprocess.check_call([FFMPEG, "-y", "-loglevel", "error", "-i", host.video]
                          + (["-i", host.audio, "-c:a", "aac", "-b:a", "192k", "-shortest"]
                             if os.path.exists(host.audio) else []) + ["-c:v", "copy", "-movflags", "+faststart", final])
    after = {k: tree_snapshot(v) for k, v in watch.items()}
    unchanged = all(before[k]["files"] == after[k]["files"] and before[k]["bytes"] == after[k]["bytes"]
                    and before[k]["newest_mtime"] == after[k]["newest_mtime"] for k in watch)
    print("pool after: ", {k: (v["files"], v["bytes"], v["newest_mtime"]) for k, v in after.items()})
    print("UNIT POOL UNCHANGED:", unchanged)
    summary["audio_choices"] = narration_choices   # VizI2Audio.ResolveAudioClip result per scene audio entry
    summary.update({"video": final, "commands": len(mod.VC.answers), "error_answers": len(errors),
                    "controller_errors": mod.CTL_ERRORS, "has_audio": os.path.exists(host.audio),
                    "pool_before": {k: {x: v[x] for x in ("files", "bytes", "newest_mtime")} for k, v in before.items()},
                    "pool_after": {k: {x: v[x] for x in ("files", "bytes", "newest_mtime")} for k, v in after.items()},
                    "pool_unchanged": unchanged})
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=2)
    print(json.dumps({k: summary[k] for k in ("video", "commands", "error_answers", "has_audio", "pool_unchanged")}, indent=2))
    if not unchanged:
        sys.exit("ERROR: the unit pool changed during the run")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit-root", required=True, help="drive root of the unit, e.g. N:\\ (confirmed by content)")
    ap.add_argument("--expect", choices=("hd", "sd"), help="what the unit must be (default: hd if width >= 1280)")
    ap.add_argument("--theme", help='theme file stem (default: "Azul" for HD, "Azul I2 JR" for SD)')
    ap.add_argument("--pool", help="override the pool (default: <unit>\\...\\viz\\data, read in place)")
    ap.add_argument("--records-from", action="append", help="RenderControlDocs folder(s) for real data records (default: the --unit-root's own docs, plus drive letters listed in VIDELICET_UNIT_LETTERS)")
    ap.add_argument("--out", default=os.path.join(REPO, "renders", "azul-playlist"))
    ap.add_argument("--final-name")
    ap.add_argument("--exe", default=os.path.join(REPO, "build", "videlicet.exe"))
    ap.add_argument("--maps", action="append", default=[], help="CWM maps folder(s) (the maps partition's TWC\\I2\\Maps)")
    ap.add_argument("--datapool-config")
    ap.add_argument("--width", type=int)
    ap.add_argument("--height", type=int)
    ap.add_argument("--aspect")
    ap.add_argument("--samples", type=int, default=8)
    ap.add_argument("--plan-only", action="store_true")
    ap.add_argument("--no-narration", action="store_true", help="leave the saved vocalClipN fields as they are (their phrase files are absent)")
    run(ap.parse_args())
