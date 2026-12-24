#!/usr/bin/env python3
"""Render include_raw/types_*.h from the harvested DWARF JSON (cu_manifest.json + dwarf_types.json).

Outputs (<out-dir>, normally include_raw/<build>):
  types_twc.h        - TWC-owned structs/unions/typedefs/enums, full rendering (priority)
  types_enums.h      - ALL enumeration types with full enumerator lists (property enums flagged)
  types_external.h   - SUMMARY of glib/GStreamer/MinGW system types (not exhaustive)
  types_prototypes.h - function prototypes with DWARF parameter names (bodies + TWC decls)

Run: python -I render_types.py <dwarf_types.json> <cu_manifest.json> <out_dir> [hd|jr]
Every declaration is traceable: source file:line from DWARF decl_file/decl_line is commented.
"""
import json
import os
import re
import sys
from collections import OrderedDict

EXTERNAL_PAT = re.compile(
    r"(c:/minw|mingw32|/include/|\\\\include\\\\|glib-2\.0|gstreamer-1\.0|/gtk/)",
    re.I)


def is_external(decl_file, name=""):
    df = decl_file or ""
    if "twcgstsdk" in df.lower():
        return False
    return bool(EXTERNAL_PAT.search(df))


class Types:
    def __init__(self, t, m):
        self.items = {}       # die_off -> item
        self.subranges = {}   # parent die_off -> subrange item
        self.cu_off = {}      # cu_name -> cu header off
        for c in m["cus"]:
            self.cu_off[c["cu_name"]] = c["cu_off"]
        for key in ("structs", "typedefs", "enums", "subprograms",
                    "base_types", "derived_types"):
            for it in t.get(key, []):
                it = dict(it)
                it["_group"] = key
                if key == "structs":
                    it["kind"] = it.get("kind", "structure_type")
                elif key == "typedefs":
                    it["kind"] = "typedef"
                elif key == "enums":
                    it["kind"] = "enumeration_type"
                elif key == "subprograms":
                    it["kind"] = "subprogram"
                elif key == "base_types":
                    it["kind"] = "base_type"
                self.items[it["die_off"]] = it
                if it["kind"] == "subrange_type":
                    par = it.get("parent")
                    if par is not None:
                        self.subranges.setdefault(par, it)

    def resolve(self, ref, cu_name=None):
        """ref is (form,value) JSON pair; returns item or None."""
        if not ref:
            return None
        form, val = ref[0], ref[1]
        if form == "cu_ref":
            base = self.cu_off.get(cu_name) if cu_name else None
            # fall back: scan (refs are CU-local; die map keys are absolute)
            if base is None:
                cand = [off for off in self.items if off == val]
                return self.items.get(val) if val in self.items else None
            return self.items.get(base + val)
        return self.items.get(val)


def type_expr(ty, ref, cu_name, depth=0):
    """Standalone C type expression for ref (no declarator)."""
    if ref is None:
        return "void"   # DWARF: absent DW_AT_type == void
    if depth > 24:
        return "/*deep*/int"
    it = ty.resolve(ref, cu_name)
    if it is None:
        return "void /*UNRESOLVED-TYPE-REF*/"
    k = it["kind"]
    if k in ("base_type", "typedef"):
        return it.get("name") or "int"
    if k == "structure_type":
        return "struct %s" % (it.get("name") or ("_anon_%x" % it["die_off"]))
    if k == "union_type":
        return "union %s" % (it.get("name") or ("_anon_%x" % it["die_off"]))
    if k == "class_type":
        return "struct %s /*DW_TAG_class_type*/" % (it.get("name") or ("_anon_%x" % it["die_off"]))
    if k == "enumeration_type":
        return "enum %s" % (it.get("name") or ("_anon_%x" % it["die_off"]))
    if k == "pointer_type":
        inner = it.get("type_ref")
        if inner is None:
            return "void *"
        return "%s *" % type_expr(ty, inner, it.get("cu"), depth + 1)
    if k in ("reference_type", "rvalue_reference_type"):
        amp = "&" if k == "reference_type" else "&&"
        return "%s %s /*ref*/" % (type_expr(ty, it.get("type_ref"), it.get("cu"), depth + 1), amp)
    if k in ("const_type", "volatile_type", "restrict_type", "packed_type"):
        qual = {"const_type": "const", "volatile_type": "volatile",
                "restrict_type": "restrict", "packed_type": "packed"}[k]
        inner = it.get("type_ref")
        if inner is None:
            return "void %s *" % qual
        return "%s %s" % (qual, type_expr(ty, inner, it.get("cu"), depth + 1))
    if k == "array_type":
        inner = it.get("type_ref")
        sr = ty.subranges.get(it["die_off"])
        n = "?"
        if sr:
            if sr.get("count") is not None:
                n = sr["count"]
            elif sr.get("upper_bound") is not None:
                n = sr["upper_bound"] + 1
        return "%s [%s]" % (type_expr(ty, inner, it.get("cu"), depth + 1), n)
    if k == "subroutine_type":
        return "%s (*)()" % type_expr(ty, it.get("type_ref"), it.get("cu"), depth + 1)
    return "void /*kind:%s*/" % k


def decl_for(ty, ref, name, cu_name, depth=0):
    """Declarator-aware rendering: handles arrays and function pointers."""
    if ref is None:
        return ("void " + name).strip() or "void"
    it = ty.resolve(ref, cu_name)
    if it is not None:
        k = it["kind"]
        if k == "array_type":
            inner = it.get("type_ref")
            sr = ty.subranges.get(it["die_off"])
            n = "?"
            if sr:
                if sr.get("count") is not None:
                    n = sr["count"]
                elif sr.get("upper_bound") is not None:
                    n = sr["upper_bound"] + 1
            return "%s %s[%s]" % (type_expr(ty, inner, it.get("cu"), depth + 1), name, n)
        if k == "pointer_type":
            tgt = ty.resolve(it.get("type_ref"), it.get("cu"))
            if tgt is not None and tgt["kind"] == "subroutine_type":
                ret = type_expr(ty, tgt.get("type_ref"), tgt.get("cu"), depth + 1)
                params = ", ".join(
                    (decl_for(ty, p.get("type_ref"), p.get("name") or "", tgt.get("cu"), depth + 1)
                     or "void") for p in tgt.get("params") or [])
                if not params:
                    params = "void"
                return "%s (*%s)(%s)" % (ret, name, params)
    return "%s %s" % (type_expr(ty, ref, cu_name, depth + 1), name)


def src_tag(it):
    df = it.get("decl_file")
    ln = it.get("decl_line")
    if df:
        return "/* %s:%s */" % (df, ln if ln is not None else "?")
    return "/* decl: unknown */"


def enum_sig(e):
    return (e.get("name"), tuple((v.get("name"), v.get("value")) for v in e.get("values") or []))


def main():
    types_json, manifest_json, out_dir = sys.argv[1], sys.argv[2], sys.argv[3]
    build = sys.argv[4] if len(sys.argv) > 4 else "hd"
    label = {"hd": "IntelliStar 2 HD", "jr": "IntelliStar 2 Jr"}.get(build, build)
    t = json.load(open(types_json, encoding="utf-8"))
    m = json.load(open(manifest_json, encoding="utf-8"))
    ty = Types(t, m)

    hdr_common = (
        "/* Reconstructed from DWARF .debug_info of I2JPipeline.exe "
        "(TWC %s I2jPipeline build '%s', MinGW/GCC 4.7.0, DWARF v2).\n" % (label, build) +
        ""
        " * GENERATED FILE - traceability: each declaration carries its DWARF "
        "decl_file:decl_line provenance in a comment.\n"
        " * Do not edit by hand; refine into include/*.h instead. */\n\n")

    # ---------- classify ----------
    def is_twc(it):
        return not is_external(it.get("decl_file"), it.get("name"))

    structs = [it for it in ty.items.values() if it["kind"] in ("structure_type", "union_type", "class_type")]
    typedefs = [it for it in ty.items.values() if it["kind"] == "typedef"]
    enums = [it for it in ty.items.values() if it["kind"] == "enumeration_type"]
    subs = [it for it in ty.items.values() if it["kind"] == "subprogram"]

    def dedupe(items):
        out = OrderedDict()
        for it in sorted(items, key=lambda x: (x.get("name") or "~", x["die_off"])):
            nm = it.get("name")
            if nm:
                key = nm
            else:
                # anonymous: dedupe identical declarations repeated across CUs
                body = tuple((mm.get("name"), str(mm.get("type_ref")))
                             for mm in (it.get("members") or [])) or enum_sig(it)[1]
                key = ("_anon", it.get("decl_file"), it.get("decl_line"), body)
            if key not in out:
                out[key] = it
        return list(out.values())

    twc_structs = dedupe([s for s in structs if is_twc(s)])
    twc_typedefs = dedupe([s for s in typedefs if is_twc(s)])
    twc_enums = dedupe([e for e in enums if is_twc(e)])
    ext_structs = dedupe([s for s in structs if not is_twc(s)])
    ext_typedefs = dedupe([s for s in typedefs if not is_twc(s)])
    ext_enums = dedupe([e for e in enums if not is_twc(e)])

    # ---------- types_twc.h ----------
    p = [hdr_common,
         "/* TWC-owned types: structs/unions, typedefs and enums declared in TWC sources\n"
         " * (I2jGstLib/, I2JR_libtsii/, I2jPipeline/, TwcGstSdk/ headers). */\n\n"]
    for s in twc_structs:
        kw = {"structure_type": "struct", "union_type": "union", "class_type": "struct"}[s["kind"]]
        nm = s.get("name") or ("_anon_%x" % s["die_off"])
        p.append("%s %s {  %s  /* size %s */\n" % (kw, nm, src_tag(s), s.get("byte_size")))
        for mem in s.get("members") or []:
            p.append("    %s;  /* +%s%s */\n" % (
                decl_for(ty, mem.get("type_ref"), mem.get("name") or "_anon_member", s.get("cu")),
                mem.get("data_member_location"),
                ", bitfield" if mem.get("bit_size") else ""))
        p.append("};\n\n")
    for td in twc_typedefs:
        nm = td.get("name") or ("_anon_%x" % td["die_off"])
        p.append("typedef %s;  %s\n" % (decl_for(ty, td.get("type_ref"), nm, td.get("cu")), src_tag(td)))
    p.append("\n")
    for e in twc_enums:
        p.append(render_enum(ty, e))
    open(os.path.join(out_dir, "types_twc.h"), "w", encoding="utf-8").write("".join(p))

    # ---------- types_enums.h ----------
    p = [hdr_common,
         "/* ALL DWARF enumeration types with full enumerator lists.\n"
         " * Property enums (PROP_* -> GObject property ordinals, e.g. PROP_DEBUG_STR,\n"
         " * PROP_DRC_MODE/PROP_DRCOPT) are marked; TWC enums first. */\n\n"]
    for e in twc_enums:
        p.append(render_enum(ty, e))
    p.append("/* ===== external (glib / GStreamer / MinGW) enums ===== */\n\n")
    for e in ext_enums:
        p.append(render_enum(ty, e))
    open(os.path.join(out_dir, "types_enums.h"), "w", encoding="utf-8").write("".join(p))

    # ---------- types_external.h (summary) ----------
    p = [hdr_common,
         "/* SUMMARY of external types (glib-2.0 / GStreamer-1.0 / MinGW system headers).\n"
         " * Not exhaustive by design: typedefs are one-liners; structs are listed with\n"
         " * size and member names only. Full glib/gst definitions belong to the SDK headers,\n"
         " * not to this reconstruction. */\n\n"]
    p.append("/* ---- typedefs (%d unique) ---- */\n" % len(ext_typedefs))
    for td in ext_typedefs:
        nm = td.get("name") or ("_anon_%x" % td["die_off"])
        p.append("typedef %s;  %s\n" % (decl_for(ty, td.get("type_ref"), nm, td.get("cu")), src_tag(td)))
    p.append("\n/* ---- structs/unions (%d unique): size + member names ---- */\n" % len(ext_structs))
    for s in ext_structs:
        kw = {"structure_type": "struct", "union_type": "union", "class_type": "struct"}[s["kind"]]
        nm = s.get("name") or ("_anon_%x" % s["die_off"])
        mems = ", ".join((mm.get("name") or "?") for mm in (s.get("members") or [])[:24])
        more = "" if len(s.get("members") or []) <= 24 else ", ..."
        p.append("%s %s;  /* size %s; members: %s%s  %s */\n" % (
            kw, nm, s.get("byte_size"), mems, more, src_tag(s)))
    open(os.path.join(out_dir, "types_external.h"), "w", encoding="utf-8").write("".join(p))

    # ---------- types_prototypes.h ----------
    body_fns = {}
    for c in m["cus"]:
        for f in c["functions"]:
            if f.get("low_pc"):
                body_fns[f["name"]] = (c, f)
    p = [hdr_common,
         "/* Function prototypes recovered from DWARF DW_TAG_subprogram (parameter names\n"
         " * included). Section 1: functions with bodies in this binary (0x401000-... code).\n"
         " * Section 2: TWC-header declarations (extern/imported APIs). */\n\n"]
    p.append("/* ===== 1. defined functions (%d) ===== */\n\n" % len(subs_with_body(subs)))
    for it in sorted(subs_with_body(subs), key=lambda x: (x.get("name") or "")):
        p.append(render_proto(ty, it) + "  %s  /* ea=0x%x */\n" % (src_tag(it), it.get("low_pc") or 0))
    decls = [it for it in subs if not it.get("low_pc") and is_twc(it)]
    p.append("\n/* ===== 2. TWC declared prototypes (%d unique) ===== */\n\n" % len(dedupe(decls)))
    for it in dedupe(decls):
        p.append(render_proto(ty, it) + "  %s\n" % src_tag(it))
    open(os.path.join(out_dir, "types_prototypes.h"), "w", encoding="utf-8").write("".join(p))

    print("types_twc.h: %d structs, %d typedefs, %d enums" % (len(twc_structs), len(twc_typedefs), len(twc_enums)))
    print("types_enums.h: %d enums total" % (len(twc_enums) + len(ext_enums)))
    print("types_external.h: %d typedefs, %d structs (summary)" % (len(ext_typedefs), len(ext_structs)))
    print("types_prototypes.h: %d bodies, %d decls" % (len(subs_with_body(subs)), len(dedupe(decls))))


def subs_with_body(subs):
    return [s for s in subs if s.get("low_pc")]


def render_enum(ty, e):
    nm = e.get("name") or ("_anon_%x" % e["die_off"])
    vals = e.get("values") or []
    isprop = any(re.match(r"^PROP(_|$)", v.get("name") or "") for v in vals)
    flag = "  /* PROPERTY ENUM (GObject property ids) */" if isprop else ""
    out = ["enum %s {  %s%s\n" % (nm, src_tag(e), flag)]
    for v in vals:
        out.append("    %s = %s,\n" % (v.get("name") or "?", v.get("value")))
    out.append("};\n\n")
    return "".join(out)


def render_proto(ty, it):
    ret = type_expr(ty, it.get("type_ref"), it.get("cu"))
    name = it.get("name") or ("_anon_%x" % it["die_off"])
    params = it.get("params") or []
    plist = []
    for pr in params:
        if pr.get("name") == "...":
            plist.append("...")
        else:
            plist.append(decl_for(ty, pr.get("type_ref"), pr.get("name") or "", it.get("cu")))
    return "%s %s(%s);" % (ret, name, ", ".join(plist) if plist else "void")


if __name__ == "__main__":
    main()
