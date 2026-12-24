#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Build the syntax-gate shim for GROUP 3 in scripts/group3/gate/shim/.

  twc_all_types.h       -- FULL canonical DWARF type dump (all TWC structs/
                           enums/typedefs; used when compiling src/ files).
  twc_types_narrow.h    -- the same minus the types owned by GROUP 3's headers
                           (used when compiling include/<name>.h standalone).
  glib_ext_typedefs.h / gst_ext_typedefs.h -- the external one-liner typedefs
                           from include_raw/types_external.h.
  <foreign TWC header stand-ins> -- each just pulls in TwcDwarfTypes.h.

TwcDwarfTypes.h selects full/narrow by the TWCG3_SHARED_TYPES macro.
"""

import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import gen_headers as G  # noqa: E402
import refine as R  # noqa: E402

SHIM = Path(__file__).parent / "gate" / "shim"
EXT = Path(r"G:\I2jPipeline\include_raw\types_external.h")

FOREIGN = [
    "I2JPipeline.h", "TwcShmIpc.h", "TwcShmRpc.h", "TwcSys.h", "TwcVitc.h",
    "TwcTsPgmMgr.h", "TwcPrcMgr.h", "TwcOutMgr.h", "TwcCcQueue.h",
    "TwcCcDebug.h", "TwcFrameTestData.h", "TwcDpiScte35.h",
    "TwcInputSelector.h", "TwcFileDecodeBin.h", "TwcOs.h", "TwcLocalMutex.h",
    "TwcTsMpe.h", "TwcMpeg.h", "TwcA52MetaQueue.h", "TwcBarAvBin.h",
]


SHIM_ENUMS = {"GstDebugLevel", "GstPadProbeType", "GstPadProbeReturn",
              "GstFlowReturn", "GstStateChange", "GstStateChangeReturn",
              "GstState", "GstFormat", "GstQueryType", "GstMapFlags",
              "GLogLevelFlags", "GstVideoFormat", "GstState2"}


SHIM_ENUM_PREFIXES = ("GST_LEVEL_", "GST_PAD_PROBE_", "GST_FLOW_", "GST_STATE_", "GST_MAP_", "GST_FORMAT_", "GST_QUERY_", "GST_VIDEO_FORMAT_", "GST_CLOCK_", "GST_MEM_", "GST_SEEK_")


def main():
    SHIM.mkdir(parents=True, exist_ok=True)
    typedefs, structs, enums = G.parse_types()
    tag_to_canon = G.canonical(structs, enums)
    name_of = {}
    for text, name, _d, _l in typedefs:
        m = re.match(r"typedef (?:struct|enum|union) (\w+)(?: (\w+))?$", text)
        if m:
            ctag = tag_to_canon.get(m.group(1), (m.group(1),))[0]
            name_of.setdefault(ctag, m.group(2) or name)

    owned = set()
    for mod in R.OWNED:
        b = mod.lower()
        owned |= {b + ".h", b + ".c"}

    def mine(decl):
        return G.basename(decl) in owned

    def emit_dump(include_mine):
        out = []
        # forward typedefs for every canonical struct/union
        fwd = set()
        for tag, (ctag, _k) in tag_to_canon.items():
            if ctag != tag:
                continue
            nm = name_of.get(ctag)
            if not nm:
                continue
            decl = structs.get(ctag, (None, "", 0))[1]
            is_mine = mine(decl)
            if is_mine and not include_mine:
                fwd.add("typedef %s %s %s;   /* owned by a GROUP 3 header */" % (G.KIND.get(ctag, "struct"), ctag, nm))
        for f in sorted(fwd):
            out.append(f)
        # plain typedefs (dupe CU copies rewritten to the canonical tag)
        emitted = set()
        for text, nm_, decl, ln in typedefs:
            if "(*" in text or not (include_mine or not mine(decl)):
                continue
            tag_m = re.match(r"typedef (?:struct|enum|union) (\w+)(?: (\w+))?$", text)
            if tag_m:
                ctag = tag_to_canon.get(tag_m.group(1), (tag_m.group(1),))[0]
                key = tag_m.group(2) or tag_m.group(1)
                if key in emitted:
                    continue
                emitted.add(key)
                text = re.sub(r"^(typedef (?:struct|enum|union)) \w+",
                             r"\1 " + ctag, text)
            out.append("%s;  /* %s:%d */" % (text, decl, ln))
        # enums (canonical)
        seen = set()
        global ENUM_SEEN
        ENUM_SEEN = set()
        for tag, (members, decl, ln, _sz) in sorted(enums.items(), key=lambda kv: kv[1][2]):
            ctag = tag_to_canon[tag][0]
            if ctag in seen or tag_to_canon[tag][0] != tag:
                continue
            if not include_mine and mine(decl):
                continue
            if G.basename(decl) not in owned and (
                    decl.lower().startswith("c:/mingw") or "mingw32" in decl.lower()
                    or "include/win" in decl.lower() or "include/stdio" in decl.lower()):
                continue   # system enum (windows.h / glib / gst): real or shim headers own it
            names = set(re.findall(r"^[ \t]*(\w+)[ \t]*=", "\n".join(members), re.M))
            if names & ENUM_SEEN:
                continue
            if any(n.startswith(SHIM_ENUM_PREFIXES) for n in names):
                continue
            ENUM_SEEN |= names
            seen.add(ctag)
            nm = name_of.get(ctag, ctag)
            out.append("enum %s {  /* %s:%d */" % (ctag, decl, ln))
            out.extend(members)
            out.append("};")
            out.append("typedef enum %s %s;" % (ctag, nm))
        # structs (canonical)
        seen = set()
        for tag, (members, decl, ln, _sz) in sorted(structs.items(), key=lambda kv: kv[1][2]):
            ctag = tag_to_canon[tag][0]
            if ctag in seen or tag_to_canon[tag][0] != tag:
                continue
            if not include_mine and mine(decl):
                continue
            seen.add(ctag)
            nm = name_of.get(ctag, ctag)
            out.append("%s %s {  /* %s:%d */" % (G.KIND.get(ctag, "struct"), ctag, decl, ln))
            out.extend(members)
            out.append("};")
            if nm != ctag:
                out.append("typedef %s %s %s;" % (G.KIND.get(ctag, "struct"), ctag, nm))
        # function-pointer typedefs last
        for text, _n, decl, ln in typedefs:
            if "(*" in text and (include_mine or not mine(decl)):
                out.append("%s;  /* %s:%d */" % (text, decl, ln))
        return out

    full = ["#ifndef TWCG3_ALL_TYPES_H", "#define TWCG3_ALL_TYPES_H",
            "/* FULL canonical DWARF type dump (generated; see gen_types_dump.py) */",
            "#include <glib.h>", "#include <gst/gst.h>", "#include <windows.h>",
            "#include <stdio.h>", ""]
    full += emit_dump(True)
    full += ["", "#endif"]
    (SHIM / "twc_all_types.h").write_text("\n".join(full) + "\n", encoding="utf-8")

    narrow = ["#ifndef TWCG3_NARROW_TYPES_H", "#define TWCG3_NARROW_TYPES_H",
              "/* DWARF type dump minus GROUP 3 owned types (generated) */",
              "#include <glib.h>", "#include <gst/gst.h>", "#include <windows.h>",
              "#include <stdio.h>", ""]
    narrow += emit_dump(False)
    narrow += ["", "#endif"]
    (SHIM / "twc_types_narrow.h").write_text("\n".join(narrow) + "\n", encoding="utf-8")

    # external one-liner typedefs split glib/gst
    gl, gst = [], []
    for line in EXT.read_text(encoding="utf-8", errors="replace").split("\n"):
        if not line.startswith("typedef"):
            continue
        if "(*" in line or re.match(r"^typedef .* \w+;$", line):
            if "gstreamer" in line:
                gst.append(line)
            elif "glib" in line or "gobject" in line:
                gl.append(line)
    (SHIM / "glib_ext_typedefs.h").write_text(
        "#ifndef G3_GLIB_EXT\n#define G3_GLIB_EXT\n/* external glib typedefs (types_external.h) */\n"
        + "\n".join(gl) + "\n#endif\n", encoding="utf-8")
    (SHIM / "gst_ext_typedefs.h").write_text(
        "#ifndef G3_GST_EXT\n#define G3_GST_EXT\n/* external GStreamer typedefs (types_external.h) */\n"
        + "\n".join(gst) + "\n#endif\n", encoding="utf-8")

    # foreign TWC header stand-ins
    for h in FOREIGN:
        (SHIM / h).write_text(
            "/* gate stand-in for the not-recovered %s */\n#include \"TwcDwarfTypes.h\"\n" % h,
            encoding="utf-8")
    print("shim generated in", SHIM)


if __name__ == "__main__":
    main()
