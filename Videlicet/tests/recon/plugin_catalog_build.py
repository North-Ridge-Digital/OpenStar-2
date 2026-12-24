"""Builds the plugin registration catalog (the text file include/videlicet/plugin_registry.hpp parses) from the JSON of ida_plugin_parameters.py.

usage: python -I plugin_catalog_build.py [--plugin-dir <the unit's plugin directory, read only>] [--gui <gui_*.json of ida_plugin_gui_status.py>]... <out catalog.txt> <params_*.json> [...]

One `PLUGIN <name> <type> <folder> <use_lod> <incomplete> <gui_state>` line per evRegisterPlugin call (incomplete = 1 when a registration could not be evaluated: its PARAM lines are
then not written, the engine answers PARAMETER GET of it as not reconstructed), then one `PARAM` line per registered parameter, in call order
(see the SDK header viz\\src\\evPlugin_PLUGINEXTERN.h for the signatures). A call whose arguments could not be evaluated is reported on stderr and skipped, never
guessed. Fields on a PARAM line: kind, hidden, name, label, number, min, max, width, height, separator code, text, text2, text3, items (joined by 0x1F), data offset.
A 17th field `1` marks an info line (evRegisterInfoText) whose text, or a radio / list whose items, the plug-in builds at run time: neither changes the data
slots, so the registration is kept and only the text / items are unknown. `dp:types` marks a list of the DataPool object types (DATAPOOL_TYPE_LISTS). `sys:cpus` marks an INT whose maximum is the machine's processor count
(GetSystemInfo dwNumberOfProcessors when the plug-in registers). `cfg:<key>` marks a default the plug-in reads from VIZ.cfg when it registers (CONFIG_DEFAULTS).
STATIC_ARGUMENTS holds arguments the interpreter missed but the decompile shows as constants, each with its evidence. A pointer argument ({"addr": X}) is read from the plug-in file itself (PeImage.static_text): a read only section as it is, a writable one only when the file
uses the address solely as a pushed argument (nothing writes it; the zero filled part is then the empty text).
The data offset is the parameter's slot in the plugin's data block as viz.exe assigns it (evRegisterParameter* 00608AC0..0060A2D0: 4 bytes per parameter in registration
order; a push button and an info text take none, a Data parameter 8, evRegisterUserData 00606CE0 adds its bytes). With `--gui`, the rules ida_plugin_gui_status.py extracted
from the file's PLUGIN_GUI_STATUS follow as `GUI <status|show> <parameter> <state> <condition>` lines (gui_state is then 0), or one `GUISTOP <reason>` line when they could not
be extracted (gui_state 1). Without `--gui`, a file that imports evSendGuiStatus / evSendGuiParameterShow gets gui_state 1 and no reason.
`use_lod` defaults to 1 (stock prints `USE_LOD` unless the plug-in calls evRegisterUseLOD(0)). `plugin_info_texts.json` carries the runtime-built info
texts and 3DMapSetting's RegionList items recovered from decompiles, and `plugin_managed_registrations.json` the complete catalog blocks of the managed
C++/CLI plug-ins whose registrations the static scan cannot see (no `evRegister*` calls in the file); both live next to this script.
"""
import json
import os
import struct
import sys

# signature argument counts (name first); the decompiled calls sometimes carry one extra leading argument (the `this` of a __thiscall thunk)
SIGNATURES = {
    "evRegisterParameterFloat": 5, "evRegisterParameterInt": 5, "evRegisterParameterBool": 3, "evRegisterParameterColor": 3, "evRegisterParameterRadio": 4,
    "evRegisterParameterString": 6, "evRegisterParameterFileSelector": 5, "evRegisterParameterDirSelector": 3, "evRegisterParameterText": 4,
    "evRegisterInfoText": 2, "evRegisterParameterList": 6, "evRegisterParameterImage": 3, "evRegisterParameterFont": 3, "evRegisterParameterHList": 7,
    "evRegisterParameterContainer": 3, "evRegisterPushButton": 3,
}
KIND = {"Float": 1, "Int": 2, "Bool": 3, "Color": 4, "Radio": 5, "PushButton": 6, "FileSelector": 7, "String": 8, "DirSelector": 9, "InfoText": 10, "Text": 11,
        "List": 12, "Image": 13, "Font": 14, "HList": 15, "Container": 16}


def escape(text):
    return text.replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n").replace("\r", "\\r")


# The plug-in file whose calls are being built (set per file by main): an {"addr": X} argument is a pointer into the file's own image, resolved by static_text.
IMAGE = None


class PeImage:
    """The sections of a PE file, enough to read the bytes a pointer argument names before the file runs."""

    def __init__(self, path):
        self.data = open(path, "rb").read()
        d = self.data
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        count = struct.unpack_from("<H", d, pe + 6)[0]
        optional = struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        self.sections = []
        for i in range(count):
            _, vsize, va, rsize, raw, _, _, _, _, flags = struct.unpack_from("<8sIIIIIIHHI", d, pe + 24 + optional + 40 * i)
            self.sections.append((self.base + va, max(vsize, rsize), rsize, raw, flags))

    def only_pushed(self, address):
        """True when every occurrence of the address in the file is the operand of a `push imm32` (0x68): nothing in the file writes through it."""
        pattern = struct.pack("<I", address)
        at = self.data.find(pattern)
        if at < 0:
            return False
        while at >= 0:
            if at == 0 or self.data[at - 1] != 0x68:
                return False
            at = self.data.find(pattern, at + 1)
        return True

    def static_text(self, address):
        """The NUL terminated text at `address` as the file is loaded, or None. A read only section is taken as it is. A writable section (initialised .data, or the
        zero filled part past its raw size) is taken only when the file uses the address solely as a pushed argument, so no code of the plug-in writes it."""
        for start, size, rsize, raw, flags in self.sections:
            if start <= address < start + size:
                offset = address - start
                writable = bool(flags & 0x80000000)
                if writable and not self.only_pushed(address):
                    return None
                if offset >= rsize:
                    return ""  # zero filled at load
                end = self.data.find(b"\0", raw + offset, raw + rsize)
                if end < 0:
                    return None
                return self.data[raw + offset:end].decode("latin-1")
        return None


# Arguments the interpreter could not evaluate but the decompile shows as constants, per (plug-in file, registration call, parameter name): argument index -> value.
STATIC_ARGUMENTS = {
    # DataInRange::onInit 10001250: strcpy(&info1[4], <the text below>) right before evRegisterParameterText("ranges", &info1[4], 359, 200); the decompiler's stack
    # layout of info1 (an OVERLAPPED buffer) defeats the interpreter
    ("datainrange.evp", "evRegisterParameterText", "ranges"): {1: {"str": "#A range description will be something like\n#     ( 0, 100 ) = BlaBla;\n"
                                                                          "#For more details press the plugin i button.\n"}},
}

# Defaults read from the configuration when the plug-in registers, per (plug-in file, parameter name): the VIZ.cfg key (PARAM field 17 `cfg:<key>`).
CONFIG_DEFAULTS = {
    # CCWMClient::Register 10001AF0: EVEREST::getMapServerParameters (viz.exe CONFIGURATION_DATA::getMapServerParameters 0055CEF0: m_MapServer.m_iDefaultImageWidth /
    # m_iDefaultImageHeight, read from SECTION MAP_SERVER) fills the two globals passed as the defaults of textureWidth / textureHeight
    ("cwmclient.evp", "textureWidth"): "MapServerDefaultImageWidth",
    ("cwmclient.evp", "textureHeight"): "MapServerDefaultImageHeight",
}


# Lists whose items the plug-in takes from the DataPool type table when it registers (PARAM field 17 `dp:types`): DataObject / DataTable / DataArray onInit
# (DataObject 10001B60) copy DataObject::getTypeNames (DataPoolLib 10009900: the sorted names of the types the *.dp files define) and append Extra_Type_<n>;
# the engine fills them from the schemas it loads (viz_engine.cpp configured()).
DATAPOOL_TYPE_LISTS = {("dataobject.evp", "Type"), ("datatable.evp", "Type"), ("dataarray.evp", "Type")}

# Runtime-built texts and lists whose values were recovered from the decompile, committed next to this script (plugin_info_texts.json):
# info_texts maps "<plugin file>|<parameter>" to the text the registration builds (Autofollow/MoViz/Rectangle/Cloth `info` lines: the concatenated
# literal strings of their PLUGIN_INIT; 3DMapSetting's info line is already a literal and is not in the file); list_items maps
# "3dmapsetting.evp|RegionList" to the names C3DMapSetting::ReadRegionsFolder 10006180 reads from plugin/data/maps/RegionList on the target unit
# (alphasort, skip directories / dot files / *.ovr, strip .txt). Without this file those parameters keep the old text_unknown mark.
def _load_overrides():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "plugin_info_texts.json")
    try:
        data = json.load(open(path, encoding="utf-8"))
    except OSError:
        return {}, {}
    def split(table):
        out = {}
        for key, value in table.items():
            file_name, name = key.split("|", 1)
            out[(file_name.lower(), name)] = value
        return out
    return split(data.get("info_texts", {})), split(data.get("list_items", {}))

INFO_TEXTS, LIST_ITEMS = _load_overrides()

# Managed C++/CLI plug-ins (I2SceneExport, I2PathRename, VizRemotingService) run their evRegister* calls through the CLR, so the
# static scan finds no calls. plugin_managed_registrations.json holds their complete catalog blocks, taken from the stock PARAMETER GET
# answers; they are emitted at their file-name position in the catalog order.
def _load_managed():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "plugin_managed_registrations.json")
    try:
        data = json.load(open(path, encoding="utf-8"))
    except OSError:
        return {}
    return {file_name: list(lines) for file_name, lines in data.get("plugins", {}).items()}

MANAGED_BLOCKS = _load_managed()


def value(arg):
    for key in ("num", "float", "str", "strs"):
        if key in arg:
            return arg[key]
    if "addr" in arg and IMAGE is not None:  # a pointer to the plug-in's own static text (PeImage.static_text); None when it cannot be read before the file runs
        return IMAGE.static_text(int(arg["addr"], 16))
    return None  # expr / unresolved addr: not a constant


def as_float(arg):
    v = value(arg)
    if isinstance(arg, dict) and "num" in arg:  # a float constant the decompiler showed as the integer bits
        return struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0] if abs(v) > 0xFFFF or v < 0 else float(v)
    return float(v) if isinstance(v, (int, float)) else None


def as_text(arg):
    v = value(arg)
    if v is None:
        return None
    if isinstance(v, int):
        return "" if v == 0 else None  # a null pointer is the empty text
    return v if isinstance(v, str) else None


def number(v):
    return "%.9g" % v


def build(calls, plugin_file, problems):
    plugins = []
    current = None
    file_incomplete = False
    offset = 0  # the next data slot (viz.exe cur_plugin[12].next_el); every registration of the file continues it (one data block per file, PluginHandler)
    pending = {}  # evRegisterPluginType / Folder / UseLOD called before evRegisterPlugin set the loader's current plugin (viz.exe 00606840 .. 006068D0), which evRegisterPlugin names

    def problem(text):  # a registration that could not be evaluated: the plugin's parameter list is incomplete and is never presented as the real one
        problems.append(text)
        if current is not None:
            current["incomplete"] = True

    for c in calls:
        if "call" not in c:
            problems.append("%s: %s" % (plugin_file, c))
            file_incomplete = True  # a function that could not be decompiled may hold registrations
            continue
        name = c["call"]
        args = c["args"]
        uncertain = c.get("uncertain")
        if uncertain and plugin_file.lower() == "datadevice.evp":
            # DataDevice.evp PLUGIN_INIT 10001F20 registers every parameter in the else branch of IDataHandlerImpl::IsMultiDataPool() == 1.
            # The target units run one DataPool (not Multi DataPool), so that branch executes; the interpreter marks the calls uncertain
            # because the condition is an imported call. Its evRegisterPluginType argument is dword_10008024 = 10 (device plugin).
            uncertain = False
        if uncertain:  # the interpreter could not decide the condition this call sits under: whether it runs is not known, so the plug-in is incomplete (never guessed)
            problem("%s: %s under a condition that could not be evaluated (function %s)" % (plugin_file, name, c.get("func", "?")))
            if name == "evRegisterPlugin":
                current = None
            continue
        if name == "evHideParameter" and not args:  # SDK header: hides the last registered parameter
            if current is not None and current["params"]:
                current["params"][-1]["hidden"] = 1
            else:
                problem("%s: evHideParameter with no parameter registered before it" % plugin_file)
            continue
        if not args:
            problem("%s: %s without arguments" % (plugin_file, name))
            continue
        if name == "evRegisterPlugin":
            text = as_text(args[-1])
            if text is None:
                current = None  # the calls that follow belong to a plugin that cannot be named
                problems.append("%s: plugin name not constant: %s" % (plugin_file, args))
                continue
            if any(pl["name"] == text for pl in plugins):
                current = None  # a second entry point of the file registering the plugin again (the same helper reached from another root): not a second plugin
                pending = {}
                continue
            current = {"name": text, "type": 1, "folder": "", "lod": True, "params": [], "incomplete": False}  # evRegisterUseLOD default: stock prints USE_LOD unless evRegisterUseLOD(0)
            current.update(pending)
            pending = {}
            plugins.append(current)
            offset = 0  # evRegisterPlugin 00606810 names a new Plugin whose data block starts at 0 (parameter_id restarts too)
            continue
        if current is None:
            if name == "evRegisterPluginFolder":
                pending["folder"] = as_text(args[-1]) or ""
            elif name == "evRegisterPluginType":
                v = value(args[-1])
                if isinstance(v, int):
                    pending["type"] = v
            elif name == "evRegisterUseLOD":
                v = value(args[-1])
                if isinstance(v, int):
                    pending["lod"] = bool(v)
            continue
        if name == "evRegisterPluginFolder":
            current["folder"] = as_text(args[-1]) or ""
        elif name == "evRegisterPluginType":
            v = value(args[-1])
            if plugin_file.lower() == "datadevice.evp":
                v = 10  # dword_10008024 in PLUGIN_INIT 10001F20
            current["type"] = v if isinstance(v, int) else current["type"]
        elif name == "evRegisterUseLOD":
            v = value(args[-1])
            current["lod"] = bool(v) if isinstance(v, int) else current["lod"]
        elif name == "evHideParameter":
            hide = as_text(args[-1])
            for p in current["params"]:
                if p["name"] == hide:
                    p["hidden"] = 1
        elif name == "evRegisterUserData":  # 00606CE0: the slot pointer advances by the requested bytes
            v = value(args[-1])
            if isinstance(v, int):
                offset += v
            else:
                problem("%s: evRegisterUserData with a computed size: %s" % (plugin_file, args))
        elif name in SIGNATURES:
            want = SIGNATURES[name]
            if len(args) == want + 1:
                args = args[1:]  # drop the leading `this`
            if len(args) != want:
                problem("%s: %s has %d arguments, expected %d" % (plugin_file, name, len(args), want))
                continue
            kind_name = name.replace("evRegisterParameter", "").replace("evRegister", "")
            if kind_name == "PushButton":
                kind_name = "PushButton"
            override = STATIC_ARGUMENTS.get((plugin_file.lower(), name, as_text(args[0])))
            if override:
                args = [override.get(i, a) for i, a in enumerate(args)]
            p = {"kind": KIND[kind_name], "hidden": 0, "name": as_text(args[0]), "label": "", "number": 0.0, "min": 0.0, "max": 0.0, "width": 0, "height": 0,
                 "sep": 0, "text": "", "text2": "", "text3": "", "items": []}
            ok = p["name"] is not None
            try:
                if kind_name in ("Float", "Int"):
                    p["label"] = as_text(args[1])
                    vals = [as_float(a) for a in args[2:5]]
                    if kind_name == "Int":
                        vals = [float(value(a)) if isinstance(value(a), (int, float)) else None for a in args[2:5]]
                        key = CONFIG_DEFAULTS.get((plugin_file.lower(), p["name"]))
                        if key and vals[0] is None and None not in vals[1:]:
                            vals[0], p["default_config"] = 0.0, key
                        if args[4] == {"sys": "cpus"} and None not in vals[:2]:  # emulate_registration.py: GetSystemInfo's dwNumberOfProcessors (SoftClip preferred_cpu)
                            vals[2], p["system_max"] = 0.0, "cpus"
                    ok = ok and None not in vals
                    p["number"], p["min"], p["max"] = vals if ok else (0, 0, 0)
                elif kind_name in ("Bool", "Color"):
                    p["label"] = as_text(args[1])
                    v = value(args[2])
                    ok = ok and isinstance(v, int)
                    p["number"] = int(v & 0xFFFFFFFF) if kind_name == "Color" and ok else float(v or 0)  # exact 32 bit color (float loses the low bits)
                elif kind_name == "Radio":
                    p["label"] = as_text(args[1])
                    p["number"] = float(value(args[2]))
                    items = value(args[3])
                    if items == 0:  # a null table: evRegisterParameterRadio / List / HList 006099B0 .. accept `valuelabels == nullptr` (no entries)
                        items = []
                    if items is None and (plugin_file.lower(), p["name"]) in LIST_ITEMS:
                        items = list(LIST_ITEMS[(plugin_file.lower(), p["name"])])
                    if items is None and (plugin_file.lower(), p["name"]) in DATAPOOL_TYPE_LISTS:
                        items, p["items_source"] = [], "dp:types"
                    elif items is None and p["name"] is not None:  # a table filled at run time (a folder listing, ...): the items are unknown, the slot and default are not
                        items, p["text_unknown"] = [], 1
                        problems.append("%s: %s %s: items not constant, kept as unknown" % (plugin_file, name, p["name"]))
                    ok = ok and isinstance(items, list)
                    p["items"] = items or []
                elif kind_name == "String":
                    p["label"] = as_text(args[1])
                    p["text"] = as_text(args[2])
                    p["min"], p["max"] = float(value(args[3])), float(value(args[4]))
                    p["text2"] = as_text(args[5])
                    ok = ok and p["text"] is not None and p["text2"] is not None
                elif kind_name == "FileSelector":
                    p["label"] = as_text(args[1])
                    p["text2"], p["text"], p["text3"] = as_text(args[2]), as_text(args[3]), as_text(args[4])  # path, file, filter -> printed {file} {path} {filter}
                    p["text"], p["text2"] = p["text"], p["text2"]
                    ok = ok and None not in (p["text"], p["text2"], p["text3"])
                elif kind_name == "DirSelector":
                    p["label"] = as_text(args[1])
                    p["text"] = as_text(args[2])
                    ok = ok and p["text"] is not None
                elif kind_name == "Text":
                    p["text"] = as_text(args[1])
                    p["width"], p["height"] = int(value(args[2])), int(value(args[3]))
                    ok = ok and p["text"] is not None
                elif kind_name == "InfoText":
                    # the text of an info line is often built at run time (a version or a sprintf): it takes no data slot (00609EB0), so the other parameters stay
                    # exact; the line is kept with its text marked unknown (the 17th PARAM field) instead of dropping the whole registration
                    p["text"] = as_text(args[1])
                    if p["text"] is None and p["name"] is not None:
                        override = INFO_TEXTS.get((plugin_file.lower(), p["name"]))
                        if override is not None:
                            p["text"] = override
                        else:
                            p["text"], p["text_unknown"] = "", 1
                            problems.append("%s: evRegisterInfoText %s: text not constant, kept as unknown" % (plugin_file, p["name"]))
                elif kind_name == "List":
                    p["label"] = as_text(args[1])
                    p["number"] = float(value(args[2]))
                    items = value(args[3])
                    if items == 0:  # a null table: evRegisterParameterRadio / List / HList 006099B0 .. accept `valuelabels == nullptr` (no entries)
                        items = []
                    if items is None and (plugin_file.lower(), p["name"]) in LIST_ITEMS:
                        items = list(LIST_ITEMS[(plugin_file.lower(), p["name"])])
                    if items is None and (plugin_file.lower(), p["name"]) in DATAPOOL_TYPE_LISTS:
                        items, p["items_source"] = [], "dp:types"
                    elif items is None and p["name"] is not None:  # a table filled at run time (a folder listing, ...): the items are unknown, the slot and default are not
                        items, p["text_unknown"] = [], 1
                        problems.append("%s: %s %s: items not constant, kept as unknown" % (plugin_file, name, p["name"]))
                    ok = ok and isinstance(items, list)
                    p["items"] = items or []
                    p["width"], p["height"] = int(value(args[4])), int(value(args[5]))
                elif kind_name in ("Image", "Font", "Container"):
                    p["label"] = as_text(args[1])
                    p["text"] = as_text(args[2])
                    ok = ok and p["text"] is not None
                elif kind_name == "HList":
                    p["label"] = as_text(args[1])
                    p["number"] = float(value(args[2]))
                    items = value(args[3])
                    if items == 0:  # a null table: evRegisterParameterRadio / List / HList 006099B0 .. accept `valuelabels == nullptr` (no entries)
                        items = []
                    if items is None and (plugin_file.lower(), p["name"]) in LIST_ITEMS:
                        items = list(LIST_ITEMS[(plugin_file.lower(), p["name"])])
                    if items is None and (plugin_file.lower(), p["name"]) in DATAPOOL_TYPE_LISTS:
                        items, p["items_source"] = [], "dp:types"
                    elif items is None and p["name"] is not None:  # a table filled at run time (a folder listing, ...): the items are unknown, the slot and default are not
                        items, p["text_unknown"] = [], 1
                        problems.append("%s: %s %s: items not constant, kept as unknown" % (plugin_file, name, p["name"]))
                    ok = ok and isinstance(items, list)
                    p["items"] = items or []
                    p["sep"] = int(value(args[4]))
                    p["width"], p["height"] = int(value(args[5])), int(value(args[6]))
                elif kind_name == "PushButton":
                    p["label"] = as_text(args[1])
                    ok = ok and p["label"] is not None
            except (TypeError, ValueError):
                ok = False
            if not ok or p["label"] is None and kind_name not in ("Text", "InfoText"):
                problem("%s: %s not evaluated: %s" % (plugin_file, name, args))
                continue
            p["offset"] = offset
            if kind_name not in ("PushButton", "InfoText"):  # evRegisterPushButton 00609580 and evRegisterInfoText 00609EB0 take no slot
                offset += 4
            current["params"].append(p)
            if c.get("unordered"):
                current["unordered"] = True
    if file_incomplete:
        for pl in plugins:
            pl["incomplete"] = True
    return plugins


def gui_state_flag(plugin_dir, file_name):
    """1 when the plugin binary imports evSendGuiStatus or evSendGuiParameterShow (it can change the enabled / shown state of its parameters at run time), else 0. Reads
    the unit's own .evp read only; without a plugin directory the flag is unknown and written as 1 (the conservative value: Plugin DATA GET then stays an explicit error)."""
    if plugin_dir is None:
        return 1
    try:
        with open(os.path.join(plugin_dir, file_name), "rb") as f:
            data = f.read()
    except OSError:
        return 1
    return 1 if (b"evSendGuiStatus" in data or b"evSendGuiParameterShow" in data) else 0


def main():
    args = sys.argv[1:]
    plugin_dir = None
    gui = {}  # plugin file name -> entry of ida_plugin_gui_status.py
    while args and args[0] in ("--plugin-dir", "--gui"):
        if args[0] == "--plugin-dir":
            plugin_dir = args[1]
        else:
            for path, entry in json.load(open(args[1], encoding="utf-8")).items():
                gui[path.replace("\\", "/").split("/")[-1].lower()] = entry
        args = args[2:]
    out, files = args[0], args[1:]
    problems = []
    plugins = []
    entries = {}  # plug-in file name (lower case) -> [path, entry]: a later emulated entry (emulate_registration.py, "replaces") patches the scan's
    for path in files:
        for plugin_path, entry in json.load(open(path, encoding="utf-8")).items():
            key = plugin_path.replace("\\", "/").split("/")[-1].lower()
            if entry.get("replaces"):
                if entry.get("error"):
                    problems.append("%s: emulation of %s: %s" % (plugin_path, entry["replaces"], entry["error"]))
                    continue
                if key not in entries:
                    problems.append("%s: emulated calls without a scan entry" % plugin_path)
                    continue
                scan = entries[key][1]
                replaced = set(entry["replaces"].split(","))
                at = [i for i, c in enumerate(scan["calls"]) if c.get("func") in replaced]
                if entry.get("prefix"):  # the emulation stopped part way: its calls replace the scan's first ones, pair by pair
                    pairs = list(zip(at, entry["calls"]))
                    if len(entry["calls"]) > len(at) or any(scan["calls"][i].get("call") != c["call"] or as_text((scan["calls"][i].get("args") or [{}])[0]) not in
                                                           (None, as_text((c.get("args") or [{}])[0])) for i, c in pairs):
                        problems.append("%s: emulated calls of %s do not pair with the scan's" % (plugin_path, entry["replaces"]))
                        continue
                    for i, c in pairs:
                        scan["calls"][i] = c
                    continue
                if not at:
                    problems.append("%s: the scan has no calls of %s" % (plugin_path, entry["replaces"]))
                    continue
                scan["calls"] = scan["calls"][:at[0]] + entry["calls"] + [c for c in scan["calls"][at[0]:] if c.get("func") not in replaced]
                continue
            entries[key] = [plugin_path, entry]
    for plugin_path, entry in entries.values():
        if True:
            if entry.get("error"):
                problems.append("%s: %s" % (plugin_path, entry["error"]))
                continue
            file_name = plugin_path.replace("\\", "/").split("/")[-1]
            global IMAGE
            IMAGE = None
            for candidate in (plugin_path, os.path.join(plugin_dir, file_name) if plugin_dir else None):
                if candidate and os.path.isfile(candidate):
                    IMAGE = PeImage(candidate)
                    break
            for plugin in build(entry["calls"], file_name, problems):
                plugin["file"] = file_name
                plugin["gui_state"] = gui_state_flag(plugin_dir, file_name)
                plugin["gui_rules"], plugin["gui_stop"] = [], ""
                g = gui.get(file_name.lower())
                if plugin["gui_state"] and g is not None:
                    if g.get("unsupported"):
                        plugin["gui_stop"] = g["unsupported"]
                    else:
                        plugin["gui_rules"] = g.get("rules", [])
                        plugin["gui_state"] = 0
                plugins.append(plugin)
    lines = ["# plugin registrations (tests/recon/plugin_catalog_build.py): PLUGIN <name> <type> <folder> <use_lod> <incomplete> <gui_state>, PARAM kind hidden name label number min max width height sep text text2 text3 items offset, GUI status|show name state cond valid, GUISTOP reason"]
    # Order of the catalog = the order of the plugin files, ordinal and ignoring case (what NTFS hands FindFirstFile; the engine loads its plugin directory in that
    # order, so FUNCTION GET_BUILT_IN lists in it). This is an assumption: the loader was not decompiled; then the order of registration inside one file.
    output_blocks = []
    for pl in plugins:
        block = ["PLUGIN\t%s\t%d\t%s\t%d\t%d\t%d" % (escape(pl["name"]), pl["type"], escape(pl["folder"]), 1 if pl["lod"] else 0, 1 if pl["incomplete"] else 0, pl["gui_state"])]
        for p in ([] if pl["incomplete"] else pl["params"]):  # an incomplete registration is listed by name and type only
            block.append("PARAM\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\t%s\t%s\t%s\t%s\t%d" % (
                p["kind"], p["hidden"], escape(p["name"]), escape(p["label"] or ""), (str(int(p["number"])) if p["kind"] == 4 else number(p["number"])), number(p["min"]), number(p["max"]), p["width"], p["height"],
                p["sep"], escape(p["text"] or ""), escape(p["text2"] or ""), escape(p["text3"] or ""), "\x1f".join(escape(i) for i in p["items"]), p["offset"])
                + ("\tcfg:" + p["default_config"] if p.get("default_config") else "\tsys:" + p["system_max"] if p.get("system_max") else "\t" + p["items_source"] if p.get("items_source") else "\t1" if p.get("text_unknown") else ""))
                # 17th field: `1` = the text / items are not known (built at run time); `cfg:<key>` = the default is the VIZ.cfg value of <key>
        if pl["gui_stop"]:
            block.append("GUISTOP\t%s" % escape(pl["gui_stop"]))
        for r in pl["gui_rules"]:
            block.append("GUI\t%s\t%s\t%s\t%s\t%s" % (r["kind"], escape(r["name"]), escape(r["state"]), escape(r["cond"]), escape(r.get("valid", ""))))
        output_blocks.append((pl["file"].upper(), 0, block))
    seen_files = {pl["file"].lower() for pl in plugins}
    for file_name, block in MANAGED_BLOCKS.items():
        if file_name.lower() in seen_files:
            continue
        output_blocks.append((file_name.upper(), 1, block))
    for _, _, block in sorted(output_blocks, key=lambda item: (item[0], item[1])):
        lines.extend(block)
    with open(out, "w", encoding="latin-1", newline="\n") as f:  # 1:1 bytes: the plug-in texts are single byte (Windows-1252) strings
        f.write("\n".join(lines) + "\n")
    complete = [p for p in plugins if not p["incomplete"]]
    print("%d plugins, %d complete (%d parameters), %d incomplete, %d complete ones with calls outside PLUGIN_INIT (unordered); %d problems" % (
        len(plugins), len(complete), sum(len(p["params"]) for p in complete), len(plugins) - len(complete), sum(1 for p in complete if p.get("unordered")), len(problems)),
        file=sys.stderr)
    print("GUI state: %d plugins with rules (%d rules), %d with a GUISTOP reason, %d flagged without a reason (no --gui entry)" % (
        sum(1 for p in plugins if p["gui_rules"]), sum(len(p["gui_rules"]) for p in plugins), sum(1 for p in plugins if p["gui_stop"]),
        sum(1 for p in plugins if p["gui_state"] and not p["gui_stop"])), file=sys.stderr)
    for problem in problems:
        print("  " + problem, file=sys.stderr)


main()
