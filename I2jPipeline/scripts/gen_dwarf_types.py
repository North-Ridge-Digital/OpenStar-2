#!/usr/bin/env python3
"""Generate include/TwcDwarfTypes.h -- the shared "DWARF type universe" umbrella.

Run with: python -I scripts/gen_dwarf_types.py
Reads include_raw/<build>/types_twc.h + types_enums.h + types_external.h (DWARF dumps,
read-only) and emits ONE guarded definition of every TWC-owned / vendor-SDK
type, so the per-CU headers can include it instead of carrying divergent
anonymous copies of shared types (defect class F1 in docs/BUILD_STATUS.md).

Scope rule: include items whose DWARF decl path is TWC/vendor
(../I2jGstLib/, ../I2jPipeline/, I2JR_libtsii/, TwcDolbyDecoderApi/,
DolbyDecSdk/, TwcGstSdk/), EXCLUDE items owned by system SDK headers
(c:/mingw/, C:/MinGW/ -- glib/gst/windows types come from the real headers,
and redefining them fights those headers).

Guard scheme (must match the per-CU headers and syntax_stubs/dwarf_prelude.h):
  typedef  <...> Name;   ->  #ifndef TWCTYPE_Name_DEFINED
  struct/union/enum body ->  #ifndef TWCTAG_<tag>_DEFINED   (tag verbatim,
                              _anon_<hex> tags renamed to the tree-canonical
                              _twcanon_<hex> spelling)
Emission order: enum/struct/union bodies need their typedef names, typedefs of
enum tags need the enum bodies -> enums, then typedefs, then struct/union
bodies topologically sorted on by-value member dependencies.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
RAW = os.path.join(ROOT, "include_raw", os.environ.get("I2J_BUILD", "hd"))
OUT = os.path.join(ROOT, "include", "TwcDwarfTypes.h")

SYSTEM_PATH = re.compile(r"(?i)^(c:/mingw|c:\\mingw|c:/windows|c:/program files)")

ITEM_START = re.compile(r"^(struct|union|enum)\s+([_A-Za-z][_A-Za-z0-9]*)\s*\{")
TYPEDEF = re.compile(r"^typedef\s+.+;\s*(?:/\*.*)?$")
DECL = re.compile(r"/\*\s*([^\s*]+?):(\d+)")

ANON_TAG = re.compile(r"\b_anon_([0-9a-f]{2,8})\b")


def canon(text):
    """_anon_<hex> -> _twcanon_<hex> (tree-canonical tag spelling)."""
    return ANON_TAG.sub(lambda m: "_twcanon_" + m.group(1), text)


def decl_of(line):
    m = DECL.search(line)
    return (m.group(1), m.group(2)) if m else (None, None)


def parse_items(path):
    items = []
    with open(path, encoding="utf-8") as f:
        lines = f.read().splitlines()
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("/*") or not line.strip():
            i += 1
            continue
        m = ITEM_START.match(line)
        if m:
            kind, tag = m.group(1), m.group(2)
            block = [line]
            i += 1
            while i < len(lines):
                block.append(lines[i])
                if lines[i].startswith("};"):
                    break
                i += 1
            dfile, dline = decl_of(block[0])
            items.append({"kind": "body", "bkind": kind, "tag": tag,
                          "text": "\n".join(block), "decl": (dfile, dline)})
            i += 1
            continue
        if TYPEDEF.match(line):
            m2 = re.search(r"typedef\s+(?:struct|union|enum)\s+([_A-Za-z][_A-Za-z0-9]*)\s+([_A-Za-z][_A-Za-z0-9]*)\s*;", line)
            name = None
            mfp = re.search(r"\(\s*\*\s*([_A-Za-z][_A-Za-z0-9]*)\s*\)", line)
            if mfp:
                name = mfp.group(1)
            else:
                mm = re.search(r"\s([_A-Za-z][_A-Za-z0-9]*)\s*;", line)
                if mm:
                    name = mm.group(1)
            dfile, dline = decl_of(line)
            items.append({"kind": "typedef", "name": name,
                          "tagref": m2.group(1) if m2 else None,
                          "text": line.split("/*")[0].rstrip(),
                          "decl": (dfile, dline)})
            i += 1
            continue
        i += 1
    return items


def keep(it):
    dfile = it["decl"][0]
    # _TIME_DYNAMIC_ZONE_INFORMATION is defined by <windows.h> (timezoneapi.h);
    # the TwcLog.c CU records its own copy in DWARF -- do not redefine it.
    if it.get("tag") == "_TIME_DYNAMIC_ZONE_INFORMATION":
        return False
    if dfile is None:
        return False
    return not SYSTEM_PATH.match(dfile.replace("\\", "/"))


TYPEWORD = re.compile(
    r"^\s{4}(?:(?:const|volatile)\s+)?(?:(?:struct|union|enum)\s+)?"
    r"([_A-Za-z][_A-Za-z0-9]*)\s*(?:\[\d+\])?\s+([_A-Za-z][_A-Za-z0-9]*)\s*(?:\[\d+\])?\s*;")


def fix_member_arrays(text):
    """types_twc.h renders some array members as `int [2] name;` -- make it C."""
    text = re.sub(r"^(\s+(?:const |volatile )?(?:struct |union |enum )?[_A-Za-z][_A-Za-z0-9]*)[ \t]+\[(\d+)\] ([_A-Za-z][_A-Za-z0-9]*);",
                  lambda m: "%s %s[%s];" % (m.group(1), m.group(3), m.group(2)),
                  text, flags=re.M)
    # DWARF varargs render as `void ...`; C spells the last parameter `...`
    text = text.replace("void ...", "...")
    return text


def body_value_deps(text, typedef_to_tag):
    """by-value member dependencies of a body on other tags (typedefs or tags)."""
    deps = set()
    for line in text.splitlines():
        code = line.split("/*")[0]
        if "*" in code or "(" in code or ":" in code:
            continue
        m = TYPEWORD.match(code)
        if not m:
            continue
        tname = m.group(1)
        deps.add(typedef_to_tag.get(tname, tname))
    return deps


def main():
    items = []
    for fn in ("types_twc.h", "types_enums.h", "types_external.h"):
        items.extend(parse_items(os.path.join(RAW, fn)))
    items = [it for it in items if keep(it)]

    # dedupe identical (kind,text) repeats across the dumps
    seen = set()
    uniq = []
    for it in items:
        key = (it["kind"], canon(it["text"]))
        if key in seen:
            continue
        seen.add(key)
        uniq.append(it)
    items = uniq

    typedefs = [it for it in items if it["kind"] == "typedef"]
    bodies = [it for it in items if it["kind"] == "body"]
    enum_bodies = [b for b in bodies if b["bkind"] == "enum"]
    agg_bodies = [b for b in bodies if b["bkind"] in ("struct", "union")]

    # -- enum collision policy (see docs/BUILD_STATUS.md F1) ------------------
    # (a) identical enumerator sets (the same enum recorded under two CU paths,
    #     e.g. the acmod enum of TwcDbyDec.c/gstdbyenc.c) merge to ONE body;
    # (b) enums whose enumerator NAMES collide but whose contents differ are
    #     file-local (PROP_*/ARG_*/SIGNAL_* property ordinals, per-CU acmod
    #     copies): C gives enumerators TU-wide scope, so they cannot live in a
    #     shared header at all -- they stay .c-local where the code needs them
    #     (src/TwcDbyDec.c, src/gstdbyenc.c, src/TwcInputSelector.c,
    #     src/TwcVideoAyuvToNv12.c keep their own copies).
    def enumbag(b):
        return tuple(re.findall(
            r"^\s{4}([_A-Za-z][_A-Za-z0-9]*)\s*=\s*(-?\d+)", b["text"], re.M))

    by_content = {}
    for b in enum_bodies:
        by_content.setdefault(enumbag(b), []).append(b)
    merged = list(by_content.items())   # [(content, [bodies...]), ...]
    name_owners = {}
    for content, group in merged:
        for n, _val in content:
            name_owners.setdefault(n, set()).add(id(group))
    dropped = []
    final_enums = []
    for content, group in merged:
        clash = any(len(name_owners[n]) > 1 for n, _val in content)
        if clash:
            for b in group:
                dropped.append(b)
        else:
            final_enums.append(group[0])   # canonical body = first dump copy
            for b in group[1:]:
                dropped.append(b)          # duplicate copy of the same enum

    typedef_to_tag = {}
    for t in typedefs:
        if t["tagref"] and t["name"]:
            typedef_to_tag[canon(t["name"])] = canon(t["tagref"])

    # -- vendor struct backfill ----------------------------------------------
    # types_external.h SUMMARIZES external structs (size + member names only),
    # so vendor-SDK structs embedded by value (ddpi_udc_* of the DolbyDec SDK)
    # have no body in the dumps.  syntax_stubs/dwarf_prelude.h carries the full
    # DWARF-derived bodies (same provenance) under _twct_<hex> tags -- backfill
    # them here renamed to _twcanon_<hex> so the umbrella is self-contained.
    prelude = os.path.join(ROOT, "syntax_stubs", "dwarf_prelude.h")
    prelude_bodies = {}
    prelude_by_tag = {}
    if os.path.exists(prelude):
        for b in parse_items(prelude):
            if b["kind"] == "body":
                m = re.match(r"_(?:twct|twcanon|anon)_([0-9a-f]{2,8})$", b["tag"])
                if m:
                    prelude_bodies[m.group(1)] = b
                prelude_by_tag[canon(b["tag"])] = b
    body_tags = {canon(b["tag"]) for b in agg_bodies}
    backfilled = []
    for t in typedefs:
        if not t["tagref"]:
            continue
        tag = canon(t["tagref"])
        if tag in ("_TIME_DYNAMIC_ZONE_INFORMATION",):
            continue                       # <windows.h> defines this one
        m = re.match(r"_twcanon_([0-9a-f]{2,8})$", tag)
        if tag in body_tags:
            continue
        dfile = (t["decl"][0] or "").replace("\\", "/")
        if SYSTEM_PATH.match(dfile):
            continue                       # real SDK header owns it
        pb = prelude_by_tag.get(tag) or (prelude_bodies.get(m.group(1)) if m else None)
        if pb is None:
            continue                       # not DWARF-recovered anywhere
        text = canon(pb["text"]).replace("_twct_", "_twcanon_")
        if m:
            text = re.sub(r"^(struct|union|enum)\s+_twcanon_[0-9a-f]+",
                          lambda mm: "%s _twcanon_%s" % (mm.group(1), m.group(1)),
                          text)
        # prelude renders array members as `int [2] name;` -- make it C
        text = re.sub(r"^(\s+\S.*?)[ \t]+\[(\d+)\] ([_A-Za-z][_A-Za-z0-9]*);",
                      lambda mm: "%s %s[%s];" % (mm.group(1), mm.group(3), mm.group(2)),
                      text, flags=re.M)
        backfilled.append({"kind": "body", "bkind": pb["bkind"],
                           "tag": pb["tag"] if not m else "_twcanon_" + m.group(1),
                           "text": text,
                           "decl": t["decl"]})
        body_tags.add(tag)
    agg_bodies = agg_bodies + backfilled

    # topological order for struct/union bodies on by-value deps
    by_tag = {canon(b["tag"]): b for b in agg_bodies}
    ordered = []
    done = set()
    remaining = list(by_tag.keys())
    while remaining:
        progress = False
        for tag in list(remaining):
            deps = body_value_deps(by_tag[tag]["text"], typedef_to_tag)
            deps &= set(by_tag.keys())
            if deps <= done:
                ordered.append(by_tag[tag])
                done.add(tag)
                remaining.remove(tag)
                progress = True
        if not progress:          # cycle (should not happen): keep dump order
            for tag in remaining:
                ordered.append(by_tag[tag])
            break

    # typedefs: tag typedefs first (in dump order), then the rest
    tag_typedefs = [t for t in typedefs if t["tagref"]]
    other_typedefs = [t for t in typedefs if not t["tagref"]]

    out = []
    out.append("/* TwcDwarfTypes.h -- GENERATED umbrella of the shared DWARF type universe.")
    out.append(" * Source: include_raw/types_twc.h + types_enums.h + types_external.h (DWARF")
    out.append(" * .debug_info of I2JPipeline.exe); regenerate with")
    out.append(" *   python -I scripts/gen_dwarf_types.py")
    out.append(" * Every definition is wrapped in its TWCTYPE_<Name>_DEFINED /")
    out.append(" * TWCTAG_<tag>_DEFINED guard -- the same guards the per-CU headers and")
    out.append(" * syntax_stubs/dwarf_prelude.h use -- so whichever definition is seen first")
    out.append(" * wins and later copies are skipped.  Include this before any per-CU type")
    out.append(" * copy to keep the headers consistent as a set (defect class F1).")
    out.append(" *")
    out.append(" * Scope: TWC-owned and vendor-SDK types only.  GLib/GStreamer/MinGW system")
    out.append(" * types are deliberately NOT redefined here (include_raw/types_external.h")
    out.append(" * lists them; the real SDK headers own them).  Anonymous DWARF tags are")
    out.append(" * spelled _twcanon_<hex> (the tree's canonical form of the dumps' _anon_<hex>).")
    out.append(" * Each declaration keeps its DWARF decl_file:decl_line provenance.")
    out.append(" */")
    out.append("#pragma once")
    out.append("")
    out.append("#ifndef _WIN32_WINNT")
    out.append("#define _WIN32_WINNT 0x0601   /* PIP_ADAPTER_ADDRESSES & friends */")
    out.append("#endif")
    out.append("#include <glib.h>")
    out.append("#include <glib-object.h>")
    out.append("#include <gst/gst.h>")
    for _h in ("gstadapter", "gstbasesink", "gstbasesrc", "gstbasetransform",
               "gstbytereader", "gstcollectpads", "gstpushsrc"):
        out.append("#include <gst/base/%s.h>" % _h)  # 1.0.7 has no gst/base/base.h
    out.append("#include <gst/audio/audio.h>")
    out.append("#include <gst/video/video.h>")
    for _h in ("audio/gstaudioencoder", "audio/gstaudiodecoder",
               "video/gstvideofilter", "video/gstvideoencoder"):
        out.append("#include <gst/%s.h>" % _h)  # not pulled in by audio.h/video.h in 1.0.7
    out.append("#include <stdio.h>")
    out.append("#include <winsock2.h>   /* iptypes.h guards its structs on _WINSOCK2API_ */")
    out.append("#include <windows.h>")
    out.append("#include <iptypes.h>")
    out.append("#include <iphlpapi.h>")
    out.append("")

    def emit_body(b):
        tag = canon(b["tag"])
        guard = "TWCTAG_%s_DEFINED" % tag
        text = fix_member_arrays(canon(b["text"]))
        out.append("#ifndef %s" % guard)
        out.append("#define %s" % guard)
        out.append("%s  /* %s:%s */" % (text, b["decl"][0], b["decl"][1]))
        out.append("#endif /* %s */" % guard)
        out.append("")

    def emit_typedef(t):
        name = t["name"] or "<anon>"
        guard = "TWCTYPE_%s_DEFINED" % name
        text = fix_member_arrays(canon(t["text"]))
        out.append("#ifndef %s" % guard)
        out.append("#define %s" % guard)
        out.append("%s  /* %s:%s */" % (text, t["decl"][0], t["decl"][1]))
        out.append("#endif /* %s */" % guard)
        out.append("")

    out.append("/* ---- enumeration bodies (DW_TAG_enumeration_type)")
    out.append(" *      identical CU duplicates merged to one body; file-local enums with")
    out.append(" *      colliding enumerator names (PROP_ , ARG_ , SIGNAL_ property ordinals)")
    out.append(" *      deliberately NOT defined here -- they stay .c-local (C gives")
    out.append(" *      enumerators TU scope) ---- */")
    out.append("")
    for b in final_enums:
        emit_body(b)
    out.append("/* ---- typedefs (DW_TAG_typedef) ---- */")
    out.append("")
    for t in tag_typedefs:
        emit_typedef(t)
    for t in other_typedefs:
        emit_typedef(t)
    out.append("/* ---- struct/union bodies (DW_TAG_structure_type / union_type),")
    out.append(" *      topologically ordered on by-value member dependencies ---- */")
    out.append("")
    for b in ordered:
        emit_body(b)

    out.append("/* The per-CU headers wrap their own DWARF type copies in")
    out.append(" *   #ifndef TWCG3_SHARED_TYPES")
    out.append(" * ('gate pass A takes them from twc_all_types.h').  This umbrella is that")
    out.append(" * shared-types provider, so define the macro and let those copies drop. */")
    out.append("#ifndef TWCG3_SHARED_TYPES")
    out.append("#define TWCG3_SHARED_TYPES 1")
    out.append("#endif")

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    print("wrote %s: %d enums (%d dropped: %d file-local collisions, %d CU duplicates),"
          " %d typedefs, %d struct/union bodies" % (
              OUT, len(final_enums), len(dropped),
              sum(1 for c, g in merged if any(len(name_owners[n]) > 1 for n, _ in c) for b in g),
              sum(len(g) - 1 for c, g in merged if not any(len(name_owners[n]) > 1 for n, _ in c)),
              len(tag_typedefs) + len(other_typedefs), len(ordered)))
    if dropped:
        with open(os.path.join(ROOT, "scripts", "tables_generated.txt"), "a", encoding="utf-8") as f:
            f.write("\n=== gen_dwarf_types.py: enum bodies NOT in TwcDwarfTypes.h ===\n")
            for b in dropped:
                f.write("%s  %s:%s  (%s)\n" % (canon(b["tag"]), b["decl"][0], b["decl"][1],
                                               "file-local enumerator collision / CU duplicate"))


if __name__ == "__main__":
    main()
