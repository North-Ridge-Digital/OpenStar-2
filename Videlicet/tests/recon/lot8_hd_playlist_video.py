"""Full Enhanced LOT8 Fullscreen playlist recording from the i2HD, offline.

Pipeline (docs/ENHANCED_LOT8_HD_PLAYLIST.md):
  1. plan     - evaluate the HD unit's own Enhanced LOT8 product rules
                (Managed\\Products\\domestic\\Enhanced\\LOT8\\...) the way
                DynamicPlaylistEngine does, then fit the durations to the
                presentation length (SeedProductList / AddTimeToPlaylist /
                RemoveTimeFromPlaylist, TWC.I2Libs PlaylistManagement).
  2. document - synthesize a RenderControl LoadPlaylist document for the theme's
                windows (Managed\\Themes\\domestic\\HD Enhanced LOT8 Fullscreen.xml:
                3 Back, 4 Main, 5 AdCrawl, 6 Banner, 7 UpNext scrollWindow=4).
                Every scene Ref is resolved from the product's _DfltCfg.xml and
                the scene's _SceneRefs.xml with the unit's own MachineProductCfg
                tokens, and the record body is built from the unit's own DAL by
                the declarative DataViewDescriptors (i2_data_views.py).
  3. run      - drive `videlicet program-host` with the ported i2 RenderController
                (i2_rendercontrol_replay.py) over a virtual clock/socket/UDP.
  4. mux      - ffmpeg: program video + mixed engine audio -> MP4 (1920x1080).

Unlike the Azul HD render there is no captured HD presentation to replay (the HD
unit's Volatile\\RenderControlDocs is empty), so the playlist is evaluated from
the unit's own product definitions and its own data, and the requested length is
the 1950-frame LOT8 slot the SD unit's capture used.
"""
import argparse
import datetime as dt
import importlib.util
import json
import os
import re
import socket
import subprocess
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
TWC = r"D:\Program Files\TWC\I2"
MANAGED = os.path.join(TWC, "Managed")
DAL = os.path.join(TWC, "Data", "DAL")
DESCRIPTORS = os.path.join(MANAGED, "DataViewDescriptors")
UNIT_SCENES = r"D:\Program Files\vizrt\viz\data\scene"
POOL = r"D:\Program Files\vizrt\viz\data"
MAPS = r"M:\TWC\I2\Maps"
DATAPOOL_CONFIG = r"G:\VizPeak_Azul_RE\ref\i2\datapool"
FFMPEG = r"C:\Users\Shibedev12\AppData\Local\Microsoft\WinGet\Links\ffmpeg.exe"
GCC_BIN = r"C:\Strawberry\c\bin"
PRODUCTS = os.path.join(MANAGED, "Products", "domestic", "Enhanced", "LOT8")
THEME = os.path.join(MANAGED, "Themes", "domestic", "HD Enhanced LOT8 Fullscreen.xml")
MACHINE_CFG = os.path.join(MANAGED, "Config", "MachineProductCfg.xml")
CMR_DEFS = os.path.join(MANAGED, "Config", "CMRDefs.xml")
IMAGE_SEQ_DEFS = os.path.join(MANAGED, "Config", "ImageSequenceDefs.xml")
FRAME_RATE = 30.0
WIDTH, HEIGHT, ASPECT, KEY_MODE = 1920, 1080, "1.777778", "0"
PLAYLIST_ID = "lot8hd0001"
REQUESTED_DURATION = 1950          # frames; the SD capture's LOT8 slot length (65 s)
FLAVOR = "domestic/V"              # the flavor the captured SD LOT8 presentation ran

spec = importlib.util.spec_from_file_location("i2dv", os.path.join(HERE, "i2_data_views.py"))
i2dv = importlib.util.module_from_spec(spec)
spec.loader.exec_module(i2dv)


# ---------------------------------------------------------------------------
# unit configuration and scenario
def machine_tokens():
    root = ET.parse(MACHINE_CFG).getroot()
    tokens = {}
    for item in root.iter("ConfigItem"):
        tokens[item.get("key")] = item.get("value") or ""
    return tokens


def observation_time():
    """The unit's own last observation, which is what its data describes."""
    obs = i2dv.Dal(DAL).raw("CurrentObservations", "T" + machine_tokens()["PrimaryLocation"].split("_")[-1].replace("USAL", "7222") ) \
        if False else None
    return obs


def scenario():
    """Scenario = the unit's own data: its primary location, its own last
    observation time (2016-09-28), no playlist keywords (the captured SD LOT8
    presentation's IntroPage duration of 120 frames is the no-keyword rule), and
    the flavor the captured presentation ran."""
    tokens = machine_tokens()
    dal = i2dv.Dal(DAL)
    loc = dal.raw("LFRecord", tokens["PrimaryLocation"])
    coop = re.search(r"<coopId>([^<]*)</coopId>", loc).group(1)
    tecci = re.search(r"<primTecci>([^<]*)</primTecci>", loc)
    obs_key = tecci.group(1) if tecci else re.search(r"<obsStn>([^<]*)</obsStn>", loc).group(1)
    obs = dal.raw("CurrentObservations", obs_key)
    obs_local = re.search(r"<obs_time_local>([^<]*)</obs_time_local>", obs).group(1)
    when = dt.datetime.strptime(obs_local[:19], "%Y-%m-%dT%H:%M:%S")
    tokens.update(date_time_tokens(when))
    return {"tokens": tokens, "local": when, "utc_offset": -5, "coop": coop, "obs_key": obs_key,
            "keywords": [], "flavor": FLAVOR, "have": set()}


def date_time_tokens(now):
    """The date/time token set the product configs interpolate."""
    tokens = {"PrimaryLatitudeLongitude": "W85.48-N32.61"}
    for i, name in enumerate(("DayPlusZero", "DayPlusOne", "DayPlusTwo", "DayPlusThree", "DayPlusFour",
                              "DayPlusFive", "DayPlusSix", "DayPlusSeven")):
        tokens[name] = (now + dt.timedelta(days=i)).strftime("%Y%m%d")
    tokens["DayMinusOne"] = (now - dt.timedelta(days=1)).strftime("%Y%m%d")
    for i, name in enumerate(("HourPlusOne", "HourPlusTwo", "HourPlusThree", "HourPlusFour", "HourPlusFive",
                              "HourPlusSix", "HourPlusSeven", "HourPlusEight", "HourPlusNine", "HourPlusTen"), 1):
        tokens[name] = (now.replace(minute=0) + dt.timedelta(hours=i)).strftime("%Y%m%d-%H%M%S")
    def at(hour, days=0):
        return (now.replace(hour=hour, minute=0) + dt.timedelta(days=days)).strftime("%Y%m%d-%H0000")
    for name, hour in (("First_12pm", 12), ("First_3pm", 15), ("First_5pm", 17), ("First_8pm", 20)):
        tokens[name] = at(hour)
    tokens["First_12am"], tokens["First_6am"] = at(0, 1), at(6, 1)
    tokens.update({"Today": at(7), "Tonight": at(19), "Tomorrow": at(7, 1), "Tomorrow_Night": at(19, 1),
                   "Next_12_Hours": at(19), "Next_12_to_24_Hours": at(7, 1),
                   "Next_24_to_36_Hours": at(19, 1), "Next_36_to_48_Hours": at(7, 2)})
    tokens["TodayName"], tokens["TomorrowName"] = now.strftime("%A"), (now + dt.timedelta(days=1)).strftime("%A")
    return tokens


# ---------------------------------------------------------------------------
# product data refs -> records
def config_items(path):
    items, records = {}, {}
    if not os.path.exists(path):
        return items, records
    root = ET.parse(path).getroot()
    for item in root.iter("ConfigItem"):
        items[item.get("key")] = item.get("value")
    for record in root.iter("ConfigRecord"):
        for child in record:
            records[record.get("key")] = ET.tostring(child, encoding="unicode")
    return items, records


def image_sequence_defs():
    root = ET.parse(IMAGE_SEQ_DEFS).getroot()
    defs = []
    for d in root.iter("ImageSequenceDef"):
        defs.append({"type": d.get("type"), "area": d.get("area"),
                     "key": "~%s~%s~~%s~%s~%s~%s~%s" % (d.findtext("LowerLeftLong"),
                                                          d.findtext("LowerLeftLat"),
                                                          d.findtext("UpperRightLong"),
                                                          d.findtext("UpperRightLat"),
                                                          d.findtext("OriginalImageHeight"),
                                                          d.findtext("OriginalImageWidth"),
                                                          d.findtext("VerticalAdjustment")),
                     "max": int(d.findtext("MaxImages") or 0)})
    return defs


def cmr_defs():
    if not os.path.exists(CMR_DEFS):
        return []
    root = ET.parse(CMR_DEFS).getroot()
    return [{"subType": c.get("subType") or c.findtext("SubType") or "", "fileName": c.findtext("FileName") or ""}
            for c in root.iter("CMRDef")]


def name_tables():
    r"""Config\DisplayBuckets.xml / DisplayIcons.xml: the controller writes the
    bucket and icon *names* into the playlist document, not the GUIDs the
    products carry (the captured SD presentation has displayBucket="Now")."""
    buckets, icons = {}, {}
    for path, tag, out in ((os.path.join(MANAGED, "Config", "DisplayBuckets.xml"), "Bucket", buckets),
                           (os.path.join(MANAGED, "Config", "DisplayIcons.xml"), "Icon", icons)):
        if os.path.exists(path):
            for node in ET.parse(path).getroot().iter(tag):
                out[node.get("key")] = node.get("name")
    return buckets, icons


def resolve(text, tokens):
    return re.sub(r"\{(\w+)\}", lambda m: tokens.get(m.group(1), m.group(0)), text or "")


class RecordBuilder:
    """Builds a record body for one scene Ref, the way the engine's LoadData does."""

    def __init__(self, dal, scenario_tokens, warnings):
        self.dal = dal
        self.tokens = scenario_tokens
        self.warnings = warnings
        self.images = image_sequence_defs()
        self.cmrs = cmr_defs()
        self.cache = {}

    def build(self, dtype, key, subtype, ref):
        if (dtype, key) in self.cache:
            return self.cache[(dtype, key)]
        body = self._build(dtype, key, subtype, ref)
        self.cache[(dtype, key)] = body
        return body

    def _build(self, dtype, key, subtype, ref):
        descriptor = os.path.join(DESCRIPTORS, dtype + ".xml")
        if dtype in ("LocalImageSequence", "LocalImageSequenceStats"):
            # the engine appends the image-sequence definition to the key
            center = self._center(key)
            match = next((d for d in self.images if d["type"] in (subtype or "", "Radar") or True), None)
            if match:
                width = ref.get("mapSize", "0,0").split(",")[0]
                height = ref.get("mapSize", "0,0").split(",")[-1]
                ratio = float(width) / float(height) if height and int(height) else 1.0
                key = "%s-%s.%s-%sx%s-%.6f-%s" % (key, match["type"], match["area"], width, height, ratio, match["key"])
        if dtype == "LocalMapView" and subtype:
            cmr = next((c for c in self.cmrs if c["subType"].lower() == (subtype or "").lower()), None)
            if cmr and cmr["fileName"]:
                key = key + "-" + cmr["fileName"]
        if not os.path.exists(descriptor):
            body = self._synthesize(dtype, key)
            if body is None:
                self.warnings.append((dtype, key, "no descriptor"))
            return body
        try:
            return i2dv.build_record(DAL, DESCRIPTORS, dtype, key)
        except Exception as exc:  # a descriptor that needs a source we do not have
            self.warnings.append((dtype, key, str(exc)))
            return self._synthesize(dtype, key)

    def _center(self, key):
        m = re.match(r"([WE][\d.]+)-([NS][\d.]+)", key)
        return (m.group(1), m.group(2)) if m else ("", "")

    def _synthesize(self, dtype, key):
        """Types whose record is a function of its key or of the unit's layout."""
        if dtype in ("LocalTextLabel", "LocalImage", "LocalSingleClipAudio"):
            return "<%s><value>%s</value></%s>" % (dtype, key, dtype)
        if dtype == "LocalPlaylistScroller":
            return None  # filled in from the scene layout by the caller
        if dtype == "LocalMapLayout":
            return "<LocalMapLayout><maxLabels>12</maxLabels></LocalMapLayout>"
        if dtype == "LocalEvent":
            return "<LocalEvent><text></text><defaultFile></defaultFile><filePrefix></filePrefix></LocalEvent>"
        return None


def scene_refs(product_scene):
    path = os.path.join(UNIT_SCENES, product_scene) + "_SceneRefs.xml"
    if not os.path.exists(path):
        return []
    return list(ET.parse(path).getroot().iter("Ref"))


def layout_scrollers(product_scene):
    """Scene layout <PlaylistScrollers>: what the controller writes into a
    LocalPlaylistScroller ref body (scroll / scrollType)."""
    path = os.path.join(UNIT_SCENES, product_scene) + "_SceneLayout.xml"
    if not os.path.exists(path):
        return {}
    root = ET.parse(path).getroot()
    out = {}
    for scroller in root.iter("PlaylistScroller"):
        scroll_type = scroller.get("scrollType") or ""
        out[scroller.get("path")] = {"scrollType": scroll_type,
                                     "scroll": "displayIcons" if scroll_type == "image" else "displayBucket"}
    return out


def build_refs(product, builder, gaps):
    """[(ref name, type, resolved key, body xml)] for one product's scene."""
    scene = product["scene"]
    group = scene.split("\\")[-2]
    items, records = config_items(os.path.join(PRODUCTS, group, product["name"] + "_DfltCfg.xml"))
    scrollers = layout_scrollers(scene)
    out = []
    for ref in scene_refs(scene):
        dtype = ref.get("dataType")
        config_key = (ref.get("key") or "").strip("{}")
        raw = items.get(config_key)
        if raw is None and config_key:
            # a multi-item ref: the config carries one key per item (ref_1_0..ref_1_7)
            members = sorted((k for k in items if k.startswith(config_key + "_")),
                             key=lambda k: int(k.rsplit("_", 1)[-1]))
            if members:
                for member in members:
                    key = resolve(items[member], builder.tokens)
                    body = records.get(key) or builder.build(dtype, key, ref.get("subType"), ref)
                    if body is None:
                        gaps.append((product["name"], ref.get("desc"), dtype, "no record for " + key))
                        continue
                    out.append((ref.get("name"), dtype, key, body))
                continue
        if raw is None:
            gaps.append((product["name"], ref.get("desc"), dtype, "no config value"))
            continue
        key = resolve(raw, builder.tokens)
        body = records.get(key)
        if body is None and dtype == "LocalPlaylistScroller":
            scroll_type = ref.get("scrollType") or ""
            scroll = "displayIcons" if scroll_type == "image" else "displayBucket"
            body = ("<LocalPlaylistScroller><scroll>%s</scroll><scrollType>%s</scrollType></LocalPlaylistScroller>"
                    % (scroll, scroll_type))
        if body is None:
            body = builder.build(dtype, key, ref.get("subType"), ref)
        if body is None:
            gaps.append((product["name"], ref.get("desc"), dtype, "no record for " + key))
            continue
        out.append((ref.get("name"), dtype, key, body))
    return out


# ---------------------------------------------------------------------------
# rules
class Rules:
    def __init__(self, rule_records, scenario, builder):
        self.records = rule_records          # DataRef name -> record element
        self.scenario = scenario
        self.builder = builder
        self.unknown = set()

    def _record(self, source):
        return self.records.get(source or "")

    def field(self, name, source):
        scenario = self.scenario
        if name == "keywords":
            return scenario["keywords"]
        if name == "flavor":
            return scenario["flavor"]
        if name == "time":
            return scenario["local"].strftime("%H:%M:%S")
        if name == "minute":
            return scenario["local"].minute
        if name == "date":
            return scenario["local"].strftime("%m/%d/%Y")
        if name == "timeUTC":
            return (scenario["local"] - dt.timedelta(hours=scenario["utc_offset"])).strftime("%H:%M:%S")
        if name in ("priority", "categoryIdx"):
            # the headline record carries the presentation's priority
            record = self.records.get("DataSourceI2_LocalHeadline_0")
            if record is not None:
                value = (record.findtext(name) or "").strip()
                try:
                    return float(value)
                except ValueError:
                    return None
            return None
        record = self._record(source)
        if record is not None:
            value = (record.findtext(name) or "").strip()
            try:
                return float(value)
            except ValueError:
                return value
        self.unknown.add(name)
        return None

    def ev(self, e):
        tag = e.tag
        if tag == "Literal":
            value = e.find("Value")
            text = (value.text or "") if value is not None else ""
            return float(text) if re.fullmatch(r"-?\d+(\.\d+)?", text) else text
        if tag == "Field":
            return self.field(e.get("name"), e.get("source"))
        if tag == "Function":
            name = e.get("name")
            args = [self.ev(c) for c in e]
            if name == "if":
                return bool(args[0]) if args else False
            if name in ("equal", "strEqual"):
                return args[0] == args[1]
            if name == "contains":
                return args[1] in (args[0] or [])
            if name in ("timeBefore", "timeOnOrAfter"):
                if args[0] is None or args[1] is None:
                    return False
                return (args[0] < args[1]) if name == "timeBefore" else (args[0] >= args[1])
            if name == "and":
                return all(args)
            if name == "or":
                return any(args)
            if name == "not":
                return not args[0]
            if name == "exists":
                source = args[0] if isinstance(args[0], str) else ""
                field = args[1] if len(args) > 1 else ""
                record = self.records.get(source)
                if record is not None:
                    value = (record.findtext(field) or "").strip()
                    return value not in ("", "N/A", "Blank")
                # system / identity sources carry keywords, flavor and the clock
                return self.field(field, source) is not None
            if name in ("greaterThan", "lessThan", "greaterThanEqual"):
                left, right = as_number(args[0]), as_number(args[1])
                if left is None or right is None:
                    return False
                return {"greaterThan": left > right, "lessThan": left < right,
                        "greaterThanEqual": left >= right}[name]
            if name.startswith("date"):
                return False
            self.unknown.add(name)
            return False
        if tag == "Code":
            return self.ev(e[0])
        raise ValueError(tag)


def as_number(value):
    """Rule comparisons are numeric; a non-numeric field is no value, not zero."""
    if isinstance(value, (int, float)):
        return float(value)
    try:
        return float(str(value).strip())
    except (TypeError, ValueError):
        return None


def rule_records(tree, product, builder, gaps):
    """DynamicPlaylistEngine.LoadData: the product's Ruleset DataRefs, resolved
    from the product config and built from the DAL."""
    group = product["scene"].split("\\")[-2]
    items, _ = config_items(os.path.join(PRODUCTS, group, product["name"] + "_DfltCfg.xml"))
    out = {}
    for ref in tree.findall(".//DataRefs/Ref"):
        dtype = ref.get("dataType")
        raw = ref.get("key") or ""
        if dtype in ("system", "identity"):
            out[ref.get("name")] = None
            continue
        key = resolve(raw, builder.tokens)
        body = builder.build(dtype, key, ref.get("subType"), ref)
        if body is None:
            gaps.append((product["name"], "rule data", dtype, "no record for " + key))
            continue
        try:
            out[ref.get("name")] = ET.fromstring(body if body.lstrip().startswith("<")
                                                else "<%s>%s</%s>" % (dtype, body, dtype))
        except ET.ParseError:
            gaps.append((product["name"], "rule data", dtype, "unparsable record for " + key))
    return out


def plan_group(group, builder, scenario, gaps):
    """DynamicPlaylistEngine.GetAvailableProducts + SeedProductList + fitting."""
    root = os.path.join(PRODUCTS, group)
    products = []
    unknown = set()
    for fn in sorted(os.listdir(root)):
        if fn.endswith("_DfltCfg.xml") or not fn.endswith(".xml"):
            continue
        tree = ET.parse(os.path.join(root, fn)).getroot()
        product = {"name": fn[:-4], "scene": tree.findtext("ScenePath")}
        refs = build_refs(product, builder, gaps)
        records = rule_records(tree, product, builder, gaps)
        rules = Rules(records, scenario, builder)
        chosen = None
        for rule in tree.iter("Rule"):
            props = rule.find("PlaylistProps")
            code = rule.find("Code")
            if props is None or code is None:
                continue
            if rules.ev(code):
                chosen = props.attrib
                break
        unknown |= rules.unknown
        if chosen is None or chosen.get("active") != "true":
            continue
        products.append({"name": fn[:-4], "scene": product["scene"], "refs": refs,
                         "priority": int(chosen["priority"]), "order": int(chosen["displayOrder"]),
                         "duration": int(chosen["duration"]), "base": int(chosen["duration"]),
                         "min": int(chosen.get("min") or 0),
                         "max": int(chosen.get("max") or chosen["duration"]), "step": int(chosen.get("step") or 0),
                         "bucket": chosen.get("displayBucket", ""), "icon": chosen.get("displayIcon", ""),
                         "excl": [x.strip() for x in chosen.get("exclusiveProducts", "").split(",") if x.strip()]})
    products.sort(key=lambda p: (p["priority"], p["order"], p["name"]))
    seeded = []
    total = 0
    for product in products:
        if all(product["name"] not in q["excl"] and q["name"] not in product["excl"] for q in seeded):
            seeded.append(product)
            total += product["duration"]
            if total >= REQUESTED_DURATION:
                break
    # fit to the requested duration exactly (DynamicPlaylistEngine)
    if total > REQUESTED_DURATION:
        total = remove_time(REQUESTED_DURATION, total, seeded, True)
        if total != REQUESTED_DURATION:
            total = reset_durations(seeded)
            total = remove_time(REQUESTED_DURATION, total, seeded, False)
    elif total < REQUESTED_DURATION:
        seeded.sort(key=lambda p: (p["priority"], p["order"], p["name"]))
        total = add_time(REQUESTED_DURATION, total, seeded, True)
        if total != REQUESTED_DURATION:
            total = reset_durations(seeded)
            total = add_time(REQUESTED_DURATION, total, seeded, False)
    seeded.sort(key=lambda p: (p["order"], p["name"]))
    return seeded, total, unknown


def reset_durations(products):
    total = 0
    for p in products:
        p["duration"] = p["base"] if "base" in p else p["duration"]
        total += p["duration"]
    return total


def remove_time(duration, current, products, use_step):
    step = 1
    for product in reversed(products):
        if use_step:
            step = product["step"]
        if step > 0 and product["duration"] - step >= product["min"] and current - step >= duration:
            count = min((current - duration) // step, (product["duration"] - product["min"]) // step)
            product["duration"] -= step * count
            current -= step * count
        if current == duration:
            break
    return current


def add_time(duration, current, products, use_step):
    step = 1
    for product in products:
        if use_step:
            step = product["step"]
        if step > 0 and product["duration"] + step <= product["max"] and current + step <= duration:
            count = min((duration - current) // step, (product["max"] - product["duration"]) // step)
            product["duration"] += step * count
            current += step * count
        if current == duration:
            break
    return current


# ---------------------------------------------------------------------------
# document
def build_document(main, others, scenario, out_dir):
    tokens = scenario["tokens"]
    buckets, icons = name_tables()
    total = sum(p["duration"] for p in main)
    root = ET.Element("RenderControl")
    playlist = ET.SubElement(root, "LoadPlaylist", id=PLAYLIST_ID, totalDuration=str(total))
    params = ET.SubElement(playlist, "PlaylistParameters")
    for key, value in (("PresentationId", PLAYLIST_ID), ("Flavor", FLAVOR), ("Duration", str(total)),
                       ("Iteration", "0"), ("ReloadAndRepeat", "False")):
        ET.SubElement(params, key).text = value

    def window(wid, scenes, scroll_window=None):
        node = ET.SubElement(playlist, "Window", id=str(wid), transition="")
        if scroll_window:
            node.set("scrollWindow", str(scroll_window))
        scenes_el = ET.SubElement(node, "Scenes")
        sequence = ET.SubElement(node, "SceneSequence")
        for i, (product, duration) in enumerate(scenes, 1):
            scene = ET.SubElement(scenes_el, "Scene", id=str(i), path=product["scene"], name=product["name"],
                                  displayBucket=buckets.get(product.get("bucket", ""), product.get("bucket", "")),
                                  displayIcon=icons.get(product.get("icon", ""), product.get("icon", "")),
                                  hideInTransition="False")
            refs = ET.SubElement(scene, "Refs")
            for name, dtype, key, body in product.get("refs", []):
                ref = ET.SubElement(refs, "Ref", name=name, type=dtype, resolvedKey=key)
                ref.append(ET.fromstring(body if body.lstrip().startswith("<") else "<%s>%s</%s>" % (dtype, body, dtype)))
            ET.SubElement(sequence, "SceneRef", sceneId=str(i), duration=str(duration))

    for entry in theme_windows():
        group = entry["group"]
        if group == "Main":
            window(entry["id"], [(p, p["duration"]) for p in main], entry.get("scrollWindow"))
        elif others.get(group):
            window(entry["id"], [(p, p["duration"]) for p in others[group]], entry.get("scrollWindow"))
    ET.SubElement(root, "RunPlaylist", id=PLAYLIST_ID,
                  startTime=scenario["local"].strftime("%Y-%m-%dT%H:%M:%S"))
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, "presentation-lot8hd.xml")
    ET.ElementTree(root).write(path, encoding="utf-8")
    return path, total


def theme_windows():
    windows = []
    for node in ET.parse(THEME).getroot().findall("Window"):
        group = node.find("ProdGroup")
        if group is None or not (group.text or "").strip():
            continue
        windows.append({"id": int(node.get("id")), "group": group.text.strip().split("\\")[-1],
                        "scrollWindow": node.get("scrollWindow"), "repeat": node.get("repeat")})
    return sorted(windows, key=lambda w: w["id"])


# ---------------------------------------------------------------------------
# host + controller (shared with the Azul HD render)
def load_module(name, filename):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, filename))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Host:
    def __init__(self, exe, out, base_ms, extra):
        os.makedirs(out, exist_ok=True)
        self.video = os.path.join(out, "lot8-hd-program-video.mp4")
        self.audio = os.path.join(out, "lot8-hd-program-audio.wav")
        cmd = [exe, "program-host", POOL, "--video", str(WIDTH), str(HEIGHT), ASPECT, KEY_MODE,
               "--base-epoch-ms", str(base_ms), "--out-video", self.video, "--out-audio", self.audio,
               "--ffmpeg", FFMPEG] + extra
        self.err = open(os.path.join(out, "program-host.log"), "wb")
        env = dict(os.environ, TZ="CST6CDT")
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
        replies = self.p.stdout.read(int(head[2])) if int(head[2]) else b""
        datagrams = self.p.stdout.read(int(head[3])) if int(head[3]) else b""
        return replies, datagrams

    def _absorb(self, replies, datagrams):
        self.replies += replies
        for part in datagrams.split(b"\0"):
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
        self.host, self.timeout = host, 12.0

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
        self.host, self.timeout = host, 12.0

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


def patch_controller(mod, host, clock, out):
    mod.time = clock
    mod.SD_ENABLED = False  # the HD unit's I2AppConfig is I2HD (no sdEnabled)

    def connect(self):
        mod.log("ctl-log", "Connecting to Viz|Engine (virtual transport)")
        self.sock, self.udp = VSock(host), VUdp(host)
        self.send_reset()
        self.init_engine()
    mod.VizConnection.connect = connect

    def load_scene_files(self):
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
    mod.ARGS = argparse.Namespace(pool=POOL, twc_root=TWC, out=out, udp_port=7100, keep_going=True, lead=2.0,
                                  host="virtual", port=0, playlist=PLAYLIST_ID, snap=[], run_seconds=None,
                                  no_unload=False, docs=out)
    mod.TRANSCRIPT = open(os.path.join(out, "controller-transcript.jsonl"), "w", encoding="utf-8")


# ---------------------------------------------------------------------------
def run(args):
    scen = scenario()
    builder = RecordBuilder(i2dv.Dal(DAL), scen["tokens"], [])
    gaps = []
    main, total, unknown = plan_group("Main", builder, scen, gaps)
    if args.limit:
        main = main[:args.limit]           # smoke-test shortcut, not part of the deliverable
    others = {}
    for group in ("Back", "Banner", "AdCrawl", "UpNext"):
        products, window_total, _ = plan_group(group, builder, scen, gaps)
        if products:
            others[group] = products
            if window_total != REQUESTED_DURATION:
                print(f"note: window {group} fitted to {window_total} frames")
    out = os.path.abspath(args.out)
    doc, total = build_document(main, others, scen, os.path.join(out, "doc"))
    summary = {"scenario": {"local": str(scen["local"]), "flavor": FLAVOR, "keywords": scen["keywords"],
                            "location": scen["tokens"]["PrimaryLocation"], "obs": scen["obs_key"]},
               "windows": {str(w["id"]): ("Main products" if w["group"] == "Main"
                                          else [p["name"] for p in others.get(w["group"], [])])
                           for w in theme_windows()},
               "products": [{k: p[k] for k in ("name", "order", "priority", "duration")} for p in main],
               "total_frames_30": total, "total_seconds": round(total / FRAME_RATE, 2),
               "unevaluated_functions": sorted(unknown),
               "data_gaps": gaps}
    json.dump(summary, open(os.path.join(out, "plan.json"), "w"), indent=2)
    print(f"plan: {len(main)} Main products, {total} frames = {total / FRAME_RATE:.1f}s; "
          f"gaps {len(gaps)}; unknown {sorted(unknown)}")
    for w in theme_windows():
        if w["group"] == "Main":
            for p in main:
                print(f"  win{w['id']} {p['name']:24s} {p['duration']:5d} f  bucket={p['bucket'][:8]}")
        else:
            for p in others.get(w["group"], []):
                print(f"  win{w['id']} {p['name']:24s} {p['duration']:5d} f  ({w['group']})")
    if args.plan_only:
        return
    if total != REQUESTED_DURATION:
        print(f"note: playlist is {total} frames, not the requested {REQUESTED_DURATION}")

    base_ms = int((scen["local"] + dt.timedelta(hours=-scen["utc_offset"]))
                  .replace(tzinfo=dt.timezone.utc).timestamp() * 1000)
    extra = ["--maps", MAPS, "--datapool-config", DATAPOOL_CONFIG, "--samples", str(args.samples),
             "--path-alias", r"C:\Program Files\vizrt\viz\data=" + POOL,
             "--path-alias", r"C:\Program Files\TWC\i2=" + TWC]
    host = Host(args.exe, out, base_ms, extra)
    clock = VClock(host, base_ms)
    mod = load_module("i2ctl", "i2_rendercontrol_replay.py")
    patch_controller(mod, host, clock, out)
    root = ET.parse(doc).getroot()
    mod.VC = mod.VizConnection("virtual", 0)
    mod.VC.connect()
    mod.PLM.load_playlist(root.find("LoadPlaylist"))
    start = mod.render_time().add_frames(int(2.0 * 29.97))
    mod.PLM.run_playlist(PLAYLIST_ID, start)
    end_ms = start.ms + int(total / 29.97 * 1000) + 3000
    observers = [{"when": start.ms - 500, "done": False, "fn": lambda: host.record(True)},
                 {"when": start.ms + int(total / 29.97 * 1000) + 1500, "done": False,
                  "fn": lambda: host.record(False)}]
    mod.SCHED.run_until(end_ms, observers)
    errors = [(c, a) for c, a in mod.VC.answers if "ERROR" in a]
    host.quit()
    final = os.path.join(out, "lot8-hd-playlist.mp4")
    subprocess.check_call([FFMPEG, "-y", "-loglevel", "error", "-i", host.video]
                          + (["-i", host.audio, "-c:a", "aac", "-b:a", "192k", "-shortest"]
                             if os.path.exists(host.audio) else [])
                          + ["-c:v", "copy", "-movflags", "+faststart", final])
    summary.update({"video": final, "commands": len(mod.VC.answers), "error_answers": len(errors),
                    "controller_errors": mod.CTL_ERRORS, "has_audio": os.path.exists(host.audio)})
    json.dump(summary, open(os.path.join(out, "summary.json"), "w"), indent=2)
    print(json.dumps({k: summary[k] for k in ("video", "commands", "error_answers", "has_audio")}, indent=2))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(REPO, "renders", "lot8-hd-playlist"))
    ap.add_argument("--exe", default=os.path.join(REPO, "build", "videlicet.exe"))
    ap.add_argument("--samples", type=int, default=8)
    ap.add_argument("--limit", type=int, default=0, help="smoke test: first N Main products only")
    ap.add_argument("--plan-only", action="store_true")
    run(ap.parse_args())
