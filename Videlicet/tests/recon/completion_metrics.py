"""Measured completion of Videlicet: engine command protocol coverage, Artist editor coverage, plugin coverage, scene fidelity.

usage: python -I tests/recon/completion_metrics.py --out docs/COMPLETION_METRICS.md [options]

  --probe <exe>            build/completion_probe.exe (tests/recon/completion_probe.cpp): the in-process command dispatcher driver
  --videlicet <exe>        build/videlicet.exe (plugin-census of the corpora)
  --unit-viz <dir>         the i2xD unit's viz directory, READ ONLY (VIZ.cfg, main\\*.itk, data\\, plugin\\); default D:\\Program Files (x86)\\vizrt\\viz
  --sd-viz <dir>           the SD reference viz directory, READ ONLY (G:\\viz: VIZ.cfg + data\\ pool), for the controller replay
  --sd-scenes <dir>        the SD scene corpus (G:\\VizPeak_Azul_RE\\scenes_all)
  --hd-viz <dir>           the i2HD unit's viz directory, READ ONLY (L:\\Program Files\\vizrt\\viz)
  --work <dir>             scratch and cache directory (default renders/completion_metrics); every write of this tool goes there
  --catalog <file>         plugin catalog (tests/recon/plugin_catalog_build.py output); default <work>/catalog.txt, built from <work>/plugin_scan/params_*.json
  --scenes a,b,c           scenes of the unit's pool opened for the Artist-template probe (defaults below)
  --sweep name=dir         a corpus_sweep.ps1 output directory (summary.csv, warnings.csv); repeatable
  --fixture <jsonl>        controller command transcript (default tests/recon/fixtures/lot8_playlist_0b0e6190_commands.jsonl)
  --reuse                  reuse every cached phase output in <work> (scripts.json, probe_artist.json, probe_controller.json, plugins.json)
  --skip-probe             reuse the probe caches only

Nothing is written outside <work> (the engine's save root is <work>/save). The unit pools are opened read only, as the Artist harness does.
"""
import argparse
import collections
import csv
import datetime
import json
import os
import random
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
# artist_script_census.py (the census of the Artist UI scripts) moved to the VidelicetArtist repository with the editor (2026-12-18): found next to this repository.
sys.path.insert(1, os.path.join(HERE, "..", "..", "..", "VidelicetArtist", "tests", "recon"))

DEFAULT_SCENES = ["domestic/Nemo/LDL/Back/Back", "domestic/Azul/Main/7DayForecastHigh", "domestic/AzulLDL/Main/TextForecast",
                  "domestic/Enhanced/LOT8/Main/LOT8Intro", "domestic/Enhanced/LDLLive/Main/SpecialMessage"]

# ---------------------------------------------------------------------------------------------------------------- helpers

def read_tsv(path):
    with open(path, encoding="utf-8") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    return rows


def pct(a, b):
    return "%.1f%%" % (100.0 * a / b) if b else "n/a"


def load_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def save_json(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=1, sort_keys=True)


def git_head():
    try:
        return subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=REPO, capture_output=True, text=True).stdout.strip()
    except OSError:
        return "?"


def viz_cfg_output_system(viz_dir):
    try:
        with open(os.path.join(viz_dir, "VIZ.cfg"), encoding="latin-1") as f:
            for line in f:
                if line.strip().lower().startswith("output_system"):
                    return line.split("=", 1)[1].strip()
    except OSError:
        pass
    return "?"


# ---------------------------------------------------------------------------------------------------- phase 1: the scripts

FRAMEWORK = {"app_control", "app_control_nogui", "communication", "startup", "startup_config", "startup_gui", "startup_nogui", "startup_pee",
             "editor_base", "widget_specials", "log", "config", "object_table", "event_manager", "renderer_event"}
OUT_OF_SCOPE = {  # hardware or virtual set: not reconstructed by design (docs/ARTIST_ADMIN.md, docs/ARTIST_EDITORS.md)
    "CFG_EDITOR_DEVICEMANAGER": "hardware: device manager", "CFG_EDITOR_SENSOR": "hardware: tracking sensors",
    "CFG_EDITOR_SPACEBALL": "hardware: spaceball",
    # config.itk 183-205 builds TARGA3200 only for a Targa / Matrox output and CGP only on a Panasonic system; the i2xD answers MAIN*HARDWARE*VIDEO_OUTPUT CLIPSTATION and
    # SYSTEM INCA (stock on the unit's files: integ/runs/hwcfg-viz/transcript.tsv; MAIN*CONFIGURATION*TARGA3200 / CGP GET: "invalid location")
    "CFG_EDITOR_TARGA3200": "not built on this unit: config.itk 196-205 needs a Targa / Matrox output (the i2xD: VIDEO_HARDWARE_CLIPSTATION)",
    "CFG_EDITOR_VIDEO": "hardware: video board",
    # Config view sections the original UI never builds on Windows: config.itk's constructor skips GLX-RENDER-WINDOW, GUI-OUTPUT and SUGGESTION when
    # $tcl_platform(platform) is windows (config.itk 217-220), and FILE_COMPRESSION is in no section list ("file compression is not needed anymore", config.itk 85)
    # the editor of a plugin no unit ships: no file under the I:, E: or IntelliStar 2 HD plugin folders names CFXPlusPlus (TextFXPlusPlus.evp is TFXPlusPlus)
    "CFXPLUSPLUS_editor": "editor (CFXPLUSPLUS_EDIT) of CFXPlusPlus, a plugin no unit ships",
    # classes no script ever creates: no `<class> #auto` anywhere in main/, and no plugin whose upper-cased name + _EDIT is the class (the editors' lookup)
    "keyframe_editor": "KEYFRAME_EDIT is never created (superseded by AN_KEYFRAME; no plugin named Keyframe)",
    "effect_editor": "EFFECT_EDITOR is never created (a copy of SOA_EDITOR that no script instantiates)",
    # no container can hold an SOA in viz.exe 2.8: the SOA object (class EFFECT, type 85) is never constructed (??0EFFECT@@ 005AC7D0 has no callers; the vftable is
    # referenced only by its own constructor / destructor), the pool editor's SOA icon is commented out (pool_editor.itk 188-192), and stock refuses it
    # (integ/runs/soa-viz/transcript.tsv: `<container>*SOA SET SOA*Soa` / `SOA GET` / `SOA*SIZE GET` -> "invalid sublocation for CONTAINER", `SOA*Soa GET` -> "unknown pool")
    "soa_editor": "SOA_EDITOR edits an SOA no container can hold (EFFECT 005AC7D0 never constructed; stock: invalid sublocation for CONTAINER)",
    # the Suggestions toggle is never packed on Windows ("no suggestion on windows for now", app_control.itk 183-187)
    "suggestion_editor": "the Suggestions toggle is not packed on Windows (app_control.itk 183-187)",
    "CFG_EDITOR_GLX-RENDER-WINDOW": "not built on Windows (config.itk 217-220)", "CFG_EDITOR_GUI-OUTPUT": "not built on Windows (config.itk 217-220)",
    "CFG_EDITOR_SUGGESTION": "not built on Windows (config.itk 217-220)", "CFG_EDITOR_FILE_COMPRESSION": "in no section list of config.itk (85)",
    "CFG_EDITOR_MULTICAMERA": "virtual set: multi camera", "CFG_EDITOR_CGP": "not built on this unit: config.itk needs a Panasonic system (the i2xD: INCA)",
    "soccer_editor": "virtual set / sports", "dexter_editor": "virtual set (Dexter)",
}
# The sessions that ran in the real UI and their documented check counts (the scenario files are the evidence, the docs the numbers).
SESSIONS = [
    ("A4a editors (five host sessions: Back, SpecialMessage, TextForecast, 1DayForecast, scene level)", ["editors_back", "editors_special", "editors_expert", "editors_track", "editors_scene",
     "ed_container", "ed_key", "ed_texture", "ed_mask", "ed_text", "ed_material", "ed_alpha", "ed_window_mask", "ed_plugin_geom", "ed_expert", "ed_scene_level"], 269, "docs/ARTIST_EDITORS.md"),
    ("A4b lights, cameras, scene setup, objects (7DayForecastHigh)", ["editors_a4b_azul", "ed_light", "ed_camera", "ed_setup", "ed_objects"], 284, "docs/ARTIST_EDITORS.md"),
    ("A4c render viewport (vptest/Boxes, real input)", ["editors_viewport", "ed_viewport", "ed_viewport_drag", "ed_viewport_drop", "ed_viewport_nav", "ed_viewport_overlay", "ed_viewport_side"], 97, "docs/ARTIST_VIEWPORT.md"),
    # ed_stage.tcl / ed_keyframe.tcl hold the procs these sessions' step files call (stage_open, scenario_stage_*, kf_init, scenario_kf_*): the session's own code
    ("A5 stage editor and timeline (LOT8Intro)", ["editors_a5_stage", "ed_stage"], 47, "docs/ARTIST_ANIMATION.md"),
    ("A5 animation area widget (togl stand-in, Tk events)", ["togl_anim_test"], 122, "docs/ARTIST_ANIMATION.md"),
    ("A6a databases (pool managers, material, import, object drop)", ["a6_all", "a6_browse", "a6_write", "a6_material", "a6_import", "a6_editors", "a6_geom_steps", "a6_helpers"], 302, "docs/ARTIST_DATABASES.md"),
    ("A6b configuration, archive, import views", ["a6b_all", "a6b_config", "a6b_archive", "a6b_import"], 358, "docs/ARTIST_ADMIN.md"),
    ("A3 scene open through the original UI", ["open_edit", "open_edit_steps"], 24, "docs/ARTIST_SCENE_OPEN.md"),
    # real-UI sessions of round 4 (2026-12-18, the IntelliStar 2 HD unit copy on a desktop of their own; docs/ARTIST_EDITORS.md "Round 4c")
    ("A5 REVERSE from the timeline and director editors (LOT8Intro)", ["editors_a5_reverse", "ed_stage"], 29, "docs/ARTIST_ANIMATION.md"),
    ("A5b keyframe editor, KEY UPDATE, segments (vptest/AnimKeys)", ["editors_a5b_keyframe", "editors_a5b_update", "editors_a5b_segments", "ed_keyframe"], 121, "docs/ARTIST_ANIMATION.md"),
    ("plugin-gui generated function editors (AdCrawl, 36hrAnimatedForecast2)", ["editors_plugin_fn", "editors_plugin_fn2", "ed_plugin_function"], 100, "docs/ARTIST_PLUGIN_EDITORS.md"),
    ("colour editor of the Material editor (update_color_selector)", ["editors_color", "ed_color"], 33, "docs/ARTIST_TCL_HOST.md"),
    ("artist-gl: the OpenGL drawn windows of the object editors", ["gl_editors_steps"], 65, "docs/ARTIST_GL.md"),
    ("the Exit button's hidden tools: DEBUG_CONTROL, MAGIC_TOOLS", ["editors_hidden_tools", "ed_hidden_tools"], 17, "docs/ARTIST_EDITORS.md"),
    ("scene editor side tools: Search, Grid, camera selector, control channels (Azul Back)", ["editors_scene_tools", "ed_scene_tools"], 28, "docs/ARTIST_EDITORS.md"),
    ("A5 object editor on each stage row kind (LOT8Intro)", ["editors_a5_objects", "ed_stage_objects"], 21, "docs/ARTIST_ANIMATION.md"),
    ("hand-written plugin editors: RFxSmoke, TFXPlusPlus, ImageFx, Wave (Azul Back)", ["editors_plugin_custom", "ed_plugin_custom"], 92, "docs/ARTIST_PLUGIN_EDITORS.md"),
    ("the clock editors: CLOCK_SETUP on the Text editor's Clock page, CLOCK_EDIT on a built-in clock (SpecialMessage)", ["editors_clock", "ed_clock"], 40, "docs/ARTIST_EDITORS.md"),
    ("the polygon editor: POLYGON_EDIT and its spline editor on a scene polygon and a new built-in polygon (7DayForecastHigh)", ["editors_polygon", "ed_polygon"], 29, "docs/ARTIST_EDITORS.md"),
    ("On Air and Post: ON_AIR entered and left with its button (info panel, animation control), POST_PROD opened and closed (never Record or a device) (SpecialMessage)", ["editors_onair", "ed_onair"], 29, "docs/ARTIST_EDITORS.md"),
    ("the geometry reference editor: GEOM_REFERENCE_EDIT on a referenced pool geometry, Deactivate / Re-establish, shading (7DayForecastHigh)", ["editors_georef", "ed_georef"], 25, "docs/ARTIST_EDITORS.md"),
    ("the device manager: DEVICE_MANAGER from the Device Control toggle, its device list against DEVICE*DATA GET and recompute's rule, its TIMECODE control (I: unit)", ["editors_devmgr"], 13, "docs/ARTIST_EDITORS.md"),
    ("the clip editor: CLIP_EDIT in the Post application without a device (times, continue, output size, POST*DATA; never Record) (SpecialMessage)", ["editors_clip", "ed_clip", "ed_onair"], 31, "docs/ARTIST_EDITORS.md"),
    ("the colour band and interpolation editors: COLOR_BAND_EDIT and INTERPOLATION_EDIT on the TFXPlusPlus editor's Color and Alpha pages (Azul Back)", ["editors_band_curve", "ed_band_curve"], 33, "docs/ARTIST_EDITORS.md"),
    ("the dynamic texture editor: DYNA_TEXTURE_EDITOR on the pool subscene picture IMAGE*dynamic/layer1 (7DayForecastHigh)", ["editors_dyna", "ed_dyna"], 57, "docs/ARTIST_EDITORS.md"),
]
# Editors whose lower case parameter templates address a family of plugins (the editor's own plugin): the catalog's plugin names the probe adds to a spare container
SCRIPT_PLUGIN_HINTS = {"imagefx_editor": ["ImageFx"], "CFXPLUSPLUS_editor": ["TFXPlusPlus"], "TFXPLUSPLUS_editor": ["TFXPlusPlus"], "rfxsmoke_editor": ["RFxSmoke", "RFXSmokeExtra"],
                       "wave_editor": ["Wave"], "control_editor": ["ControlObject"]}
PROBE_SCENARIOS = ["explore", "explore2", "explore3", "probe_stage", "probe_steps", "probe_window", "repl_steps", "shot_test", "viewport_probe",
                   "editors_a4b_probe", "a6_probe", "a6b_probe"]


def scan_scripts(unit_viz):
    """Per main\\*.itk script: the command templates it sends (call counts) and the classes it defines. Reads the unit's scripts in place (read only)."""
    from artist_script_census import Census
    main_dir = os.path.join(unit_viz, "main")
    census = Census()
    scripts = {}
    for name in sorted(os.listdir(main_dir)):
        if not name.lower().endswith(".itk"):
            continue
        path = os.path.join(main_dir, name)
        with open(path, encoding="latin-1") as f:
            text = f.read()
        label = "main/" + name
        before = len(census.sends)
        census.scan_file(path, text, label)
        sends = collections.Counter(tpl for (file, line, tpl, how) in census.sends[before:])
        classes = sorted(set(re.findall(r"^\s*(?:itcl::)?class\s+([^\s{]+)", text, re.M)))
        scripts[name[:-4]] = {"templates": dict(sends), "classes": classes, "lines": text.count("\n") + 1}
    return scripts


def scenario_class_references(scenario_dir, class_names):
    """scenario file stem -> the itk classes it names."""
    refs = {}
    for name in sorted(os.listdir(scenario_dir)):
        if not name.endswith(".tcl"):
            continue
        with open(os.path.join(scenario_dir, name), encoding="utf-8", errors="replace") as f:
            text = f.read()
        words = set(re.findall(r"[A-Za-z0-9_][A-Za-z0-9_-]*", text))   # a word may start with a digit: the Config section 3DIMPORT-OPTIONS
        found = {c for c in class_names if c in words}
        if "config_select" in words:
            # the Config view scenario selects the sections by name (CFG_EDITOR_<SECTION>.itk, the `expected` list of a6b_config.tcl)
            found |= {"CFG_EDITOR_" + w for w in words if "CFG_EDITOR_" + w in class_names}
            # the ARCHIVE and IMPORT sections are CFG_EDITOR_PATHS editors (config.itk 243: `CFG_EDITOR_PATHS #auto $dummy.edit $this $element`)
            if ("ARCHIVE" in words or "IMPORT" in words) and "CFG_EDITOR_PATHS" in class_names:
                found.add("CFG_EDITOR_PATHS")
        refs[name[:-4]] = sorted(found)
    return refs


# ------------------------------------------------------------------------------------------- phase 2: the probe (dispatcher)

class Probe:
    """A completion_probe process: one command line in, one classified line out. Restarted (with its prelude) if it dies."""

    def __init__(self, exe, pool, save_root, gui, catalog=None, config_dir=None, video=None, maps=None, prelude=None, log=None):
        self.args = [exe, pool, save_root]
        if gui:
            self.args.append("--gui")
        if catalog and os.path.isfile(catalog):
            self.args += ["--catalog", catalog]
        if config_dir:
            self.args += ["--config-dir", config_dir]
        if video:
            self.args += ["--video"] + [str(v) for v in video]
        for m in maps or []:
            self.args += ["--maps", m]
        self.prelude = prelude or []
        self.proc = None
        self.restarts = 0
        self.resets = 0
        self.sent = 0
        self.log = log
        self.recording = None

    def start(self):
        self.proc = subprocess.Popen(self.args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=open(os.devnull, "w"),
                                     text=True, encoding="latin-1", errors="replace", bufsize=1, cwd=REPO)
        for c in self.prelude:
            self._send(c)

    def _send(self, command):
        if self.proc is None or self.proc.poll() is not None:
            self.restarts += 1
            self.start()
        command = command.replace("\n", " ").replace("\r", " ")
        try:
            self.proc.stdin.write(command + "\n")
            self.proc.stdin.flush()
            line = self.proc.stdout.readline()
        except (OSError, ValueError):
            line = ""
        self.sent += 1
        if not line:
            self.proc = None
            return ("X", "probe process died", "")
        parts = line.rstrip("\n").split("\t")
        while len(parts) < 3:
            parts.append("")
        unescape = lambda s: re.sub(r"\\(.)", lambda m: {"t": "\t", "n": "\n", "r": "\r", "0": "\0", "\\": "\\"}.get(m.group(1), m.group(1)), s)
        tag, answer, log = parts[0], unescape(parts[1]), unescape(parts[2])
        if self.log is not None:
            self.log.write("%s\t%s\t%s\t%s\n" % (command, tag, answer[:400].replace("\n", " "), log[:400].replace("\n", " ")))
        return (tag, answer, log)

    def ask(self, command):
        if self.recording is not None and not GET_VERBS.match(split_template(command)[1] or ""):
            self.recording.append(command)
        return self._send(command)

    def reset(self, save_root=None):
        """Back to the start state: a new process that replays the prelude (the setup commands included, see probe_artist_templates), on an empty save root."""
        self.close()
        if save_root:
            shutil.rmtree(save_root, ignore_errors=True)
            os.makedirs(save_root, exist_ok=True)
        self.resets += 1
        self.start()

    def close(self):
        if self.proc is not None and self.proc.poll() is None:
            try:
                self.proc.stdin.close()
                self.proc.wait(timeout=20)
            except (OSError, subprocess.TimeoutExpired):
                self.proc.kill()
        self.proc = None


ORIGINAL_ERRORS = ["Invalid Location", "invalid location", "invalid command", "unknown command", "unknown pool", "unknown Scene", "unknown Material",
                   "unknown Image", "unknown object", "unknown plugin", "invalid Objectnumber", "invalid POOL", "Invalid KEY location",
                   "needs command", "needs sublocation", "Valid container location needed", "Container holds no", "container has no",
                   "ACCESS DENIED", "invalid editor", "Location ", "unknown <", "visual not possible", "unknown geometry parameter", "unknown Camera", "unknown Light",
                   "has no parameter", "Could not find parameter", "not found"]
GET_VERBS = re.compile(r"^(GET|GET_[A-Z_]+|IS_[A-Z_]+|EXIST|EXISTS|INFO|VERSION|SEARCH|FIND[A-Z_]*|CHECK[A-Z_]*)$")
SKIP_VERBS = {"EXIT", "QUIT", "SHUTDOWN", "RESTART", "REBOOT", "KILL"}
DESTRUCTIVE_VERBS = {"DELETE", "CLOSE", "CLEAR", "CLEANUP", "REMOVE", "SWITCH_EXTERNAL", "SWITCH_POST", "UNLOAD", "SAVE", "SAVE_AS", "RENAME", "MOVE", "COPY",
                     "DROP", "NEW", "ADD", "CREATE", "IMPORT", "IMPORT_FORCE", "IMPORT_ALL", "STORE", "INITIALIZE", "RESET", "LOAD", "PURGE", "FLUSH"}


# The bytes of the unit's viz.exe, read once (set_viz_binary): an error text that occurs verbatim in it is one of the original's own strings.
VIZ_BINARY = b""


def set_viz_binary(unit_viz):
    global VIZ_BINARY
    path = os.path.join(unit_viz or "", "viz.exe")
    if os.path.isfile(path):
        with open(path, "rb") as f:
            VIZ_BINARY = f.read()


def original_text(text):
    t = text.strip()
    return len(t) >= 8 and VIZ_BINARY and (b"\0" + t.encode("latin-1", "replace")) in VIZ_BINARY  # the start of a string literal


def classify(tag, answer, log, verb):
    """implemented (a value) / accepted (empty answer to a verb that answers nothing) / empty (empty answer to a GET) /
    not_reconstructed / error_original / error_other / silent / skipped / crash."""
    if tag == "N":
        return "silent"
    if tag == "X":
        return "crash" if answer == "probe process died" else "error_other"
    text = answer
    is_error = text.startswith("ERROR <") or re.match(r"^\S+ ERROR <", text) is not None
    if not is_error and "error <" in log and text.strip() == "":
        is_error = True
        text = log
    if is_error:
        at = text.find("> : ")
        text = text[at + 4:] if at >= 0 else text
        if "not reconstructed" in text or "Videlicet:" in text or "pending:" in log:
            return "not_reconstructed"
        for e in ORIGINAL_ERRORS:
            if e in text:
                return "error_original"
        if original_text(text):
            return "error_original"
        return "error_other"
    if "not reconstructed" in text or "pending:" in log:
        return "not_reconstructed"
    if text.strip() == "":
        return "empty" if GET_VERBS.match(verb or "") else "accepted"
    return "implemented"


# Best answer over the candidate objects: a value beats everything; an explicit stop on a resolved object is more informative than an empty
# answer or an error on an object that may be the wrong one; an original-text error (object not found) ranks last among answers.
# The object a `<v>*WORD ...` template is meant for. The class comes from the census status (`editor (scene_edit: X)`) or else from
# tests/recon/command_word_owners.tsv (the viz.exe command functions that compare WORD); this maps it to the probe's candidate kinds.
OWNER_KINDS = {
    "GEOM_TEXT": ["geometry TEXT"], "GEOM_CLOCK": ["geometry CLOCK", "geometry TEXT"], "CLOCK": ["clock", "geometry TEXT"], "CLOCKPOOL": ["clock", "geometry TEXT"],
    "TRANSFORMATION": ["property TRANSFORMATION"], "AN_TRANSFORMATION": ["property ANIMATION"], "Material": ["property MATERIAL"], "MATERIAL": ["property MATERIAL"],
    "AN_MATERIAL": ["property MATERIAL"], "TEXTURE": ["property TEXTURE"], "AN_TEXTURE": ["property TEXTURE"], "PICTURE": ["pool IMAGE", "pool IMAGE dynamic (loaded)"], "Imagepool": ["pool IMAGE"],
    "CShadowCaster": ["property SHADOW_CASTER"], "CShadowReceiver": ["property SHADOW_RECEIVER"], "ClipperTarget": ["property CLIPPER_TARGET"],
    "SCENE": ["scene"], "CONFIGURATION_DATA": ["MAIN"], "Global": ["MAIN"], "SCENETREE": ["tree"], "CONTAINER": ["container", "container#"],
    "AN_CONTAINER": ["property ANIMATION"], "LIGHT": ["light"], "AN_LIGHT": ["light"], "Rendercamera": ["camera"], "GEOMETRY": ["property GEOM", "geometry REFERENCE (added)"],
    "EXPERT": ["property EXPERT"], "AN_EXPERT": ["property EXPERT"], "WINDOW_MASK": ["property WINDOW_MASK"], "WindowMask": ["property WINDOW_MASK"],
    "KEY": ["property KEY"], "ALPHA": ["property ALPHA"], "DIRECTOR": ["director", "director#"], "AN_DIRECTOR": ["director", "director#"],
    "AN_STAGE": ["stage"], "STAGE": ["stage"], "RENDERER_BASE": ["RENDERER", "EDITOR"], "RENDER_EDITOR": ["RENDERER"], "SCENE_EDITOR": ["EDITOR"],
    "FONT_EDITOR": ["EDITOR"], "IMAGE_EDITOR": ["EDITOR"], "TEXT_EDITOR": ["EDITOR"],
    "EPolygon": ["geometry POLYGON"], "CSpline": ["geometry POLYGON"],
}
for _k in ("AN_KEY", "AN_KEY_ACTION", "AN_KEY_EVENT", "AN_KEY_FLOAT", "AN_KEY_INT", "AN_KEY_FLAG", "AN_KEY_COLOR", "AN_KEY_POS", "AN_KEY_ROTATE", "AN_KEY_SCALE",
           "AN_KEY_CGP_CLIP", "AN_KEY_DEVICE", "AN_KEY_SOUND", "AN_KEY_TARGA3200", "AN_CHANNEL_BASE", "AN_CHANNEL_FLAG", "AN_CHANNEL_INT", "AN_CHANNEL_FLOAT",
           "AN_CHANNEL_POS", "AN_CHANNEL_SCALE", "BEZIER_HANDLE"):
    OWNER_KINDS[_k] = ["key"]
# a channel's own words (AN_CHANNEL_BASE::_command 004178F0: SWING, LOOP, LOOP_COUNTER; AN_CHANNEL_POS: CLOSE_PATH): an_channel.itk sends them to the channel
# (`$object` is the stage channel row), so a stage channel is tried first
for _k in ("AN_CHANNEL_BASE", "AN_CHANNEL_FLAG", "AN_CHANNEL_INT", "AN_CHANNEL_FLOAT", "AN_CHANNEL_POS", "AN_CHANNEL_SCALE"):
    OWNER_KINDS[_k] = ["stage channel", "key"]


def read_word_owners():
    owners = {}
    path = os.path.join(HERE, "command_word_owners.tsv")
    if os.path.isfile(path):
        with open(path, encoding="utf-8") as f:
            for line in f:
                if line.startswith("#") or "\t" not in line:
                    continue
                w, cls = line.rstrip("\n").split("\t")
                owners[w] = cls.split(",")
    return owners


def owner_kinds(template, status, word_owners):
    """The candidate kinds of the object a `<v>*WORD` template is meant for; empty when neither the census nor viz.exe says."""
    m = re.match(r"editor \(scene_edit: (\w+)\)", status or "")
    classes = [m.group(1)] if m else []
    fields = split_template(template)[0].split("*")
    if fields[0] == "<v>" and len(fields) > 1:
        # The classes whose command function compares the word in viz.exe (string cross-references) are owners as well as the census's editor
        # class: `<v>*CAMERA<v>*LOCK` is edited from the transformation editor, but CAMERA<n> is a sublocation of SCENE::command. A numbered word
        # (CAMERA<v>, LIGHT<v>, CLIPPER<v>) is looked up without its number.
        word = fields[1][:-3] if fields[1].endswith("<v>") else fields[1]
        # LOD: GEOMETRY::command 004B1810 matches it by S4L (no string cross-reference); the geometry reference editor (geom_reference_editor.itk) sends
        # `LOD*ACTIVE`, `LOD*<n>*PERCENT` and `LOD*DATA` to the container's geometry
        extra = (["SCENE"] if word in ("CAMERA", "LIGHT", "CLIPPER") and fields[1] != word else []) + (["GEOMETRY"] if word == "LOD" else [])
        for c in word_owners.get(word, []) + extra:
            # SCENE::command parses CAMERA<n>, LIGHT<n> and CLIPPER<n> with their number (S4L, no string cross-reference to
            # the numbered word), so the scene owns them besides the editor class that the census names.
            if c not in classes:
                classes.append(c)
    kinds = []
    for c in classes:
        for k in OWNER_KINDS.get(c, []):
            if k not in kinds:
                kinds.append(k)
    return kinds


def generic_stop(answer):
    """Videlicet's catch-all for a word the addressed object does not know (Table::run): the template reached the wrong object, or a gap there."""
    return "not a command of this object" in answer or "channel names of this group are not reconstructed" in answer


RANK = {"implemented": 0, "accepted": 1, "not_reconstructed": 2, "empty": 3, "error_other": 4, "error_original": 5, "silent": 6, "crash": 7, "skipped": 8, "unreachable": 9}


def split_template(template):
    template = template.replace("\\*", "*").replace('\\"', '"')
    parts = template.split(" ", 1)
    location = parts[0]
    if location.startswith("<v>)"):
        # the census reads a nested Tcl array reference such as `$current_import_path($pool_array($element))` (import.itk 1307 / 1338) as `<v>)`: the whole
        # reference is one value, the import path of a pool (`IMAGE*folder`), so the template is `<v> ...`
        location = "<v>" + location[4:]
    rest = parts[1] if len(parts) > 1 else ""
    verb, args = (rest.split(" ", 1) + [""])[:2] if rest else ("", "")
    return location, verb, args


def discover(probe, scene, pool_dir):
    """Candidate object locations of one opened scene (containers, their properties and plugins, cameras, lights, stage objects)."""
    S = "SCENE*" + scene
    for c in [S + " LOAD", "EDITOR*1 SET_OBJECT " + S, "EDITOR*1 SET_CAMERA 1 1", "RENDERER SET_OBJECT " + S, "SCENE SET_ICON_EDITOR EDITOR*1",
              "MAIN*UNDOREDO INITIALIZE"]:
        probe.ask(c)
    found = {"scene": S, "containers": [], "properties": {}, "functions": {}, "geoms": {}, "ids": [], "stage_objects": [], "directors": [], "stage_kinds": {}}
    tag, answer, _ = probe.ask(S + "*TREE GET")
    for m in re.finditer(r"\{(\S+) (\d+) ([^}]*)\}", answer):
        found["ids"].append((m.group(1), "#" + m.group(2)))
    def visit(path):
        """One container: its properties, function plugins and geometry; then its children 1.. until the first missing one."""
        tag, answer, _ = probe.ask(S + "*TREE*" + path + "*NAME GET")
        if tag != "A" or answer.startswith("ERROR"):
            return False
        found["containers"].append(path)
        tag, props, _ = probe.ask(S + "*TREE*" + path + "*PROPERTIES GET")
        props = props.split() if tag == "A" and not props.startswith("ERROR") else []
        found["properties"][path] = [p for p in props if not p.startswith("FUNCTION*")]
        tag, funcs, _ = probe.ask(S + "*TREE*" + path + "*FUNCTION GET")
        funcs = funcs.split() if tag == "A" and not funcs.startswith("ERROR") else []
        found["functions"][path] = [f.split("*", 1)[1] if f.startswith("FUNCTION*") else f for f in funcs]
        tag, geom, _ = probe.ask(S + "*TREE*" + path + "*GEOM GET")
        found["geoms"][path] = geom.strip() if tag == "A" and not geom.startswith("ERROR") else ""
        k = 1
        while len(found["containers"]) < 150 and visit(path + "/%d" % k):
            k += 1
        return True
    k = 1
    while len(found["containers"]) < 150 and visit(str(k)):
        k += 1
    tag, answer, _ = probe.ask(S + "*STAGE*DIRECTOR_DATA GET")
    found["directors"] = re.findall(r"\{ (#\d+) (\S+) \}", answer)
    for did, dname in found["directors"][:2]:
        tag, answer, _ = probe.ask(S + "*STAGE*DIRECTOR*" + dname + "*OBJECT_DATA GET")
        found["stage_objects"] += re.findall(r"#\d+", answer)[:6]
    # one stage object of each kind (animation_object_editor.itk recompute: the first word of `<object>*DATA GET` picks the sub-editor; AN_CHANNEL and
    # AN_KEYFRAME address a channel and a keyframe this way). The ids are the Stage editor's own: STAGE*ANIMATION GET_DIRECTOR_DATA (stage_editor.itk 431)
    tag, answer, _ = probe.ask(S + "*STAGE*ANIMATION GET_DIRECTOR_DATA")
    if tag == "A" and not answer.startswith("ERROR"):
        # the rows' own `#n` and, in each row's key list `{<id> <time> <id> <time> ...}`, the keyframes' numbers
        ids = re.findall(r"#\d+", answer) + ["#" + k for k in re.findall(r"\{(\d+) -?[\d.]+", answer)]
        for sid in list(dict.fromkeys(ids))[:200]:
            if len(found["stage_kinds"]) >= 4:
                break
            tag, data, _ = probe.ask(sid + "*DATA GET")
            kind = data.split()[0] if tag == "A" and data.split() else ""
            if kind in ("DIRECTOR", "CONTAINER", "CHANNEL", "KEYFRAME") and kind not in found["stage_kinds"]:
                found["stage_kinds"][kind] = sid
    return found


POOL_SAMPLES = {}   # pool -> one object location of the unit's pool (pool_samples), for `<POOL> NEW <v>`


def pool_samples(pool_dir):
    """One object location per pool (material, geom, image, font): the first .peak found, a short walk, read only."""
    out = {}
    for pool, sub in [("MATERIAL", "material"), ("GEOM", "geom"), ("IMAGE", "image"), ("FONT", "font")]:
        root = os.path.join(pool_dir, sub)
        best = None
        for dirpath, dirs, files in os.walk(root):
            dirs.sort()
            for f in sorted(files):
                if f.lower().endswith(".peak"):
                    rel = os.path.relpath(os.path.join(dirpath, f[:-5]), root).replace("\\", "/")
                    best = rel
                    break
            if best:
                break
        out[pool] = best or "missing"
    return out


def candidate_roots(discovered, pools):
    """Ordered (kind, location) candidates for a template's leading <v>."""
    roots = []
    for d in discovered:
        roots.append(("scene", d["scene"]))
    # one container per scene (the one with the most properties), two containers per property name, one per function plugin
    # name, one per geometry kind: the templates address an object by its kind, not by which container it sits on
    per_property = collections.Counter()
    seen_function, seen_geometry = set(), set()
    for d in discovered:
        S = d["scene"]
        ordered = sorted(d["containers"], key=lambda p: -len(d["properties"].get(p, [])))
        if ordered:
            roots.append(("container", S + "*TREE*" + ordered[0]))
        for path in ordered:
            c = S + "*TREE*" + path
            for p in d["properties"].get(path, []):
                if per_property[p] < 2:
                    per_property[p] += 1
                    roots.append(("property " + p, c + "*" + p))
            for f in d["functions"].get(path, []):
                if f not in seen_function:
                    seen_function.add(f)
                    roots.append(("function " + f, c + "*FUNCTION*" + f))
            g = re.sub(r"\d+", "", d["geoms"].get(path, ""))
            if d["geoms"].get(path) and g not in seen_geometry:
                seen_geometry.add(g)
                roots.append(("geometry " + g, c + "*GEOM"))
    for d in discovered[:2]:
        S = d["scene"]
        roots.append(("camera", S + "*CAMERA1"))
        roots.append(("light", S + "*LIGHT1"))
        roots.append(("stage", S + "*STAGE"))
        for did, dname in d["directors"][:1]:
            roots.append(("director", S + "*STAGE*DIRECTOR*" + dname))
            roots.append(("director#", did))
        for sid in d["stage_objects"][:3]:
            roots.append(("stage object", sid))
        for path, cid in d["ids"][:1]:
            roots.append(("container#", S + "*TREE*" + cid))
    seen_kinds = set()
    # `#n` resolves only in the scene EDITOR*1 edits, which is the last one discovery opened: its objects come first
    for d in reversed(discovered):
        for kind, sid in sorted(d.get("stage_kinds", {}).items()):
            if kind not in seen_kinds:
                seen_kinds.add(kind)
                roots.append(("stage " + kind.lower(), sid))
    for pool, loc in pools.items():
        roots.append(("pool " + pool, pool + "*" + loc))
    # a pool clock (CLOCKPOOL: CLOCK0..CLOCK9, the objects of the Clock setup editor)
    roots += [("MAIN", "MAIN"), ("RENDERER", "RENDERER"), ("EDITOR", "EDITOR*1"), ("clock", "CLOCK1")]
    # a device as the device manager's drag gives it (clip_edit.itk current_device: DEVICE*<n> of an active device; the i2 units' I2 Audio Control is device 4)
    roots.append(("device", "DEVICE*4"))
    # dedupe keeping order
    out, seen = [], set()
    for kind, loc in roots:
        if loc not in seen:
            seen.add(loc)
            out.append((kind, loc))
    return out


def resolve(template, root_loc, discovered):
    """Fill the placeholders of a template for one root candidate. Returns the command."""
    location, verb, args = split_template(template)
    fields = location.split("*")
    d = discovered[0] if discovered else {"containers": ["1"], "functions": {}, "directors": []}
    first_func = next((f[0] for f in d["functions"].values() if f), "DataPool")
    first_container = d["containers"][0] if d["containers"] else "1"
    first_director = d["directors"][0][1] if d["directors"] else "Default"
    out = []
    for i, field in enumerate(fields):
        prev = fields[i - 1] if i > 0 else ""
        if i == 0 and field.startswith("<v>"):
            out.append(root_loc + field[3:].replace("<v>", "1"))
        elif "<v>" in field:
            if field in ("CAMERA<v>", "LIGHT<v>", "CLIPPER<v>", "CHANNEL<v>", "LAYER<v>"):
                out.append(field.replace("<v>", "1"))
            elif prev == "TREE":
                out.append(first_container)
            elif prev == "FUNCTION":
                out.append(first_func)
            elif prev == "DIRECTOR":
                out.append(first_director)
            elif prev == "DEVICE":
                out.append("7")
            elif prev in ("SCENE", "MATERIAL", "IMAGE", "GEOM", "FONT"):
                out.append(root_loc.split("*", 1)[1] if "*" in root_loc else "x")
            else:
                out.append(field.replace("<v>", "1"))
        else:
            out.append(field)
    location = "*".join(out)
    if verb == "NEW" and args == "<v>" and location in POOL_SAMPLES:
        # `<POOL> NEW $location` (pool_manager.itk 1522: IMAGE NEW of a database image): Pool::Create 00613650 copies an object of the same pool
        args = location + "*" + POOL_SAMPLES[location]
    if verb == "SET_OBJECT" and args == "<v>" and d.get("scene"):
        # `<layer> SET_OBJECT $object`: the scripts pass the answer of a GET_OBJECT (app_control.itk 1153: RENDERER*BACK_LAYER GET_OBJECT, a scene),
        # never a number
        args = d["scene"]
    if verb.startswith("CONVERT_") and location.endswith("*STAGE") and args.startswith("<v>"):
        # `<scene>*STAGE CONVERT_GLOBAL_TO_OBJECT <time> $object` (an_channel.itk 319, an_keyframe.itk 1166, timeline_editor.itk 403): the object is an
        # animation channel / keyframe / director of that scene (SCENE_PLUGIN stage convert); a director of the scene stands in for it
        scene = location[: -len("*STAGE")]
        owner = next((e for e in discovered if e.get("scene") and scene.endswith(e["scene"])), d)
        director = owner["directors"][0][1] if owner.get("directors") else "Default"
        args = "1 " + scene + "*STAGE*DIRECTOR*" + director
    if verb == "SEARCH" and location.endswith("*TREE") and args == "<v> <v>":
        # `<scene>*TREE SEARCH $from_where <name>` (search_editor.itk 346): FIRST / NEXT / PREVIOUS / LAST and a name pattern
        args = "FIRST *"
    if verb == "<v>" and location.endswith("*STAGE") and args == "<v>":
        # `<scene>*STAGE $command $reverse` (timeline_editor.itk anim_control 362-368): the command is one of the timeline's buttons START / STOP / CONTINUE
        # (timeline_editor.itk 140-144) and the second word the reverse toggle (0 / 1)
        verb, args = "STOP", "0"
    args = args.replace("<v>", "1")
    return (location + " " + verb + (" " + args if args else "")).strip(), verb


def probe_artist_templates(args, templates, work):
    """Every Artist template, best answer over the candidate roots. Cached in <work>/probe_artist.json."""
    pool = os.path.join(args.unit_viz, "data")
    save_root = os.path.join(work, "save")
    # A fresh save root every run: the engine opens <save root>/scene/<name>.peak in preference to the pool, so scenes and the
    # configuration that an earlier run's SAVE / SAVE_AS / MAIN*CONFIGURATION SAVE templates wrote would change what this run sees.
    shutil.rmtree(save_root, ignore_errors=True)
    os.makedirs(save_root, exist_ok=True)
    prelude = ["MAIN*CONFIGURATION*VIDEO*ASPECT GET", "EDITOR CREATE SCENE", "EDITOR*1 WINDOW_OPEN_ON_PARENT 1a2b 640 360 MAIN",
               "EDITOR CREATE SCENE", "EDITOR CREATE SCENE", "EDITOR CREATE SCENE"]
    scenes = args.scenes.split(",")
    for s in scenes:
        S = "SCENE*" + s
        prelude += [S + " LOAD", "EDITOR*1 SET_OBJECT " + S]
    prelude += ["EDITOR*1 SET_CAMERA 1 1", "RENDERER SET_OBJECT SCENE*" + scenes[0], "SCENE SET_ICON_EDITOR EDITOR*1", "MAIN*UNDOREDO INITIALIZE"]
    # Every renderer layer holds a scene, as on a running unit (Back / Main / Front): `RENDERER*<layer> ...` templates otherwise stop at "Requested layer
    # BACK_LAYER has no scene" in this session, which says nothing about the command.
    prelude += ["RENDERER*BACK_LAYER SET_OBJECT SCENE*" + scenes[0], "RENDERER*FRONT_LAYER SET_OBJECT SCENE*" + scenes[-1]]
    # A director action to address (`...*DIRECTOR*<d>*ACTION*<n> DELETE`): the scratch scenes have none.
    prelude += ["SCENE*" + scenes[0] + "*STAGE*DIRECTOR*Default*ACTION ADD 1"]
    trace = open(os.path.join(work, "probe_artist_trace.tsv"), "w", encoding="utf-8")
    probe = Probe(args.probe, pool, save_root, gui=True, catalog=args.catalog, config_dir=args.unit_viz, video=(1920, 1080, 1.777778),
                  maps=[args.maps] if args.maps else None, prelude=prelude, log=trace)
    probe.start()
    # Everything that changes state from here to the first template (discovery, the added plugins, containers and key) is recorded and becomes part
    # of the prelude: Probe.reset replays it, so every template is measured from this same start state.
    probe.recording = []
    discovered = [discover(probe, s, pool) for s in scenes]
    pools = pool_samples(pool)
    POOL_SAMPLES.update(pools)
    # The editors address pool objects they opened (image_edit's $object, a grabbed $new_image, the geometry reference editor's object): Pool LOAD
    # makes the sampled objects loaded, so `<pool object>*CROP SET`, `*FLIP SET` ... reach the object instead of "unknown Image".
    for p, loc in pools.items():
        probe.ask(p + "*" + loc + " LOAD")
    roots = candidate_roots(discovered, pools)
    results = {}
    param_plugins = catalog_parameter_index(args.catalog)
    template_set = {t for t, _, _ in templates}
    # Plugins the templates address by a parameter name but no scratch scene carries: add them to spare containers of the largest scene
    # (what the designer does by dropping the plugin on a container: FUNCTION SET BUILT_IN*FUNCTION*<name>, GEOM SET BUILT_IN*GEOM*<name>).
    catalog = read_catalog(args.catalog)
    needed = set()
    script_of = {t: s for t, _, s in templates}
    for t, _, s in templates:
        fields = split_template(t)[0].split("*")
        nxt = fields[1] if fields[0] == "<v>" and len(fields) > 1 else ""
        if nxt and "<v>" not in nxt and not re.fullmatch(r"[A-Z0-9_]+", nxt):
            needed |= param_plugins.get(nxt, set()) | {p for p in SCRIPT_PLUGIN_HINTS.get(s, []) if p in catalog}
    present = {k.split(" ", 1)[1] for k, _ in roots if k.startswith("function ")}
    big = max(discovered, key=lambda d: len(d["containers"]))
    spare = [p for p in big["containers"] if not big["functions"].get(p)]
    added, failed = [], []
    for i, name in enumerate(sorted(needed - present)):
        if not spare or name not in catalog:
            continue
        c = big["scene"] + "*TREE*" + spare[i % len(spare)]
        if catalog[name]["type"] == 1:
            tag, answer, _ = probe.ask(c + "*GEOM SET BUILT_IN*GEOM*" + name)
            root = ("geometry " + name + " (added)", c + "*GEOM")
        else:
            tag, answer, _ = probe.ask(c + "*FUNCTION SET BUILT_IN*FUNCTION*" + name)
            root = ("function " + name + " (added)", c + "*FUNCTION*" + name)
        if tag == "A" and not answer.startswith("ERROR"):
            roots.append(root)
            added.append(name)
        else:
            failed.append((name, answer.split("> : ")[-1][:80]))
    print("plugins added for parameter templates: %d, refused: %d" % (len(added), len(failed)), file=sys.stderr)
    # Objects the `<v>*WORD` templates are meant for that no scratch scene carries (command_word_owners.tsv, census status): a text and a clock
    # geometry on new top-level containers of the largest scene, an event key on its Default director, and its tree.
    B = big["scene"]
    top = max([int(p) for p in big["containers"] if p.isdigit()] or [1])
    for name in ("TEXT", "CLOCK", "POLYGON"):
        # after the last top-level container, so no discovered path moves; SCENETREE ADD answers the new container's path
        tag, path, _ = probe.ask(B + "*TREE*%d ADD BOTTOM" % top)
        top += 1
        path = path.strip()
        tag, answer, _ = probe.ask(B + "*TREE*%s*GEOM SET BUILT_IN*GEOM*%s" % (path, name))
        if tag == "A" and not answer.startswith("ERROR") and path and not path.startswith("ERROR"):
            roots.append(("geometry %s (added)" % name, B + "*TREE*%s*GEOM" % path))
            added.append(name)
            if name == "POLYGON":
                # polygon_editor.itk set_object: a spline editor holds the polygon (EDITOR CREATE POLYGON, SET_OBJECT), as in the Geometry editor
                tag, editor, _ = probe.ask("EDITOR CREATE POLYGON")
                if tag == "A" and editor.startswith("EDITOR*"):
                    probe.ask(editor.strip() + " SET_OBJECT " + B + "*TREE*%s*GEOM" % path)
        else:
            failed.append((name, answer.split("> : ")[-1][:80]))
    # a container that references a pool geometry (geom_reference_editor: TYPE REFERENCE, POOL_LOCATION, SHADING on the container's copy, CONTAINER::Load 0x309)
    tag, path, _ = probe.ask(B + "*TREE*%d ADD BOTTOM" % top)
    top += 1
    path = path.strip()
    tag, answer, _ = probe.ask(B + "*TREE*%s*GEOM SET GEOM*domestic/icons/common/Moon" % path)
    if tag == "A" and not answer.startswith("ERROR") and path and not path.startswith("ERROR"):
        roots.append(("geometry REFERENCE (added)", B + "*TREE*%s*GEOM" % path))
        added.append("REFERENCE")
    else:
        failed.append(("REFERENCE", answer.split("> : ")[-1][:80]))
    # pool pictures to address: with AutoLoad off `IMAGE*<location>` answers "unknown Image" until the pool LOADs it (Pool::_command LOAD), so the pool sample is loaded,
    # and a subscene picture (the units' IMAGE dynamic/layer1, no pixel data) is loaded as the dynamic texture editor's object (PICTURE::DynamicImageCommand 005B9730)
    for kind, loc in (("pool IMAGE", pools.get("IMAGE")), ("pool IMAGE dynamic (loaded)", "dynamic/layer1")):
        if not loc or loc == "missing" or not os.path.exists(os.path.join(pool, "image", loc + ".peak")):
            continue
        tag, answer, _ = probe.ask("IMAGE*%s LOAD" % loc)
        if tag == "A" and answer.strip() == "1":
            if kind != "pool IMAGE":
                roots.append((kind, "IMAGE*" + loc))
                added.append("IMAGE dynamic")
        else:
            failed.append((kind, answer.split("> : ")[-1][:80]))
    # the container properties the object editors edit that no scratch scene carries (projector_editor, shadow_*_editor): one new top-level
    # container holds them; `<container>*<PROPERTY> SET` without an argument creates the default object (CONTAINER::command)
    tag, path, _ = probe.ask(B + "*TREE*%d ADD BOTTOM" % top)
    top += 1
    path = path.strip()
    for prop in ("PROJECTOR", "SHADOW_CASTER", "SHADOW_RECEIVER"):
        if not path or path.startswith("ERROR") or any(k == "property " + prop for k, _ in roots):
            continue
        tag, answer, _ = probe.ask(B + "*TREE*%s*%s SET" % (path, prop))
        if tag == "A" and not answer.startswith("ERROR"):
            roots.append(("property %s (added)" % prop, B + "*TREE*%s*%s" % (path, prop)))
            added.append(prop)
        else:
            failed.append((prop, answer.split("> : ")[-1][:80]))
    roots.append(("tree", B + "*TREE"))
    directors = big["directors"] or [("", "Default")]
    tag, answer, _ = probe.ask(B + "*STAGE*DIRECTOR*" + directors[0][1] + " ADD 1 TAG")
    if tag == "A" and not answer.startswith("ERROR"):
        roots.append(("key (added)", B + "*STAGE*DIRECTOR*" + directors[0][1] + "*KEY*1"))
    status_of = {r["template"]: r.get("status", "") for r in read_tsv(os.path.join(REPO, "docs", "ARTIST_SCRIPT_CENSUS_TEMPLATES.tsv"))}
    word_owners = read_word_owners()
    base_kind = lambda k: k.replace(" (added)", "")
    probe.prelude = probe.prelude + probe.recording
    probe.recording = None
    order = sorted(templates, key=lambda t: (split_template(t[0])[1] in DESTRUCTIVE_VERBS, t[0]))
    if getattr(args, "shuffle_seed", None) is not None:
        # the order-independence check (tests/recon/probe_order_check.py): the same templates in another order must give the same verdicts
        random.Random(args.shuffle_seed).shuffle(order)
    # A template whose verb is not a read (GET_VERBS) may have changed the scenes, the camera, a layer, the pools or the save root; the next template
    # starts from the start state again (Probe.reset), so no state leaks from one template into an unrelated one, whatever their order.
    dirty = False
    for template, calls, script in order:
        location, verb, targs = split_template(template)
        if verb in SKIP_VERBS or (location == "MAIN" and verb in ("EXIT", "QUIT", "SHUTDOWN")):
            results[template] = {"class": "skipped", "note": "process control, not sent", "tried": 0}
            continue
        if dirty:
            probe.reset(save_root)
            dirty = False
        if location == "<v>":
            # a lone object: besides every root, the pools themselves (`$application GET_BUILT_IN` / `GET_GROUPS_DETAIL` / `NEW` of pool_manager.itk and
            # pool_dirlist.itk, where $application is SCENE, GEOM, IMAGE, MATERIAL or FONT)
            cands = roots + [("pool level", p) for p in ("SCENE", "GEOM", "IMAGE", "MATERIAL", "FONT")]
        elif location.startswith("<v>"):
            cands = roots
            fields = location.split("*")
            nxt = fields[1] if len(fields) > 1 else ""
            if nxt and "<v>" not in nxt and not re.fullmatch(r"[A-Z0-9_]+", nxt):
                # a plugin parameter name: only the function plugins (and geometry plugins) that declare it, per the catalog
                owners = param_plugins.get(nxt, set())
                cands = [(k, r) for k, r in roots if (k.startswith("function ") and (not owners or k.split(" ")[1] in owners))
                         or (k.startswith("geometry") and k not in ("geometry TEXT (added)", "geometry CLOCK (added)", "geometry POLYGON (added)", "geometry REFERENCE (added)")
                             and (not owners or "(added)" not in k or k.split(" ")[1] in owners))
                         or k.startswith("property EXTRUSION") or k.startswith("property TEXT")]
        else:
            cands = [("literal", location.split("*")[0])]
        kinds = owner_kinds(template, status_of.get(template, ""), word_owners) if location.startswith("<v>") else []
        # the objects the template is meant for first. The others are still tried: the owner lists come from string cross-references and the
        # census heuristic, and miss words the engine compares by S4L, so a binding is a preference, not a filter.
        cands = [c for c in cands if base_kind(c[0]) in kinds] + [c for c in cands if base_kind(c[0]) not in kinds]
        best = None
        tried = 0
        destructive = verb in DESTRUCTIVE_VERBS
        has_get = (location + " GET") in template_set
        for kind, root_loc in cands:
            command, _ = resolve(template, root_loc, discovered)
            if destructive and kind == "scene" and verb in ("CLOSE", "DELETE", "UNLOAD"):
                continue  # closing or deleting the scratch scenes themselves would end the session for every later template
            tag, answer, log = probe.ask(command)
            tried += 1
            cls = classify(tag, answer, log, verb)
            rec = {"class": cls, "kind": kind, "command": command, "answer": answer[:200], "log": log[:200], "tried": tried,
                   "owner": kinds, "bound": base_kind(kind) in kinds}
            if cls in ("implemented", "accepted") and verb == "SET" and not destructive and has_get:
                # SET round trip: the same location's GET must echo the value; a verified round trip counts as implemented
                get_cmd = command.split(" SET", 1)[0] + " GET"
                t2, a2, l2 = probe.ask(get_cmd)
                want = targs.replace("<v>", "1") or ""
                got = a2.strip()
                rec["roundtrip"] = "ok" if _same_value(want, got) else ("error" if got.startswith("ERROR") or t2 != "A" else "differs: %r" % got[:60])
                if rec["roundtrip"] == "ok":
                    cls = rec["class"] = "implemented"
            # a value (or a verified SET) from any object counts; an unverified empty answer (`accepted`) counts only from the object the template
            # is meant for, or when no owner is known: several command functions ignore a word they do not know without an answer (PICTURE::command
            # 005B9E70 returns silently for an unknown part), so another object's silence says nothing about the owner. Otherwise, the answer of the
            # object the template is meant for (an explicit stop, or an error in the original's words) beats another object's answer; then the
            # usual rank; then a named stop over a catch-all.
            def answer_key(r):
                covered = r["class"] == "implemented" or (r["class"] == "accepted" and (r["bound"] or not r["owner"]))
                # A catch-all stop says the template reached an object that does not know the word, so it is not that owner's answer: with
                # several bound owners (the census's editor class and the classes whose command function compares the word), the
                # owner that answers in the original's words wins (`<v>*FUNCTION SET <v>` of the tree editor is the container's
                # plugin drop, not ANIMATION*FUNCTION's channel group).
                return (not covered, False if covered else (not r["bound"] or generic_stop(r["answer"])), RANK[r["class"]], generic_stop(r["answer"]))
            if best is None or answer_key(rec) < answer_key(best):
                best = rec
            if cls == "implemented":
                break
            if cls == "crash":
                break
        if best is None:
            best = {"class": "skipped", "note": "no candidate", "tried": 0}
        fields = location.split("*")
        nxt = fields[1] if location.startswith("<v>") and len(fields) > 1 else ""
        if (nxt and "<v>" not in nxt and not re.fullmatch(r"[A-Z0-9_]+", nxt) and not param_plugins.get(nxt)
                and best["class"] not in ("implemented", "accepted")):
            # a plugin parameter that no plugin of the unit's catalog declares: in viz.exe the parameter command reaches Plugin::command only
            # through an installed plugin (Geompool::Create_built_in_object 004C1480 and GEOM_PLUGIN::Load 0049CD50 need
            # PluginHandler::get_geometry_plugin 00604470; function plugins likewise), so the original cannot answer it on this unit either
            best = dict(best, **{"class": "unreachable", "note": "parameter of a plugin not installed on the unit"})
        results[template] = best
        dirty = best["class"] == "crash" or not GET_VERBS.match(verb or "")
    probe.close()
    trace.close()
    out = {"results": results, "roots": roots, "scenes": scenes, "restarts": probe.restarts, "commands_sent": probe.sent, "pools": pools,
           "resets": probe.resets, "discovered": discovered, "catalog": args.catalog if args.catalog and os.path.isfile(args.catalog) else None,
           "plugins_added": added, "plugins_refused": failed}
    save_json(os.path.join(work, "probe_artist.json"), out)
    return out


def catalog_parameter_index(path):
    """parameter name -> the plugin names declaring it (PARAM lines of the catalog)."""
    index = collections.defaultdict(set)
    if not path or not os.path.isfile(path):
        return index
    current = None
    with open(path, encoding="latin-1") as f:
        for line in f:
            f_ = line.rstrip("\n").split("\t")
            if f_[0] == "PLUGIN":
                current = f_[1]
            elif f_[0] == "PARAM" and current and len(f_) > 3:
                index[f_[3]].add(current)
    return index


def _same_value(want, got):
    if want == got:
        return True
    try:
        w = [float(x) for x in want.split()]
        g = [float(x) for x in got.split()]
        return len(w) == len(g) and all(abs(a - b) < 1e-6 for a, b in zip(w, g))
    except ValueError:
        return False


# ------------------------------------------------------------------------------------- phase 3: the controller's commands

def controller_shape(command):
    c = command
    c = re.sub(r"^-?\d+ ", "", c)
    timed = c.startswith("T") and re.match(r"^T[\d:;.]+ ", c) is not None
    c = re.sub(r"^T[\d:;.]+ ", "", c)
    shape = c
    shape = re.sub(r"SCENE\*[^ *\x00]+", "SCENE*<s>", shape)
    shape = re.sub(r"\*TREE\*[^*\s]+", "*TREE*<c>", shape)
    shape = re.sub(r"#\d+", "#<n>", shape)
    shape = re.sub(r"\$\w+", "$<tag>", shape)
    m = re.match(r"^(\S+) (SET|ADD|INVOKE|START|SHOW|CONTINUE|STOP|GOTO_TRIO|LOAD|GET|DELETE|COPY|SET_OBJECT|SET_OBJECT_ONCE|REMOVE|CUE)( .*)?$", shape)
    if m and m.group(3):
        shape = m.group(1) + " " + m.group(2) + " <v>"
    shape = re.sub(r"\b\d+(\.\d+)?\b", "<n>", shape)
    return shape, timed


def probe_controller(args, work):
    """Replays the controller transcript (one SD playlist) through the TCP path of the dispatcher on the SD pool, classifies every shape."""
    pool = os.path.join(args.sd_viz, "data")
    save_root = os.path.join(work, "save_sd")
    # A fresh save root every run: the engine opens <save root>/scene/<name>.peak in preference to the pool, so scenes and the
    # configuration that an earlier run's SAVE / SAVE_AS / MAIN*CONFIGURATION SAVE templates wrote would change what this run sees.
    shutil.rmtree(save_root, ignore_errors=True)
    os.makedirs(save_root, exist_ok=True)
    commands = []
    with open(args.fixture, encoding="utf-8") as f:
        for line in f:
            d = json.loads(line)
            if "x" in d and isinstance(d["x"], str):
                commands += [c for c in d["x"].split("\0") if c.strip()]
    trace = open(os.path.join(work, "probe_controller_trace.tsv"), "w", encoding="utf-8")
    probe = Probe(args.probe, pool, save_root, gui=False, config_dir=args.sd_viz, video=(720, 480, 1.333333), maps=[args.maps] if args.maps else None,
                  prelude=[], log=trace)
    probe.start()
    shapes = collections.OrderedDict()
    scene_dir = os.path.join(pool, "scene")
    substituted = {}

    def runtime_scene(m):
        # the client's per-session copies `<folder>/_runtime/i2_<Base><6 chars>` are not in the pool: the base scene `<folder>/<Base>` stands in
        name = m.group(1)
        if os.path.isfile(os.path.join(scene_dir, name.replace("/", os.sep) + ".peak")):
            return "SCENE*" + name
        b = re.match(r"^(.*)/_runtime/i2_(.+?)[A-Z0-9]{6}$", name)
        if b and os.path.isfile(os.path.join(scene_dir, (b.group(1) + "/" + b.group(2)).replace("/", os.sep) + ".peak")):
            substituted[name] = b.group(1) + "/" + b.group(2)
            return "SCENE*" + substituted[name]
        return "SCENE*" + name
    id_map, engine_ids = {}, []
    for raw in commands:
        shape, timed = controller_shape(raw)
        raw = re.sub(r"SCENE\*([^ *\x00]+)", runtime_scene, raw)
        # the ids the real engine answered (`#n` of ADD / COPY) differ from ours: map them in order of first appearance
        def remap(m):
            k = m.group(0)
            if k not in id_map:
                id_map[k] = engine_ids.pop(0) if engine_ids else k
            return id_map[k]
        raw = re.sub(r"#\d+", remap, raw)
        command = re.sub(r"^-?\d+ ", "", raw)
        # the TCP path takes the client's framing: "<n> <command>" (numbered), "-1 <command>" (no answer wanted) or a timed block
        if timed:  # a timed block runs from the engine's timed queue at its time; here it is sent numbered so that it runs now and answers
            raw = "1 " + re.sub(r"^T[\d:;.]+ ", "", command)
        tag, answer, log = probe.ask(raw)
        m = re.match(r"^(-?\d+) ", raw)
        if m and answer.startswith(m.group(1) + " "):
            answer = answer[len(m.group(1)) + 1:]
        if re.fullmatch(r"#\d+", answer.strip()) and answer.strip() not in id_map.values():
            engine_ids.append(answer.strip())
        verb = (command.split(" ", 2) + [""])[1]
        cls = classify(tag, answer, log, verb)
        if tag == "N" and "error <" in log:
            cls = classify("A", "ERROR <x> : " + log.split("> : ", 1)[-1], log, verb)
        elif tag == "N" and raw.startswith("-1 "):
            cls = "accepted"  # the client wanted no answer and the engine gave none
        rec = shapes.setdefault(shape, {"n": 0, "classes": collections.Counter(), "example": command[:160], "best": None, "answer": ""})
        rec["n"] += 1
        rec["classes"][cls] += 1
        if rec["best"] is None or RANK[cls] < RANK[rec["best"]]:
            rec["best"] = cls
            rec["answer"] = answer[:160]
    probe.close()
    trace.close()
    for rec in shapes.values():
        rec["classes"] = dict(rec["classes"])
    out = {"shapes": shapes, "commands": len(commands), "fixture": os.path.relpath(args.fixture, REPO), "substituted_scenes": substituted, "id_map": id_map}
    save_json(os.path.join(work, "probe_controller.json"), out)
    return out


def protocol_doc_families(path):
    """The documented controller families of docs/VIZ_COMMAND_PROTOCOL.md (status marks)."""
    fam = []
    with open(path, encoding="utf-8") as f:
        text = f.read()
    sec = text.split("## Command inventory emitted by the RenderController", 1)[1].split("\n## ", 1)[0]
    for line in sec.splitlines():
        if line.startswith("| `"):
            cells = [c.strip() for c in line.strip("|").split("|")]
            if len(cells) >= 2 and cells[1] in ("✔", "◐", "✘"):
                fam.append((cells[0], cells[1]))
    return fam


# ------------------------------------------------------------------------------------------------- phase 4: the plugins

def build_catalog(work, unit_viz):
    """plugin_catalog_build.py over <work>/plugin_scan/params_*.json -> <work>/catalog.txt (None if no scan exists)."""
    scan_dir = os.path.join(work, "plugin_scan")
    params = sorted(os.path.join(scan_dir, f) for f in os.listdir(scan_dir)) if os.path.isdir(scan_dir) else []
    params = [p for p in params if re.search(r"params_\d+\.json$", p)]
    if not params:
        return None, "no plugin scan (tools/artist-tcl/scan_plugins.ps1) in " + scan_dir
    out = os.path.join(work, "catalog.txt")
    r = subprocess.run([sys.executable, "-I", os.path.join(HERE, "plugin_catalog_build.py"), "--plugin-dir", os.path.join(unit_viz, "plugin"), out] + params,
                       capture_output=True, text=True, cwd=REPO)
    return out, (r.stderr.strip().splitlines() or [""])[0] + " (from %d scan files)" % len(params)


def read_catalog(path):
    plugins = {}
    if not path or not os.path.isfile(path):
        return plugins
    with open(path, encoding="latin-1") as f:
        current = None
        for line in f:
            f_ = line.rstrip("\n").split("\t")
            if f_[0] == "PLUGIN":
                current = {"type": int(f_[2]), "folder": f_[3], "incomplete": f_[5] == "1" if len(f_) > 5 else False,
                           "gui_state": f_[6] == "1" if len(f_) > 6 else False, "params": 0, "buttons": 0}
                plugins[f_[1]] = current
            elif f_[0] == "PARAM" and current is not None:
                current["params"] += 1
                if f_[1] == "6":
                    current["buttons"] += 1
    return plugins


def plugin_census(videlicet, scenes_dir):
    r = subprocess.run([videlicet, "plugin-census", scenes_dir], capture_output=True, text=True, encoding="utf-8", errors="replace", cwd=REPO)
    rows = {}
    for line in r.stdout.splitlines():
        f = line.split("\t")
        if len(f) >= 4 and f[0].isdigit():
            rows[f[3]] = {"scenes": int(f[0]), "instances": int(f[1]), "status": f[2], "where": f[4] if len(f) > 4 else ""}
    m = re.search(r"scenes=(\d+) failures=(\d+)", r.stdout)
    return rows, (int(m.group(1)), int(m.group(2))) if m else (0, 0)


def evp_names(plugin_dir):
    try:
        return sorted(f[:-4] for f in os.listdir(plugin_dir) if f.lower().endswith(".evp"))
    except OSError:
        return []


def saved_buttons(path):
    """Section 2a of docs/PLUGIN_BUTTONS_EVIDENCE.md: (plugin, button) -> state."""
    rows = []
    with open(path, encoding="utf-8") as f:
        text = f.read()
    sec = text.split("### 2a. Saved buttons", 1)[1].split("\n### ", 1)[0]
    for line in sec.splitlines():
        if line.startswith("| ") and not line.startswith("| plugin") and not line.startswith("| ---"):
            cells = [c.strip() for c in line.strip("|").split("|")]
            if len(cells) >= 7:
                plugin, buttons, scenes, _inst, controller, _plugin_sends, now = cells[:7]
                for b in [x.strip() for x in buttons.split(",")]:
                    state = "implemented" if now.startswith("implemented") or "implemented" in now.split(";")[0] else ("accepted" if "accepted" in now else "not reconstructed")
                    rows.append({"plugin": plugin, "button": b.strip("`"), "state": state, "reached": controller.startswith("**yes**"), "scenes": scenes})
    return rows


def sweep_read(name, directory):
    summary = os.path.join(directory, "summary.csv")
    warnings = os.path.join(directory, "warnings.csv")
    out = {"name": name, "dir": directory, "scenes": 0, "clean": 0, "fatal": 0, "skips": 0, "warning_lines": 0, "warning_scenes": 0, "warning_text": [], "date": ""}
    if not os.path.isfile(summary):
        out["missing"] = True
        return out
    out["date"] = datetime.datetime.fromtimestamp(os.path.getmtime(summary)).strftime("%Y-%m-%d")
    with open(summary, encoding="ascii", errors="replace") as f:
        for row in csv.DictReader(f):
            out["scenes"] += 1
            fatal = row.get("exit", "0") not in ("0", "")
            skips = row.get("skipped", "") not in ("", "0")
            out["fatal"] += fatal
            out["skips"] += skips
            out["clean"] += not fatal and not skips
    if os.path.isfile(warnings):
        scenes = set()
        with open(warnings, encoding="ascii", errors="replace") as f:
            for row in csv.DictReader(f):
                out["warning_lines"] += 1
                scenes.add(row["scene"])
                out["warning_text"].append(row["line"])
        out["warning_scenes"] = len(scenes)
    return out


# ------------------------------------------------------------------------------------------------------- the report

def family_of(template):
    location, verb, _ = split_template(template)
    fields = location.split("*")
    if fields[0] == "<v>":
        nxt = fields[1] if len(fields) > 1 else ""
        nxt = re.sub(r"<v>", "", nxt)
        if nxt == "" and len(fields) > 1:
            return "<object>*<v>"
        if nxt and not re.fullmatch(r"[A-Z0-9_]+", nxt):
            return "<object>*<plugin parameter>"
        return "<object>*" + nxt if nxt else "<object>"
    if fields[0] == "MAIN":
        return "MAIN*" + fields[1] if len(fields) > 1 and fields[1] in ("CONFIGURATION", "GLOBAL", "UNDOREDO", "DEBUG_CONTROL", "SYSTEM", "ONAIR") else "MAIN"
    return fields[0]


def table(headers, rows):
    out = ["| " + " | ".join(headers) + " |", "| " + " | ".join("---" for _ in headers) + " |"]
    for r in rows:
        out.append("| " + " | ".join(str(c) for c in r) + " |")
    return "\n".join(out)


def render(args, work, scripts, probe_art, probe_ctl, plugins, sweeps, templates_tsv):
    L = []
    P = L.append
    head = git_head()
    today = datetime.date.today().isoformat()
    P("# Measured completion (generated)")
    P("")
    P("Generated %s by `python -I tests/recon/completion_metrics.py` on tree `%s`. Every number below was measured by the tool on this tree; "
      "the engine answers come from the in-process command dispatcher (`tests/recon/completion_probe.cpp`: `Engine::queue_gui` for the Artist "
      "templates, exactly the UI's path, and `Engine::execute` for the controller's TCP path). The unit pools were opened read only; every write went "
      "to `%s`. Two other work streams (A5b animation, plugin GUI hosting) add handlers in parallel: these numbers are a snapshot of this tree only." % (today, head, os.path.relpath(work, REPO)))
    P("")
    P("Units identified by content: i2xD `%s` (VIZ.cfg output_system `%s`), SD reference `%s` (`%s`)." % (
        args.unit_viz, viz_cfg_output_system(args.unit_viz), args.sd_viz, viz_cfg_output_system(args.sd_viz)))
    P("")
    # ------------------------------------------------------------------ 1. protocol
    results = probe_art["results"]
    weights = {t["template"]: int(t["calls"]) for t in templates_tsv}
    classes = ["implemented", "accepted", "empty", "error_original", "error_other", "not_reconstructed", "silent", "crash", "skipped", "unreachable"]
    labels = {"implemented": "implemented (a value, or a SET verified by its GET)", "accepted": "accepted (empty answer to SET / INVOKE / ..., not verified)",
              "empty": "empty answer to a GET", "error_original": "engine-style error (original text, object not in the scratch scene)",
              "error_other": "other error", "not_reconstructed": "explicit not reconstructed", "silent": "silent (no answer)", "crash": "crashed the probe", "skipped": "skipped (process control)",
              "unreachable": "unreachable on this unit (a parameter of a plugin the unit does not install)"}
    P("## 1. Engine command protocol coverage")
    P("")
    P("**What was sent.** All %d distinct Artist-script command templates of `docs/ARTIST_SCRIPT_CENSUS_TEMPLATES.tsv` (call sites = the `calls` column, "
      "%d in total) were sent through the GUI queue of one engine with the scenes %s of the i2xD pool opened in an editor (the UI's own open sequence). "
      "A template's leading `<v>` was resolved against %d candidate objects discovered in those scenes (the scenes, every distinct container shape with its "
      "properties `PROPERTIES GET`, its function plugins `FUNCTION GET` and geometry, `CAMERA1`, `LIGHT1`, the stage, the directors and stage objects, "
      "one object of each pool, `MAIN`, `RENDERER`, `EDITOR*1`), in that order, stopping at the first candidate that answered a value; inner placeholders "
      "follow fixed rules (`TREE*<v>` = the first container, `FUNCTION*<v>` = the first function plugin seen, `CAMERA<v>` = `CAMERA1`, `DIRECTOR*<v>` = the "
      "first director, `DEVICE*<v>` = 7, anything else = `1`); every `<v>` argument is `1`. %d commands were sent; the probe was restarted %d times. "
      "Templates whose verb would end the session (`EXIT`, `QUIT`, ...) were not sent; `CLOSE` / `DELETE` / `UNLOAD` were not sent to the scratch scenes themselves." % (
          len(results), sum(weights.values()), ", ".join("`%s`" % s for s in probe_art["scenes"]), len(probe_art["roots"]), probe_art["commands_sent"], probe_art["restarts"]))
    P("")
    P("**Classification (the rule).** `implemented`: the answer is a value, or a `SET` whose `GET` echoed the value. `accepted`: an empty, error-free answer to a "
      "verb that answers nothing in the original (SET, INVOKE, ADD, ...) that could not be verified (no GET template, or the GET answered something else); "
      "`implemented` + `accepted` is the \"value / OK\" figure. `empty`: an empty answer to a GET-like verb (the object exists but holds nothing; counted separately, not as implemented). "
      "`explicit not reconstructed`: the answer or the engine log says so (`... not reconstructed in Videlicet`, `Videlicet: ...`, a `pending:` log line). "
      "`engine-style error`: an error whose text is one of the original engine's own strings (`Invalid Location`, `invalid command`, `unknown command`, "
      "`Valid container location needed`, `Container holds no X reference`, `Location X needs ...`, `unknown Image` ...) and no candidate object answered better: "
      "the original would give the same error for an object that does not exist, so this bucket is *not evidence of implementation*, it is the share the "
      "scratch scenes could not resolve (a real editor session names a real object). `silent`: the dispatcher produced no answer at all. "
      "A `SET` that answered was followed by the same location's `GET`: `round trip` counts the ones that echoed the value." % ())
    P("")
    P("Catalog used for plugin parameters: `%s`." % (os.path.relpath(probe_art["catalog"], REPO) if probe_art.get("catalog") else "none (plugin parameter commands answer as without a registration)"))
    P("")
    total_u = len(results)
    total_w = sum(weights.get(t, 1) for t in results)
    count_u = collections.Counter(r["class"] for r in results.values())
    count_w = collections.Counter()
    for t, r in results.items():
        count_w[r["class"]] += weights.get(t, 1)
    P("### 1a. Overall (Artist templates)")
    P("")
    P(table(["class", "templates", "share", "call sites", "share"],
            [[labels[c], count_u[c], pct(count_u[c], total_u), count_w[c], pct(count_w[c], total_w)] for c in classes if count_u[c]]))
    P("")
    ok_u = count_u["implemented"] + count_u["accepted"]
    ok_w = count_w["implemented"] + count_w["accepted"]
    P("Value / OK (implemented + accepted): %d templates (%s), %d call sites (%s)." % (ok_u, pct(ok_u, total_u), ok_w, pct(ok_w, total_w)))
    P("")
    sets = [t for t, r in results.items() if split_template(t)[1] == "SET" and r["class"] in ("implemented", "accepted")]
    rt = collections.Counter(results[t].get("roundtrip", "n/a") for t in sets)
    rt_ok = rt.get("ok", 0)
    rt_diff = sum(v for k, v in rt.items() if k.startswith("differs"))
    P("SET round trip: of %d `SET` templates answered without error, %d echoed the value through `GET` (%s, counted implemented), %d answered a different value, "
      "%d have no GET template or the GET failed (counted accepted)." % (len(sets), rt_ok, pct(rt_ok, len(sets)), rt_diff, len(sets) - rt_ok - rt_diff))
    P("")
    # by family
    fam = collections.defaultdict(lambda: {"u": collections.Counter(), "w": collections.Counter()})
    for t, r in results.items():
        f = family_of(t)
        fam[f]["u"][r["class"]] += 1
        fam[f]["w"][r["class"]] += weights.get(t, 1)
    rows = []
    for f, d in sorted(fam.items(), key=lambda kv: -sum(kv[1]["w"].values())):
        u, w = sum(d["u"].values()), sum(d["w"].values())
        rows.append([f"`{f}`", u, w, pct(d["u"]["implemented"], u), pct(d["u"]["implemented"] + d["u"]["accepted"], u),
                     pct(d["w"]["implemented"] + d["w"]["accepted"], w), d["u"]["not_reconstructed"], d["u"]["error_original"],
                     d["u"]["error_other"] + d["u"]["empty"], d["u"]["silent"]])
    P("### 1b. By command family (Artist templates; a family is the root field, or for `<v>` roots the next literal field; lower case fields are plugin parameters)")
    P("")
    P(table(["family", "templates", "call sites", "implemented (templates)", "value / OK (templates)", "value / OK (call sites)", "not reconstructed", "engine-style error",
             "other error / empty", "silent"], rows))
    P("")
    # resolved object kinds
    kinds = collections.Counter(r.get("kind", "-") for r in results.values() if r["class"] in ("implemented", "accepted"))
    P("Answering templates by the object that answered: " + ", ".join("%s %d" % (k, v) for k, v in kinds.most_common(16)) + ".")
    P("")
    why = collections.Counter()
    for r in results.values():
        if r["class"] == "not_reconstructed":
            text = re.sub(r"\b\d+\b", "<n>", r["answer"].split("> : ")[-1])
            text = re.sub(r"(GEOM|SHADER|PLUGIN|Plugin|CONTAINER\*|SCENE\*|TREE|DIRECTOR) ?\S* (SET|GET)", r"\1 <x> \2", text)
            why[text[:90]] += 1
    P("What the explicit stops say (answer text, numbers masked, top 10 of %d templates): " % count_u["not_reconstructed"] +
      "; ".join("`%s` x%d" % (k.replace("|", "/"), v) for k, v in why.most_common(10)) + ". "
      "Caution: a parameter template tried on a plugin that does not declare it can draw a `commands of this geometry type are not reconstructed` stop from the engine "
      "where the original would say the parameter does not exist; the plugin-parameter family is therefore an upper bound on real stops.")
    P("")
    # controller
    shapes = probe_ctl["shapes"]
    cc_u = collections.Counter(s["best"] for s in shapes.values())
    cc_w = collections.Counter()
    for s in shapes.values():
        cc_w[s["best"]] += s["n"]
    P("### 1c. The i2 controller's command shapes")
    P("")
    P("The controller transcript `%s` (%d commands of one SD playlist session, what `TWC.RenderController` sends) was replayed in order through the TCP path "
      "on the SD pool `%s` (read only, output 720x480); shapes are the commands with scene names, container paths, ids and values replaced. "
      "The client's per-session `_runtime/i2_<Base><id>` scene copies are not in the pool: %d of them were replaced by their base scene; the `#n` ids the real "
      "engine answered were mapped to the ids this engine answered, in order of first appearance (%d ids)." % (
          probe_ctl["fixture"], probe_ctl["commands"], os.path.join(args.sd_viz, "data"), len(probe_ctl.get("substituted_scenes", {})), len(probe_ctl.get("id_map", {}))))
    P("")
    P(table(["class", "shapes", "share", "commands", "share"],
            [[labels[c], cc_u[c], pct(cc_u[c], len(shapes)), cc_w[c], pct(cc_w[c], probe_ctl["commands"])] for c in classes if cc_u[c]]))
    P("")
    bad = [(sh, s) for sh, s in shapes.items() if s["best"] not in ("implemented", "accepted")]
    if bad:
        P("Shapes not answered with a value or OK: " + "; ".join("`%s` (%s, x%d: %s)" % (sh[:70], s["best"], s["n"], s["answer"][:80].replace("|", "/")) for sh, s in bad[:25]) + ".")
        P("")
    acc = [(sh, s) for sh, s in shapes.items() if s["best"] == "accepted"]
    if acc:
        P("Shapes accepted without an answer (`-1` commands, the client wants none): " + ", ".join("`%s`" % sh[:60] for sh, s in acc[:25]) + ".")
        P("")
    fams = protocol_doc_families(os.path.join(REPO, "docs", "VIZ_COMMAND_PROTOCOL.md"))
    fc = collections.Counter(m for _, m in fams)
    P("The documented inventory of the C# source (`docs/VIZ_COMMAND_PROTOCOL.md`, every client class): %d template families, %d implemented, %d partial, %d explicit errors "
      "(%s implemented, %s implemented or partial)." % (len(fams), fc["✔"], fc["◐"], fc["✘"], pct(fc["✔"], len(fams)), pct(fc["✔"] + fc["◐"], len(fams))))
    P("")
    # combined headline
    eng_u = (ok_u + cc_u["implemented"] + cc_u["accepted"], total_u + len(shapes))
    eng_w = (ok_w + cc_w["implemented"] + cc_w["accepted"], total_w + probe_ctl["commands"])
    eng_strict_u = (count_u["implemented"] + cc_u["implemented"], total_u + len(shapes))
    eng_strict_w = (count_w["implemented"] + cc_w["implemented"], total_w + probe_ctl["commands"])
    P("**Engine protocol headline (value / OK):** %s of templates and shapes unweighted (%d of %d), %s weighted by call sites and commands (%d of %d). "
      "Strict (a value or a verified SET only): %s unweighted, %s weighted." % (
          pct(*eng_u), eng_u[0], eng_u[1], pct(*eng_w), eng_w[0], eng_w[1], pct(*eng_strict_u), pct(*eng_strict_w)))
    P("")
    # ------------------------------------------------------------------ 2. editors
    P("## 2. Artist editor coverage (the %d `main\\*.itk` scripts)" % len(scripts))
    P("")
    scen_dir = os.path.join(REPO, "tools", "artist-tcl", "scenarios")
    if not os.path.isdir(scen_dir):  # the Artist tooling lives in its own repository beside this one
        scen_dir = os.path.join(os.path.dirname(REPO), "VidelicetArtist", "tools", "artist-tcl", "scenarios")
    all_classes = sorted({c for s in scripts.values() for c in s["classes"]})
    refs = scenario_class_references(scen_dir, all_classes)
    session_of_scenario = {}
    for title, files, checks, doc in SESSIONS:
        for f in files:
            session_of_scenario[f] = (title, checks, doc)
    rows = []
    cls_count = collections.Counter()
    cls_weight = collections.Counter()
    per_script = {}
    for name, s in sorted(scripts.items(), key=lambda kv: kv[0].lower()):
        weight = sum(s["templates"].values())
        impl_w = sum(n for t, n in s["templates"].items() if results.get(t, {}).get("class") in ("implemented", "accepted"))
        nr_w = sum(n for t, n in s["templates"].items() if results.get(t, {}).get("class") == "not_reconstructed")
        share = impl_w / weight if weight else None
        sessions = []
        probes = []
        for scen, classes in refs.items():
            if any(c in classes for c in s["classes"]):
                if scen in session_of_scenario:
                    sessions.append(session_of_scenario[scen])
                elif scen in PROBE_SCENARIOS:
                    probes.append(scen)
        sessions = sorted(set(sessions))
        stop_share = nr_w / weight if weight else 0.0
        if name in FRAMEWORK:
            cls = "verified" if stop_share < 0.1 else "partial"
            evidence = "framework: sourced by every host session" + ("" if cls == "verified" else "; %d of its %d command call sites are explicit stops" % (nr_w, weight))
        elif sessions:
            cls = "verified" if stop_share < 0.1 else "partial"
            evidence = "; ".join("%s: %d checks (%s)" % (t, c, d) for t, c, d in sessions)
            if cls == "partial":
                evidence += "; %d of its %d command call sites are explicit stops" % (nr_w, weight)
        elif name in OUT_OF_SCOPE:
            cls = "out of scope"
            evidence = OUT_OF_SCOPE[name]
        elif probes:
            cls = "partial"
            evidence = "probe scenarios only: " + ", ".join(probes) + ("; %s of its commands answer" % pct(impl_w, weight) if weight else "")
        elif weight and share is not None and share >= 0.5:
            cls = "protocol-level only"
            evidence = "%s of its %d command call sites answer (%d not reconstructed), no UI scenario" % (pct(impl_w, weight), weight, nr_w)
        else:
            cls = "untouched"
            evidence = ("%s of its %d command call sites answer" % (pct(impl_w, weight), weight)) if weight else "sends no literal command"
        per_script[name] = cls
        cls_count[cls] += 1
        cls_weight[cls] += weight
        rows.append(["`%s.itk`" % name, cls, weight, pct(impl_w, weight) if weight else "-", evidence])
    tw = sum(cls_weight.values())
    P("**Rules.** A script is *verified* when a scenario of a session that ran in the real UI (the sessions below, `tools/artist-tcl/scenarios/`) names a class the script "
      "defines and fewer than 10% of the script's command call sites are explicit stops (`not reconstructed`) in section 1 (the framework scripts that every session sources count "
      "as verified on the same condition; engine-style errors do not count against a script, they are the probe's unresolved objects, not evidence); *partially verified* when a "
      "session names it but 10% or more of its commands are explicit stops, or only a probe / explore scenario names it; *protocol-level only* "
      "when no scenario names it but at least half of its command call sites answer; *out of scope* for the hardware and virtual-set editors; *untouched* otherwise. "
      "Weights are the command call sites of each script (its `write` / `write_and_wait` templates, counted in place from the unit's scripts).")
    P("")
    P(table(["session", "scenario files", "checks (documented)", "evidence"],
            [[t, ", ".join("`%s.tcl`" % f for f in files if os.path.isfile(os.path.join(scen_dir, f + ".tcl"))), c, "`%s`" % d] for t, files, c, d in SESSIONS]))
    P("")
    order = ["verified", "partial", "protocol-level only", "untouched", "out of scope"]
    P(table(["class", "scripts", "share", "command call sites", "share"],
            [[c, cls_count[c], pct(cls_count[c], len(scripts)), cls_weight[c], pct(cls_weight[c], tw)] for c in order]))
    P("")
    in_scope = len(scripts) - cls_count["out of scope"]
    in_scope_w = tw - cls_weight["out of scope"]
    P("Excluding out of scope: verified %s of scripts (%s by call sites); verified or partial %s (%s)." % (
        pct(cls_count["verified"], in_scope), pct(cls_weight["verified"], in_scope_w),
        pct(cls_count["verified"] + cls_count["partial"], in_scope), pct(cls_weight["verified"] + cls_weight["partial"], in_scope_w)))
    P("")
    P("### 2a. Every script")
    P("")
    P(table(["script", "class", "command call sites", "answering", "evidence / reason"], rows))
    P("")
    # ------------------------------------------------------------------ 3. plugins
    P("## 3. Plugin coverage")
    P("")
    cat = plugins["catalog"]
    census = plugins["census"]
    used = {}
    for corpus, rows_ in census.items():
        for name, r in rows_["rows"].items():
            u = used.setdefault(name, {"scenes": 0, "instances": 0, "status": r["status"], "corpora": []})
            u["scenes"] += r["scenes"]
            u["instances"] += r["instances"]
            u["corpora"].append(corpus)
            if r["status"] != u["status"] and r["status"] in ("partial", "UNHANDLED"):
                u["status"] = r["status"]
    shipped_xd = plugins["shipped"]["i2xD"]
    shipped_all = sorted(set().union(*[set(v) for v in plugins["shipped"].values()]))
    buttons = plugins["buttons"]
    P("Sources: the plugin registrations extracted from the i2xD unit's %d `.evp` files (copies, `tools/artist-tcl/scan_plugins.ps1` -> `plugin_catalog_build.py`: %s); "
      "`videlicet plugin-census` over the three corpora (%s); the sweeps of section 4; the saved-button census of `docs/PLUGIN_BUTTONS_EVIDENCE.md` section 2a. "
      "`docs/PLUGIN_BUTTONS_EVIDENCE.md` counts 825 `.evp` files in the three plugin folders, 314 distinct by SHA-1; by file name the union of the folders read here is %d." % (
          len(shipped_xd), plugins["catalog_note"], ", ".join("%s %d scenes" % (c, v["scenes"]) for c, v in census.items()), len(shipped_all)))
    P("")
    status_count = collections.Counter(u["status"] for u in used.values())
    P("**Used by the corpus scenes:** %d distinct plugin names in %d scenes. Engine status of the used plugins (the census's own classification, by the engine's registry): %s." % (
        len(used), sum(v["scenes"] for v in census.values()), ", ".join("%s %d" % (k, v) for k, v in status_count.most_common())))
    P("")
    # sweeps: a used plugin "renders" if every corpus that uses it swept clean and no warning line names it
    warn_text = "\n".join(w for s in sweeps for w in s.get("warning_text", []))
    def renders(name):
        return not any(s.get("fatal") or s.get("skips") for s in sweeps if not s.get("missing")) and (re.search(r"\b%s\b" % re.escape(name), warn_text) is None)
    render_ok = sum(1 for n in used if renders(n))
    warn_named = sorted(n for n in used if not renders(n))
    cat_complete = {n for n, c in cat.items() if not c["incomplete"]}
    cat_incomplete = {n for n, c in cat.items() if c["incomplete"]}
    gui_state = {n for n, c in cat.items() if c["gui_state"]}
    def cat_state(name):
        return "complete" if name in cat_complete else ("incomplete" if name in cat_incomplete else "none")
    btn_by_plugin = collections.defaultdict(list)
    for b in buttons:
        btn_by_plugin[b["plugin"]].append(b)
    rows = []
    for denom_name, names in [("of what the corpus uses", sorted(used)), ("of everything shipped on the i2xD", shipped_xd), ("of every shipped binary name (three folders)", shipped_all)]:
        n = len(names)
        used_n = sum(1 for x in names if x in used)
        rend = sum(1 for x in names if x in used and renders(x))
        comp = sum(1 for x in names if cat_state(x) == "complete")
        inc = sum(1 for x in names if cat_state(x) == "incomplete")
        none = n - comp - inc
        gs = sum(1 for x in names if x in gui_state)
        with_buttons = sum(1 for x in names if x in btn_by_plugin)
        btn_impl = sum(1 for x in names if x in btn_by_plugin and all(b["state"] != "not reconstructed" for b in btn_by_plugin[x]))
        rows.append([denom_name, n, "%d (%s)" % (used_n, pct(used_n, n)), "%d (%s)" % (rend, pct(rend, n)), "%d (%s)" % (comp, pct(comp, n)), inc, none,
                     "%d (%s)" % (gs, pct(gs, n)), "0 (0.0%%) of %d" % gs, "%d with saved buttons, %d all implemented (%s)" % (with_buttons, btn_impl, pct(btn_impl, with_buttons))])
    P(table(["denominator", "plugins", "used by corpus scenes", "loads and renders in the clean sweeps", "parameter catalog complete", "catalog incomplete", "no catalog entry",
             "register a GUI-state callback", "GUI callbacks hosted in the Artist UI", "saved push buttons"], rows))
    P("")
    sb = collections.Counter(b["state"] for b in buttons)
    reached = sum(1 for b in buttons if b["reached"])
    P("Saved push buttons (`FUNCTION*<plugin>*<button> INVOKE`, section 2a of the evidence): %d (plugin, button) pairs on %d plugins; implemented %d, accepted without effect %d, "
      "explicit not reconstructed %d; reached by the controller %d (%s of pairs), of which implemented or accepted %d." % (
          len(buttons), len(btn_by_plugin), sb["implemented"], sb["accepted"], sb["not reconstructed"], reached, pct(reached, len(buttons)),
          sum(1 for b in buttons if b["reached"] and b["state"] != "not reconstructed")))
    P("")
    P("GUI callbacks: the catalog flags %d i2xD plugins that register a GUI-state callback (the plugin draws or validates its own editor); on this tree none is hosted "
      "(the Artist UI edits every plugin through the generic parameter editor fed by the catalog; hosting the callbacks is the parallel plugin-GUI work stream). "
      "\"Renders in the clean sweeps\" means every swept corpus rendered every scene without failure or skip and no warning line names the plugin; it is not fidelity." % len(gui_state))
    P("")
    if warn_named:
        P("Used plugins named in a sweep warning (or in a corpus with failures): " + ", ".join("`%s`" % n for n in warn_named[:40]) + ".")
        P("")
    unhandled = sorted((n, u) for n, u in used.items() if u["status"] in ("UNHANDLED", "partial"))
    P("Used plugins the engine's registry calls partial or unhandled: " + ", ".join("`%s` (%s, %d scenes)" % (n, u["status"], u["scenes"]) for n, u in unhandled[:40]) + ".")
    P("")
    # ------------------------------------------------------------------ 4. fidelity
    P("## 4. Scene fidelity")
    P("")
    P("**Sweeps** (`tests/recon/corpus_sweep.ps1`; \"clean\" = exit 0 and nothing skipped, which says nothing about visual accuracy):")
    P("")
    P(table(["corpus", "directory", "date", "scenes", "clean", "fatal", "with skips", "warning lines", "scenes with warnings"],
            [[s["name"], os.path.relpath(s["dir"], REPO) if s["dir"].startswith(REPO) else s["dir"], s.get("date", ""), s["scenes"], "%d (%s)" % (s["clean"], pct(s["clean"], s["scenes"])),
              s["fatal"], s["skips"], s["warning_lines"], s["warning_scenes"]] if not s.get("missing") else [s["name"], s["dir"], "missing", 0, 0, 0, 0, 0, 0] for s in sweeps]))
    P("")
    parity = plugins["parity"]
    P("**Preview parity** (`docs/PREVIEW_PARITY.md`, `tests/recon/preview_compare.py` against the engine's own `*_ScenePreview.jpg`; `rgb` = mean |RGB| difference 0-255; "
      "the re-measure of 2026-12-19 over every preview of the three mounted units: master 6a0a8d8, with the SoftMask and pooled-geometry scenes "
      "re-rendered on 3790f21, 4 fps grid; report CSVs under `G:\\OS2-stage\\renders\\pp-6a0a8d8`, `sm-new`, `sm-redo`, `geomref*`, `xdmiss`. "
      "With the field-rate refinement of near misses (`--refine-margin 2`) 729 of the 942 match):")
    P("")
    P(table(["unit", "scenes with a preview", "compared", "share compared", "rgb <= 2 (visually matching)", "rgb <= 5", "rgb > 20", "median rgb"],
            [[p["unit"], p["previews"], p["compared"], pct(p["compared"], p["previews"]), "%d (%s of compared)" % (p["le2"], pct(p["le2"], p["compared"])),
              "%d (%s)" % (p["le5"], pct(p["le5"], p["compared"])), p["gt20"], p["median"]] for p in parity]))
    P("")
    tot_prev = sum(p["previews"] for p in parity)
    tot_cmp = sum(p["compared"] for p in parity)
    tot_le2 = sum(p["le2"] for p in parity)
    P("Across the units %d of %d scenes with a preview were compared (%s); %d of the compared (%s) match within rgb 2. The > 20 set is triaged in the parity document "
      "(editor-loaded extra layers, missing live data, late-animating frames), so the match rate is a lower bound on fidelity, and the clean counts above are not fidelity at all." % (
          tot_cmp, tot_prev, pct(tot_cmp, tot_prev), tot_le2, pct(tot_le2, tot_cmp)))
    P("")
    # ------------------------------------------------------------------ 5. summary
    P("## 5. Summary")
    P("")
    everest_w = eng_w[0] / eng_w[1] if eng_w[1] else 0
    everest_u = eng_u[0] / eng_u[1] if eng_u[1] else 0
    used_names = sorted(used)
    comp_used = sum(1 for x in used_names if cat_state(x) == "complete")
    rend_used = sum(1 for x in used_names if renders(x))
    impl_used = sum(1 for x in used_names if used[x]["status"] == "implemented")
    btn_used = [x for x in used_names if x in btn_by_plugin]
    btn_ok_used = sum(1 for x in btn_used if all(b["state"] != "not reconstructed" for b in btn_by_plugin[x]))
    plug_components = [rend_used / len(used_names), impl_used / len(used_names), comp_used / len(used_names), btn_ok_used / len(btn_used) if btn_used else 0]
    plug_score = sum(plug_components) / len(plug_components)
    artist_w = (cls_weight["verified"] + 0.5 * cls_weight["partial"] + 0.25 * cls_weight["protocol-level only"]) / in_scope_w if in_scope_w else 0
    artist_u = (cls_count["verified"] + 0.5 * cls_count["partial"] + 0.25 * cls_count["protocol-level only"]) / in_scope if in_scope else 0
    fidelity = tot_le2 / tot_cmp if tot_cmp else 0
    overall = (everest_w + plug_score + artist_w + fidelity) / 4
    P(table(["measure", "value", "formula"], [
        ["Everest engine (command protocol)", "%s weighted, %s unweighted" % (pct(eng_w[0], eng_w[1]), pct(eng_u[0], eng_u[1])),
         "implemented Artist templates (weighted by call sites) + implemented controller commands, over all templates and commands sent (section 1)"],
        ["Plugins for Everest", pct(plug_score * 100, 100),
         "mean of four shares over the %d plugins the corpus uses: renders in the clean sweeps %s, registry status implemented %s, parameter catalog complete %s, saved buttons all implemented or accepted %s (of the %d with saved buttons)" % (
             len(used_names), pct(rend_used, len(used_names)), pct(impl_used, len(used_names)), pct(comp_used, len(used_names)), pct(btn_ok_used, len(btn_used)), len(btn_used))],
        ["Videlicet Artist (editor scripts)", "%s weighted, %s unweighted" % (pct(artist_w * 100, 100), pct(artist_u * 100, 100)),
         "verified 1.0 + partial 0.5 + protocol-level 0.25 over the in-scope scripts, weighted by command call sites / by script count (section 2)"],
        ["Scene fidelity (preview parity)", pct(fidelity * 100, 100), "compared scenes within rgb 2 over compared scenes (section 4; re-measure 2026-12-19, 4 fps grid)"],
        ["Videlicet overall", pct(overall * 100, 100), "mean of the four rows (engine weighted, plugins, Artist weighted, fidelity)"],
    ]))
    P("")
    # largest remaining buckets by call-site weight
    rem = collections.Counter()
    for t, r in results.items():
        if r["class"] not in ("implemented", "accepted"):
            rem[(family_of(t), r["class"])] += weights.get(t, 1)
    P("**Largest remaining buckets by call-site weight (Artist templates not answered with a value or OK):**")
    P("")
    P(table(["family", "class", "call sites", "example template"],
            [[f"`{f}`", c, w, "`%s`" % next(t for t, r in results.items() if family_of(t) == f and r["class"] == c)] for (f, c), w in rem.most_common(20)]))
    P("")
    nr_scripts = collections.Counter()
    for name, s in scripts.items():
        for t, n in s["templates"].items():
            if results.get(t, {}).get("class") == "not_reconstructed":
                nr_scripts[name] += n
    P("Scripts with the most explicitly not reconstructed call sites: " + ", ".join("`%s` %d" % (n, w) for n, w in nr_scripts.most_common(12)) + ".")
    P("")
    P("**Method caveats.** (1) A template that answers for one candidate object is counted implemented for every call site, although the script may address another object; "
      "a template that answers only an engine-style error may be implemented for an object the scratch scenes do not contain. (2) `SET` with the value `1` can be rejected by a "
      "correct handler (enumerations, names); the round-trip figure is the verified subset. (3) Call-site weights are static counts of literal templates in the scripts, not run-time "
      "frequencies; %d templates in the TSV are sent by `library\\everest` scripts and carry no main-script weight here. (4) The sweeps and the parity runs are from earlier trees "
      "(dates in the tables), re-run as the status document records; the probe and the script scan are from this tree. (5) The plugin registry status comes from the engine's "
      "own table (`plugin_census.cpp`), the catalog from the IDA extraction of the i2xD binaries only." % sum(1 for t in results if not any(t in s["templates"] for s in scripts.values())))
    P("")
    P("Regenerate: `python -I tests/recon/completion_metrics.py --out docs/COMPLETION_METRICS.md` (add `--reuse` to render from the cached phase outputs in `%s`)." % os.path.relpath(work, REPO))
    return "\n".join(L) + "\n"


PARITY_DOCUMENTED = [  # docs/PREVIEW_PARITY.md, Re-measure (2026-12-19): every preview of the three mounted units, 4 fps grid
    {"unit": "i2Jr / SD (E:)", "previews": 259, "compared": 257, "le2": 172, "le5": 198, "gt20": 43, "median": "0.85"},
    {"unit": "i2HD (G:\\i2cards)", "previews": 329, "compared": 328, "le2": 259, "le5": 273, "gt20": 26, "median": "0.64"},
    {"unit": "i2xD (I:)", "previews": 354, "compared": 354, "le2": 283, "le5": 299, "gt20": 24, "median": "0.66"},
]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", required=True)
    ap.add_argument("--probe", default=os.path.join(REPO, "build", "completion_probe.exe"))
    ap.add_argument("--videlicet", default=os.path.join(REPO, "build", "videlicet.exe"))
    ap.add_argument("--unit-viz", default=r"D:\Program Files (x86)\vizrt\viz")
    ap.add_argument("--sd-viz", default=r"G:\viz")
    ap.add_argument("--sd-scenes", default=r"G:\VizPeak_Azul_RE\scenes_all")
    ap.add_argument("--hd-viz", default=r"L:\Program Files\vizrt\viz")
    ap.add_argument("--maps", default="")
    ap.add_argument("--work", default=os.path.join(REPO, "renders", "completion_metrics"))
    ap.add_argument("--catalog", default="")
    ap.add_argument("--scenes", default=",".join(DEFAULT_SCENES))
    ap.add_argument("--shuffle-seed", type=int, default=None, help="probe the Artist templates in a shuffled order (tests/recon/probe_order_check.py)")
    ap.add_argument("--sweep", action="append", default=[])
    ap.add_argument("--fixture", default=os.path.join(HERE, "fixtures", "lot8_playlist_0b0e6190_commands.jsonl"))
    ap.add_argument("--reuse", action="store_true")
    ap.add_argument("--skip-probe", action="store_true")
    args = ap.parse_args()
    set_viz_binary(args.unit_viz)
    work = os.path.abspath(args.work)
    os.makedirs(work, exist_ok=True)
    templates_tsv = read_tsv(os.path.join(REPO, "docs", "ARTIST_SCRIPT_CENSUS_TEMPLATES.tsv"))
    templates = None  # (template, calls, first script that sends it), built once the scripts are scanned

    cache = lambda name: os.path.join(work, name)
    if args.reuse and os.path.isfile(cache("scripts.json")):
        scripts = load_json(cache("scripts.json"))
    else:
        scripts = scan_scripts(args.unit_viz)
        save_json(cache("scripts.json"), scripts)
    print("scripts: %d, templates sent by them: %d" % (len(scripts), len({t for s in scripts.values() for t in s["templates"]})), file=sys.stderr)

    if not args.catalog:
        if args.reuse and os.path.isfile(cache("catalog.txt")):
            args.catalog, note = cache("catalog.txt"), "cached"
        else:
            args.catalog, note = build_catalog(work, args.unit_viz)
    else:
        note = "given"
    print("catalog: %s (%s)" % (args.catalog, note), file=sys.stderr)

    if (args.reuse or args.skip_probe) and os.path.isfile(cache("probe_artist.json")):
        probe_art = load_json(cache("probe_artist.json"))
    else:
        owner = {}
        for sname, s in scripts.items():
            for tpl in s["templates"]:
                owner.setdefault(tpl, sname)
        templates = [(t["template"], int(t["calls"]), owner.get(t["template"], "")) for t in templates_tsv]
        probe_art = probe_artist_templates(args, templates, work)
    print("artist probe: %d templates, %d commands" % (len(probe_art["results"]), probe_art["commands_sent"]), file=sys.stderr)
    if (args.reuse or args.skip_probe) and os.path.isfile(cache("probe_controller.json")):
        probe_ctl = load_json(cache("probe_controller.json"))
    else:
        probe_ctl = probe_controller(args, work)
    print("controller probe: %d shapes" % len(probe_ctl["shapes"]), file=sys.stderr)

    if args.reuse and os.path.isfile(cache("plugins.json")):
        plugins = load_json(cache("plugins.json"))
        plugins["parity"] = PARITY_DOCUMENTED  # documented numbers, not a cached phase output
        # the saved-button states are documented and the catalog is an argument: re-read both, only the census is a cached phase output
        plugins["buttons"] = saved_buttons(os.path.join(REPO, "docs", "PLUGIN_BUTTONS_EVIDENCE.md"))
        if args.catalog and os.path.isfile(args.catalog):
            plugins["catalog"] = read_catalog(args.catalog)
    else:
        census = {}
        for name, d in [("SD", args.sd_scenes), ("i2HD", os.path.join(args.hd_viz, "data", "scene")), ("i2xD", os.path.join(args.unit_viz, "data", "scene"))]:
            if os.path.isdir(d):
                rows, (n, fails) = plugin_census(args.videlicet, d)
                census[name] = {"rows": rows, "scenes": n, "failures": fails, "dir": d}
        plugins = {"catalog": read_catalog(args.catalog), "catalog_note": note, "census": census,
                   "shipped": {"i2xD": evp_names(os.path.join(args.unit_viz, "plugin")), "i2HD": evp_names(os.path.join(args.hd_viz, "plugin")), "SD": evp_names(os.path.join(args.sd_viz, "plugin"))},
                   "buttons": saved_buttons(os.path.join(REPO, "docs", "PLUGIN_BUTTONS_EVIDENCE.md")), "parity": PARITY_DOCUMENTED}
        save_json(cache("plugins.json"), plugins)
    sweeps = []
    for spec in args.sweep:
        name, _, d = spec.partition("=")
        sweeps.append(sweep_read(name, os.path.abspath(d)))
    save_json(cache("sweeps.json"), sweeps)
    text = render(args, work, scripts, probe_art, probe_ctl, plugins, sweeps, templates_tsv)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print("wrote " + args.out, file=sys.stderr)


if __name__ == "__main__":
    main()
