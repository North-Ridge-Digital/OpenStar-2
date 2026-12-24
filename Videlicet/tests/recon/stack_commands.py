"""Commands the rebuilt i2 stack sends to Viz, with Videlicet's coverage (docs/STACK_COMMANDS.md).

The list is every command shape found in the stack's source under G:\\OS2: TWC.RenderController
(src/TWC.RenderController/RenderController/Viz), the Viz plugins of VizTwcPlugins that call
EVEREST::send_command on air (DirectorTrigger, I2DesignAutoLayout, I2Scroller, I2PathRename), and
VizRemotingService. The status of each shape comes from controller-port replays
(i2_rendercontrol_replay.py transcripts) plus targeted probes (`--probe-log`, one JSON pair per line,
as the replay transcript).

usage: py -3 -I stack_commands.py --runs <replay dir>... [--probe <jsonl>...] --viz-exe <unit viz.exe> --out docs/STACK_COMMANDS.md
"""
import argparse
import collections
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from i2_replay_tally import template  # noqa: E402

RC = "TWC.RenderController/.../Viz/"
# (component, source, shape as the source builds it, regex over the replay family (i2_replay_tally.template))
STACK = [
    # connection: VizConnection.InitEngine / SendReset / CloseAllScenes / background loading
    ("connection", RC + "VizConnection.cs:320,560", "SCENE INFO", r"^(T<tc> )?SCENE INFO$"),
    ("connection", RC + "VizConnection.cs:436", "PLAY INIT", r"^PLAY INIT$"),
    ("connection", RC + "VizConnection.cs:437", "PLAY*MODE SET NEXT", r"^PLAY\*MODE SET"),
    ("connection", RC + "VizConnection.cs:438", "PLAY CLEAR", r"^PLAY CLEAR$"),
    ("connection", RC + "VizConnection.cs:439", "FEEDBACK*CLIENT ADD localhost <port>", r"^FEEDBACK\*CLIENT ADD"),
    ("connection", RC + "VizConnection.cs:440,444", "FEEDBACK*COMMAND ADD localhost <port> BACKGROUND_LOADING|FN", r"^FEEDBACK\*COMMAND ADD"),
    ("connection", RC + "VizConnection.cs:448", "MAIN*DEBUG_CONTROL*RENDERINFO*PERFORMANCE SET 1", r"^MAIN\*DEBUG_CONTROL\*RENDERINFO\*PERFORMANCE SET"),
    ("connection", RC + "VizConnection.cs:470,488", "SCENE*<required scene> LOAD", r"^SCENE\*<s> LOAD$"),
    ("connection", RC + "VizConnection.cs:471,489", "REND*<layer> SET_OBJECT SCENE*<scene>", r"^REND\*N SET_OBJECT SCENE\*<s>$"),
    ("connection", RC + "VizConnection.cs:472,490", "SCENE*<scene>*STAGE START", r"^(T<tc> )?SCENE\*<s>\*STAGE START$"),
    ("connection", RC + "VizConnection.cs:520", "MAIN SWITCH_EXTERNAL", r"^MAIN SWITCH_EXTERNAL$"),
    ("connection", RC + "VizConnection.cs:521", "MAIN CLEANUP", r"^MAIN CLEANUP$"),
    ("connection", RC + "VizConnection.cs:524,527", "MAIN*CONFIGURATION*VIDEO*ASPECT SET <w/h> (windowed only)", r"^MAIN\*CONFIGURATION\*VIDEO\*ASPECT SET"),
    ("connection", RC + "VizConnection.cs:525", "RENDERER WINDOW_OPEN_ON_PARENT 0x<hwnd> <w> <h> ONAIR (windowed only)", r"^RENDERER WINDOW_OPEN_ON_PARENT"),
    ("connection", RC + "VizConnection.cs:526", "RENDERER WINDOW_REPARENT 0x<hwnd> (windowed only)", r"^RENDERER WINDOW_REPARENT"),
    ("connection", RC + "VizConnection.cs:528", "RENDERER WINDOW_RESIZE <w> <h> (windowed only)", r"^RENDERER WINDOW_RESIZE"),
    ("connection", RC + "VizConnection.cs:530", "MAIN ON_AIR ON", r"^MAIN ON_AIR ON$"),
    ("connection", RC + "VizConnection.cs:531", "DEVICE*4*PARAMETER*Reset INVOKE", r"^DEVICE\*N\*PARAMETER\*Reset INVOKE$"),
    ("connection", RC + "VizConnection.cs:93", "BACKGROUND LOAD SCENE*<scene>", r"^BACKGROUND LOAD SCENE\*<s>$"),
    ("connection", RC + "VizConnection.cs:787", "BACKGROUND*REPORT GET SCENE*<scene> REMOVE", r"^BACKGROUND\*REPORT GET"),
    ("connection", RC + "VizConnection.cs:580 / VizScene.cs:849,910 / VizWindow.cs:366", "SCENE*<scene> CLOSE", r"^(T<tc> )?SCENE\*<s> CLOSE$"),
    ("connection", RC + "VizConnection.cs:581 / VizScene.cs:852", "SCENE*<scene> DELETE", r"^(T<tc> )?SCENE\*<s> DELETE"),
    # windows and layers: VizWindow
    ("window", RC + "VizWindow.cs:300", "REND*<layer> GET_OBJECT", r"^REND\*N GET_OBJECT$"),
    ("window", RC + "VizWindow.cs:307,321,540", "[T<tc>] REND*<layer> SET_OBJECT (clear)", r"^(T<tc> )?REND\*N SET_OBJECT$"),
    ("window", RC + "VizWindow.cs:523,532", "T<tc> REND*<layer> SET_OBJECT_ONCE SCENE*<scene>", r"^(T<tc> )?REND\*N SET_OBJECT_ONCE SCENE\*<s>$"),
    ("window", RC + "VizWindow.cs:522,530 / VizScene.cs:668", "[T<tc>] SCENE*<scene>*STAGE SHOW <t>", r"^(T<tc> )?SCENE\*<s>\*STAGE SHOW N$"),
    ("window", RC + "VizWindow.cs:487", "T<tc> PLAY*MAIN_LAYER SET BACK (transitions)", r"PLAY\*MAIN_LAYER SET"),
    ("window", RC + "VizWindow.cs:488", "T<tc> PLAY*SCENE*NAME SET <scene> (transitions)", r"PLAY\*SCENE\*NAME SET"),
    ("window", RC + "VizWindow.cs:489", "T<tc> PLAY*SCENE*SWITCH SET <transition> (transitions)", r"PLAY\*SCENE\*SWITCH SET"),
    ("window", RC + "VizWindow.cs:490", "T<tc> PLAY*SCENE*DURATION*ACTIVE SET ON (transitions)", r"PLAY\*SCENE\*DURATION\*ACTIVE SET"),
    ("window", RC + "VizWindow.cs:491", "T<tc> PLAY*SCENE*DURATION*TIME SET <s> (transitions)", r"PLAY\*SCENE\*DURATION\*TIME SET"),
    ("window", RC + "VizWindow.cs:492", "T<tc> PLAY TAKE (transitions)", r"PLAY TAKE$"),
    ("window", RC + "VizPlaylist.cs:327,375,396", "MAIN*GLOBAL*TIMED_COMMAND DELETE <n>", r"^MAIN\*GLOBAL\*TIMED_COMMAND DELETE"),
    ("window", RC + "VizPlaylist.cs:379", "DEVICE*4*PARAMETER*CancelPlaylist SET <playlist>", r"^DEVICE\*N\*PARAMETER\*CancelPlaylist SET"),
    # stage and directors: VizDirector, VizScene.ReadTracks
    ("stage", RC + "VizDirector.cs:235", "T<tc> SCENE*<scene>*STAGE*DIRECTOR*<d>*KEY*$<ev>*PAUSE_LENGTH SET <s>", r"\*STAGE\*DIRECTOR\*[^ ]*\*KEY\*\$<ev>\*PAUSE_LENGTH SET"),
    ("stage", RC + "VizDirector.cs:270", "SCENE*<scene>*STAGE ADD <director>", r"^SCENE\*<s>\*STAGE ADD"),
    ("stage", RC + "VizDirector.cs:292,298", "SCENE*<scene>*STAGE*DIRECTOR*<d> ADD <t> STOP|PAUSE", r"^SCENE\*<s>\*STAGE\*DIRECTOR\*[^ ]* ADD"),
    ("stage", RC + "VizDirector.cs:300", "#<event>*PAUSE_LENGTH SET <s>", r"^#<n>\*PAUSE_LENGTH SET"),
    ("stage", RC + "VizDirector.cs:307", "#<event>*NAME SET <name>", r"^#<n>\*NAME SET"),
    ("stage", RC + "VizDirector.cs:317 / VizScroller.cs:130 action", "[T<tc>] SCENE*<scene>*STAGE*DIRECTOR*<d> GOTO_TRIO $<a> $<b>", r"\*STAGE\*DIRECTOR\*[^ ]* GOTO_TRIO"),
    ("stage", RC + "VizDirector.cs:322 / VizScroller.cs:130 action", "[T<tc>] SCENE*<scene>*STAGE*DIRECTOR*<d> CONTINUE", r"\*STAGE\*DIRECTOR\*[^ ]* CONTINUE$"),
    ("stage", RC + "VizDirector.cs:327 / VizScroller.cs:130 action", "[T<tc>] SCENE*<scene>*STAGE*DIRECTOR*<d> SHOW 0.0", r"\*STAGE\*DIRECTOR\*[^ ]* SHOW N$"),
    ("stage", "RenderController/.../Viz/DataRef/VizScroller.cs:130 action (vocal clip)", "SCENE*<scene>*STAGE*DIRECTOR*<d>*KEY*$<e>*TIME SET <s>", r"\*STAGE\*DIRECTOR\*[^ ]*\*KEY\*\$<ev>\*TIME SET"),
    ("stage", RC + "VizDirector.cs:332", "SCENE*<scene>*STAGE*DIRECTOR*<d>*OBJECT SET <id>", r"\*STAGE\*DIRECTOR\*[^ ]*\*OBJECT SET"),
    ("stage", RC + "VizScene.cs:954", "SCENE*<scene>*STAGE*ANIMATION GET_DIRECTOR_DATA", r"\*STAGE\*ANIMATION GET_DIRECTOR_DATA$"),
    ("stage", "VizTwcPlugins/src/DirectorTrigger/DirectorTrigger.cpp:42", "-1 #<scene>*STAGE*DIRECTOR*<d> GOTO_TRIO $<a> $<b> (plugin, in process)", None),
    # audio keys: VizAudio
    ("audio", RC + "VizAudio.cs:164,172,183", "#<channel> ADD <t> (clip, volume, balance channel)", r"^#<n> ADD"),
    ("audio", RC + "VizAudio.cs:145", "#<channel>*KEY*#<key> DELETE", r"^#<n>\*KEY\*#<n> DELETE"),
    ("audio", RC + "VizAudio.cs:177,188,200,211", "#<key>*VALUE SET <v>", r"^#<n>\*VALUE SET"),
    ("audio", RC + "VizAudio.cs:226 / VizScroller.cs:130 action", "#<key>*CLIPNAME SET <file>", r"\*CLIPNAME SET"),
    ("audio", RC + "VizAudio.cs:229", "#<key>*START SET <s>", r"^#<n>\*START SET"),
    ("audio", RC + "VizAudio.cs:231", "#<key>*END SET <s>", r"^#<n>\*END SET"),
    ("audio", RC + "VizScene.cs:740,752", "T<tc> DEVICE*4*PARAMETER*PlayUntil SET <playlist>-<tc>*<volume>", r"DEVICE\*N\*PARAMETER\*PlayUntil SET"),
    # data
    ("data", RC + "VizPlaylistScroller.cs:322 / DataRef/VizDataTable.cs:27", "DEVICE*7*PARAMETER*Data SET <table>[<key>] = {...}", r"^DEVICE\*N\*PARAMETER\*Data SET"),
    ("data", RC + "VizDpFileManager.cs:45", "DEVICE*7*PARAMETER*OnTheFlyDPFile SET <path>", r"DEVICE\*N\*PARAMETER\*OnTheFlyDPFile SET"),
    ("data", RC + "DataRef/VizDataObject.cs:29", "SCENE*<scene>*TREE*<template> COPY SCENE*<scene>*TREE*<dest> RIGHT_BOTTOM", r"\*TREE\*<p> COPY"),
    ("data", RC + "DataRef/VizDataObject.cs:33", "SCENE*<scene>*TREE*#<n>*FUNCTION*DataObject*TypeStr SET <type>", r"FUNCTION\*DataObject\*TypeStr SET"),
    ("data", RC + "DataRef/VizDataObject.cs:37,39", "SCENE*<scene>*TREE*#<n>*FUNCTION*WPosition*longitude|latitude SET <v>", r"FUNCTION\*WPosition\*(longitude|latitude) SET"),
    ("data", RC + "DataRef/VizDataObject.cs:41 / VizPlaylistScroller.cs:410,418 / DataRef/VizImageClip.cs:49", "[T<tc>] SCENE*<scene>*TREE*<path>*ACTIVE SET 0|1", r"\*TREE\*<p>\*ACTIVE SET"),
    ("data", RC + "DataRef/VizDataObject.cs:46 / VizPlaylistScroller.cs:249-307", "[T<tc>] SCENE*<scene>*TREE*<path>*FUNCTION*ControlDPObject*input SET <v>", r"FUNCTION\*ControlDPObject\*input SET"),
    ("data", RC + "VizScene.cs:530-541", "SCENE*<scene>*TREE*<path>*FUNCTION*DataKeyFrame|DataGraphPoint|DataPosition*dataMin|dataMax SET <v>", r"FUNCTION\*(DataKeyFrame|DataGraphPoint|DataPosition)\*data(Min|Max) SET"),
    # maps, labels, imagery, movies, scrollers
    ("maps", RC + "DataRef/VizCWMClient.cs:32", "SCENE*<scene>*TREE*<path>*FUNCTION*CWMClient*CMR SET <file>", r"FUNCTION\*CWMClient\*CMR SET"),
    ("maps", RC + "DataRef/VizCWMClient.cs:34-38", "SCENE*<scene>*TREE*<path>*FUNCTION*I2Map*CmrLon|CmrLat|CmrWidth SET <v>", r"FUNCTION\*I2Map\*Cmr(Lon|Lat|Width) SET"),
    ("maps", RC + "DataRef/VizCWMClient.cs:40", "SCENE*<scene>*TREE*<path>*FUNCTION*I2Map*getCmr INVOKE", r"FUNCTION\*I2Map\*getCmr INVOKE"),
    ("maps", RC + "VizScene.cs:647,652", "SCENE*<scene>*TREE*<path>*FUNCTION*I2RoadLabelManager*Cut|Place INVOKE", r"FUNCTION\*I2RoadLabelManager\*(Cut|Place) INVOKE"),
    ("maps", RC + "DataRef/VizDesignAutoLayout.cs:25", "SCENE*<scene>*TREE*<path>*FUNCTION*I2DesignAutoLayout*MaxLabels SET <n>", r"FUNCTION\*I2DesignAutoLayout\*MaxLabels SET"),
    ("maps", RC + "VizScene.cs:670", "SCENE*<scene>*TREE*<path>*FUNCTION*I2DesignAutoLayout*Place INVOKE", r"FUNCTION\*I2DesignAutoLayout\*Place INVOKE"),
    ("maps", "VizTwcPlugins/src/I2DesignAutoLayout/I2DesignAutoLayout.cpp:290", "1 #<scene>*FUNCTION*LabelManager*Recalculate INVOKE (plugin, in process)", None),
    ("maps", RC + "VizScene.cs:708", "SCENE*<scene>*TREE*<path>*FUNCTION*GeoPolygonManager*FileName SET <file>", r"FUNCTION\*GeoPolygonManager\*FileName SET"),
    ("maps", RC + "VizScene.cs:710", "SCENE*<scene>*TREE*<path>*FUNCTION*GeoPolygonManager*Rebuild INVOKE", r"FUNCTION\*GeoPolygonManager\*Rebuild INVOKE"),
    ("imagery", RC + "DataRef/VizImageClip.cs:63-71", "SCENE*<scene>*TREE*<path>*FUNCTION*imageClip*m_iExternalRemote|m_iKeepUnder|imageLoadFileName|sStartTime|sEndTime SET <v>", r"FUNCTION\*imageClip\*\w+ SET"),
    ("imagery", RC + "DataRef/VizImageClip.cs:73", "SCENE*<scene>*TREE*<path>*FUNCTION*imageClip*init INVOKE", r"FUNCTION\*imageClip\*init INVOKE"),
    ("movies", RC + "DataRef/VizMoViz.cs:16", "SCENE*<scene>*TREE*<path>*FUNCTION*MoViz*ClipURI SET <path>", r"FUNCTION\*MoViz\*ClipURI SET"),
    ("movies", RC + "VizMovie.cs:41", "T<tc> SCENE*<scene>*TREE*<path>*FUNCTION*MoViz*ButtonPlayFromStart INVOKE", r"FUNCTION\*MoViz\*ButtonPlayFromStart INVOKE"),
    ("scroller", RC + "VizScene.cs:688", "SCENE*<scene>*TREE*<path>*GEOM GET", r"\*TREE\*<p>\*GEOM GET$"),
    ("scroller", RC + "DataRef/VizScroller.cs:115", "SCENE*<scene>*TREE*<path> ADD BOTTOM", r"\*TREE\*<p> ADD"),
    ("scroller", RC + "DataRef/VizScroller.cs:119", "SCENE*<scene>*TREE*<path>*NAME SET <name>", r"\*TREE\*<p>\*NAME SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:121", "SCENE*<scene>*TREE*<path>*FUNCTION SET BUILT_IN*FUNCTION*ControlAction", r"\*TREE\*<p>\*FUNCTION SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:124,132", "SCENE*<scene>*TREE*<path>*FUNCTION*ControlAction*field_id|action SET <v>", r"FUNCTION\*ControlAction\*(field_id|action) SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:138 (element source)", "SCENE*<scene>*TREE*<path>*FUNCTION*ControlAction*input SET 1 (fired by the scroller)", r"FUNCTION\*ControlAction\*input SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:127 action", "SCENE*<scene>*TREE*<path>*FUNCTION*I2Scroller*OnScrollEvent INVOKE", r"FUNCTION\*I2Scroller\*OnScrollEvent INVOKE"),
    ("scroller", RC + "DataRef/VizScroller.cs:149", "SCENE*<scene>*TREE*<path>*FUNCTION*I2Scroller*ScrollTime SET <s>)", r"FUNCTION\*I2Scroller\*ScrollTime SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:164", "SCENE*<scene>*TREE*<path>*FUNCTION*I2Scroller*OnElementSourceChanged INVOKE", r"FUNCTION\*I2Scroller\*OnElementSourceChanged INVOKE"),
    ("scroller", RC + "DataRef/VizScroller.cs:151", "GEOM*#<n>*active SET 1", r"^GEOM\*#<n>\*active SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:153", "GEOM*#<n>*source SET <elements>", r"^GEOM\*#<n>\*source SET"),
    ("scroller", RC + "DataRef/VizScroller.cs:158 / I2Scroller.cpp:147 (plugin)", "GEOM*#<n>*reinitialize INVOKE", r"^GEOM\*#<n>\*reinitialize INVOKE"),
    # in-process plugins and the remoting service
    ("plugins", "VizTwcPlugins/src/I2PathRename/I2PathRename.cpp:381 (designer)", "1 GEOM*#<n>*POOL_LOCATION GET", None),
    ("remoting", "VizTwcPlugins/src/VizRemotingService/DirectoryImpl.cpp:18,44", "<n> <path> GET_DETAIL GET / GET_GROUPS_DETAIL GET", None),
    ("remoting", "VizTwcPlugins/src/VizRemotingService/SceneImpl.cpp:145", "1 #<id>*FUNCTION GET", None),
]


# Why a shape is not on the wire of the i2xD unit (I:), from the controller source and the unit's configuration / documents.
NOTES = {
    "VizDirector.cs:270": "dead code: VizDirector.CopyToScene has no caller",
    "VizDirector.cs:332": "dead code: VizDirector.AddContainer has no caller",
    "(windowed only)": "preview only: Config.RenderPreviewEnabled; the unit's I2AppConfig.xml has renderPreview=\"false\"",
    "(transitions)": "window transitions only: all 698 Window elements of the unit's 1,340 documents have transition=\"\"",
    "VizDpFileManager.cs:45": "UpdateVizDpFiles: no document of the unit carries DpFile",
    "VizScene.cs:708": "GeoPolygonManager: no scene of the unit carries the plugin (original answer \"Invalid Location\", FUNCTION 5C5C00)",
    "VizScene.cs:710": "GeoPolygonManager: no scene of the unit carries the plugin (original answer \"Invalid Location\", FUNCTION 5C5C00)",
    "VizConnection.cs:581": "serve --delete-runtime-scenes (a scratch pool): the runtime copies are deleted as Pool::Delete 0060F530; without it not reconstructed",
    "VizScroller.cs:130 action (vocal clip)": "scroller elements with a vocal clip only: the unit's documents carry no scroller reference",
}


FINDINGS = """## Findings (2026-12-18, i2xD unit on I:, the 7.4.5 stack)

- **Every command shape the stack sends on air is answered as viz.exe answers it.** The four open shapes are never sent on the unit:
  `STAGE ADD` and `STAGE*DIRECTOR*<d>*OBJECT SET` are dead code in the controller (`VizDirector.CopyToScene` / `AddContainer` have no caller),
  `KEY*$<e>*TIME SET` only rides in a scroller element's vocal-clip action (the unit's documents carry no scroller reference), and
  `OnTheFlyDPFile` needs a `DpFile` element (none in the unit's 1,340 documents).
- **The replays' error answers are the original's.** Each LOT8 domestic/V replay has one: `ControlDPObject*input SET` at `TREE*1/1/1` of
  `7DayForecast` answers `Invalid Location`. That container (`AudioVocalIntro`) carries only `I2Audio`; `FUNCTION::command` 005C5C00 answers
  `Invalid Location` when no function plugin of the container has the name and the location is not `ANIMATION`. The document addresses a
  ControlDPObject this scene version does not have (the C# logs the error and goes on).
- **SCENE DELETE** of the controller's runtime copies (`VizConnection.ClearAllScenes`) is performed with `serve --delete-runtime-scenes` on a
  scratch pool copy (`PoolStore::remove_runtime_object`, Pool::Delete 0060F530: answer `0`, the `.peak` / `.asset` / `.icon` removed); only
  `SCENE*<folder>/_runtime/<name> DELETE` is written, every other pool write from TCP stays not reconstructed.
- **The text CLOCK geometry is not used by the stack**: `tests/recon/text_clock_census` over 975 scenes (HD, SD, i2xD) finds 11,703 texts and
  0 with the clock token (0x43), and no controller command addresses a clock. The on-air time is drawn by System_time (66 instances),
  DataClock, DataTime, DateTimeFormatter and ShowTimeCode, all implemented.
- **Dynamic image members are not sent by the stack**: no on-air command addresses `IMAGE*...*DYNAMIC`; only the editor-time I2SceneExport
  asks `IMAGE*<loc>*DYNAMIC*SUBSCENE*SCENE GET`. Radar and satellite reach Viz through `imageClip` (`init INVOKE`, answered above).
- **Saved buttons**: every button the stack invokes (I2Map `getCmr`, I2RoadLabelManager `Cut` / `Place`, I2DesignAutoLayout `Place`,
  imageClip `init`, I2Scroller `OnElementSourceChanged` / `OnScrollEvent`, MoViz `ButtonPlayFromStart`, I2Scroller `reinitialize`) is answered.
  ControlObject (336 scenes of the unit) and LabelManager (25) carry buttons nobody sends on air.

Method: the shapes come from the source (column *source*); *sent in the runs* counts them in the controller-port replays
(`tests/recon/stack_replay.sh`, documents of the unit: two LOT8 domestic/V playlists loaded, run and unloaded, one LDL playlist) and in
`tests/recon/stack_probe.py`, which sends the shapes the replays do not reach against runtime copies of the unit's scenes (7DayForecast,
HourlyForecast, AdCrawl, VideoFrame16x9). An error answer counts as the original's when its text is a string of the unit's viz.exe.

"""


def note_for(src, shape):
    return "; ".join(v for k, v in NOTES.items() if k in src or k in shape)


def error_text(answer):
    return answer.split(" : ", 1)[-1] if " : " in answer else answer


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", nargs="*", default=[])
    ap.add_argument("--probe", nargs="*", default=[], help="JSONL pairs from targeted probes")
    ap.add_argument("--viz-exe", required=True, help="the unit's viz.exe: an error whose text starts one of its string literals is the original's")
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    viz = open(args.viz_exe, "rb").read()

    def original(text):
        t = text.strip()
        return len(t) >= 8 and (b"\0" + t.encode("latin-1", "replace")) in viz

    seen = collections.defaultdict(lambda: {"n": 0, "ok": 0, "orig": collections.Counter(), "gap": collections.Counter(), "other": collections.Counter(), "eg": ""})
    unmatched = collections.Counter()
    sources = [r.rstrip("/\\") + "/transcript.jsonl" for r in args.runs] + args.probe

    def records(path):
        # answered commands are "pair" records; "-1 <command>" is sent without an answer: its outcome is in serve.log
        log = os.path.join(os.path.dirname(path), "serve.log")
        failed = {}
        if os.path.exists(log):
            for line in open(log, encoding="utf-8", errors="replace"):
                m = re.match(r"^\[videlicet\] (error|pending:.*?) <(?:-?\d+ )?(.*?)>( : .*)?$", line.rstrip("\n"))
                if m and m[1] == "error":
                    failed[m[2]] = "ERROR : " + (m[3] or "")[3:]
        for line in open(path, encoding="utf-8"):
            rec = json.loads(line)
            if rec.get("k") == "pair":
                yield rec["x"]["c"], rec["x"]["a"] or ""
            elif rec.get("k") == ">":
                for raw in rec["x"].split("\0"):
                    if raw.startswith("-1 "):
                        yield raw[3:], failed.get(raw[3:], "")
                    elif raw.startswith("T"):  # timed (VizCommandBlock Scheduled): executed later, errors in serve.log
                        yield raw, failed.get(raw, "")

    for path in sources:
        for c, a in records(path):
            fam = template(c)
            hit = None
            for i, (_, _, _, rx) in enumerate(STACK):
                if rx and re.search(rx, fam):
                    hit = i
                    break
            if hit is None:
                if not fam.startswith("RENDERER SNAPSHOT"):  # the replay harness's own pictures
                    unmatched[fam] += 1
                continue
            s = seen[hit]
            s["n"] += 1
            if "ERROR" not in a:
                s["ok"] += 1
            else:
                t = error_text(a)
                if "not reconstructed" in t:
                    s["gap"][t[:160]] += 1
                elif original(t):
                    s["orig"][t[:160]] += 1
                else:
                    s["other"][t[:160]] += 1
            if not s["eg"]:
                s["eg"] = f"{c[:140]} => {a[:120]}"

    rows = []
    totals = collections.Counter()
    for i, (comp, src, shape, rx) in enumerate(STACK):
        s = seen.get(i)
        note = note_for(src, shape)
        if rx is None:
            status = "in process (plugin call, not on the wire)"
        elif not s:
            status = "not sent on the unit: " + note if note else "not exercised"
        elif s["gap"]:
            status = "**gap**: " + "; ".join(f"{k} ({n})" for k, n in s["gap"].most_common(2))
        elif s["other"]:
            status = "**error not traced to viz.exe**: " + "; ".join(f"{k} ({n})" for k, n in s["other"].most_common(2))
        elif s["orig"]:
            status = f"answered {s['ok']}; original errors: " + "; ".join(f"{k} ({n})" for k, n in s["orig"].most_common(2))
        else:
            status = "answered"
        if s and note:
            status += " (" + note + ")"
        if rx is None:
            category = "in process"
        elif not s:
            category = "not sent on the unit" if note else "not exercised"
        elif s["gap"]:
            category = "gap"
        elif s["other"]:
            category = "error not traced to viz.exe"
        elif s["orig"]:
            category = "answered as viz.exe, original errors included"
        else:
            category = "answered"
        totals[category] += 1
        rows.append(f"| {comp} | `{shape}` | {src} | {s['n'] if s else 0} | {status} |")
    with open(args.out, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# Commands the rebuilt i2 stack sends to Viz\n\n")
        f.write("Integration gate: every command shape the stack's source sends to Viz, with how Videlicet answers it.\n")
        f.write("Generated by `tests/recon/stack_commands.py` (see its header for the sources and the method); "
                "the measured runs are listed under [Runs](#runs).\n\n")
        f.write(FINDINGS)
        f.write("| component | command | source | sent in the runs | Videlicet |\n| --- | --- | --- | ---: | --- |\n")
        f.write("\n".join(rows) + "\n\n")
        plain, errors = totals["answered"], totals["answered as viz.exe, original errors included"]
        rest = [(k, n) for k, n in totals.most_common() if k not in ("answered", "answered as viz.exe, original errors included")]
        f.write(f"Status counts ({sum(totals.values())} shapes): answered as viz.exe {plain + errors} ({plain} with ordinary answers, "
                f"{errors} with the original's own error answers)"
                + "".join(f", {k} {n}" for k, n in rest) + ".\n\n")
        if unmatched:
            f.write("Sent in the runs but not in the list above (replay probes or shapes to add):\n\n")
            for fam, n in unmatched.most_common():
                f.write(f"- `{fam}` ({n})\n")
            f.write("\n")
        f.write("## Runs\n\n")
        for p in sources:
            f.write(f"- `{p}`\n")
    print(open(args.out, encoding="utf-8").read())


if __name__ == "__main__":
    main()
