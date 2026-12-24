#!/usr/bin/env python3
"""Group-0 refinement support: build per-CU declarations + syntax-gate stubs.

Reads the harvested DWARF data (.ida/hd/dwarf_types.json,
cu_manifest.json) and re-parses the PE for DW_TAG_variable / DW_AT_external
flags (not kept by the original harvest), then emits:

  scripts/group0_decls.json            per-CU functions + file-scope variables
                                       (rendered prototypes, static/export flags)
  scripts/syntax_stubs/dwarf_prelude.h   ALL DWARF types, full definitions
  scripts/syntax_stubs/dwarf_funcs.h     prototypes of imports + exported funcs
  scripts/syntax_stubs/dwarf_globals.h   extern declarations of exported globals
  scripts/syntax_stubs/<header>.h        include shims for the gcc -fsyntax-only
                                         gate (each pulls in dwarf_prelude.h)

Everything rendered here is DWARF-derived (with decl_file:decl_line provenance);
the stub files are SYNTAX-CHECK SCAFFOLDING ONLY and are never part of src/.

Run:  python -I scripts/group0_types.py
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import i2jpaths                    # noqa: E402
ROOT = i2jpaths.REPO

import render_types as rt          # noqa: E402  (harvest renderer: Types + resolve)
import dwarf_parse as dp           # noqa: E402  (harvest DWARF reader)

STUBS = os.path.join(HERE, "syntax_stubs")

# CUs owned by refinement group 0 (raw export out_file basenames).
MY_CUS = {
    "I2JPipeline.c", "TwcSys.c", "gstdbyenc.c", "TwcCcDebug.c", "TwcDbyDec.c",
    "TwcEss.c", "TwcGfxSrc.c", "TwcInputSelector.c", "TwcMultiOutMgr.c",
    "TwcPadMonitor.c", "TwcStarDataBin.c", "TwcTsMpe.c", "TwcVideoAyuvToNv12.c",
    "mpegtsbase.c", "mpegtsmux_aac.c", "TwcVitc.c",
}

# Include names used by the refined sources; the gate resolves each of them to
# a shim -> dwarf_prelude.h (the REAL headers are glib/GStreamer/MinGW/TwcGstSdk).
STUB_HEADERS = [
    "glib.h", "gobject/gobject.h", "gobject/gvalue.h", "gobject/gparamspecs.h",
    "gmodule.h",
    "gst/gst.h", "gst/gstinfo.h", "gst/gstpad.h", "gst/gstelement.h",
    "gst/gstbin.h", "gst/gstbus.h", "gst/gstbuffer.h", "gst/gstcaps.h",
    "gst/gstevent.h", "gst/gstquery.h", "gst/gststructure.h", "gst/gstsegment.h",
    "gst/gstclock.h", "gst/gstchildproxy.h", "gst/gstcollect.h", "gst/gstpadprobe.h",
    "gst/base/gstbasetransform.h", "gst/base/gstbasesrc.h", "gst/base/gstbasesink.h",
    "gst/base/gstpushsrc.h", "gst/base/gstcollect.h",
    "gst/audio/audio.h", "gst/audio/gstaudioencoder.h", "gst/audio/gstaudiodecoder.h",
    "gst/audio/gstaudioclock.h",
    "gst/video/video.h", "gst/video/gstvideofilter.h", "gst/video/video-format.h",
    "gst/app/gstappsrc.h",
    "gst/net/gstnet.h",
    "windows.h", "windef.h", "winbase.h", "winnt.h", "winsock2.h", "ws2tcpip.h",
    "mmsystem.h", "process.h", "io.h", "fcntl.h", "direct.h",
    "stdio.h", "stdlib.h", "string.h", "math.h", "time.h", "errno.h",
    "stdarg.h", "ctype.h", "signal.h",
    # TWC SDK / sibling project headers (no originals recovered; see README).
    # NOTE: never stub a group-0 owned header name (I2JPipeline.h, TwcSys.h,
    # gstdbyenc.h, TwcCcDebug.h, TwcDbyDec.h, TwcEss.h, TwcGfxSrc.h,
    # TwcInputSelector.h, TwcMultiOutMgr.h, TwcPadMonitor.h, TwcStarDataBin.h,
    # TwcTsMpe.h, TwcVideoAyuvToNv12.h, mpegtsbase.h, mpegtsmux_aac.h,
    # TwcVitc.h) -- those resolve to the reconstructed include/*.h.
    "twc/TwcGstSdk.h", "twcgstsdk.h", "TwcLog.h", "TwcOs.h", "TwcVizGst.h",
    "TwcShmIpc.h", "TwcShm.h", "TwcShmRpc.h", "tsii_ioctl.h",
    "TwcMpeg.h", "TwcMpegUserData.h", "TwcOutMgr.h", "TwcCcQueue.h",
    "TwcA52MetaQueue.h", "TwcA52b.h", "TwcGstThreadInfo.h", "TwcGstUtil.h",
    "TwcPcr.h", "TwcStreamClock.h", "TwcTsSrc.h", "TwcTsPgmMgr.h",
    "TwcTsMuxEss.h", "TwcEmAudioMgr.h", "TwcQueue.h", "TwcQueueArray.h",
    "TwcAudioMixMeta.h", "TwcBarAvBin.h", "TwcDpiScte35.h", "TwcLeakCheck.h",
    "TwcNielsenEncoder.h", "TwcNetIf.h", "TwcTelnet.h", "TwcVideoMixer.h",
    "TwcH264Sei.h", "mpegtsmux.h", "mpegtsbase_shared.h", "tsdemux.h",
    "udc_api.h", "dby_dec_api.h", "TwcDolbyDecoderApi.h",
]

GUARD_RE = re.compile(r"[^A-Za-z0-9]")


def guard_for(name, kind="type"):
    """Include guard for one DWARF declaration. Tags (struct/union/enum) and
    typedefs get separate namespaces: `enum Foo` + `typedef enum Foo Foo;` are
    two declarations that must not share a guard."""
    prefix = "TWCTAG" if kind == "tag" else "TWCTYPE"
    return "%s_%s_DEFINED" % (prefix, GUARD_RE.sub("_", name or "anon"))


# ---------------------------------------------------------------- rendering
class Renderer:
    """C declaration renderer over the harvested DWARF type graph."""

    def __init__(self, ty, enum_tag_of=None):
        self.ty = ty
        self.enum_tag_of = enum_tag_of or {}
        self.struct_tag_of = {}
        self.array_alias = {}   # array die_off -> typedef name (GCC vector types)

    def resolve(self, ref, cu):
        return self.ty.resolve(ref, cu)

    def tname(self, it, anon_off):
        k = it["kind"]
        n = it.get("name")
        if k in ("base_type", "typedef"):
            return n or "int"
        if k == "structure_type":
            return "struct %s" % (self.struct_tag_of.get(it["die_off"])
                                  or n or ("_twcanon_%x" % anon_off))
        if k == "union_type":
            return "union %s" % (self.struct_tag_of.get(it["die_off"])
                                 or n or ("_twcanon_%x" % anon_off))
        if k == "class_type":
            return "struct %s" % (self.struct_tag_of.get(it["die_off"])
                                  or n or ("_twcanon_%x" % anon_off))
        if k == "enumeration_type":
            tag = self.enum_tag_of.get(it["die_off"]) or it.get("name") \
                or ("_twcanon_%x" % it["die_off"])
            return "enum %s" % tag
        return "int"

    def type_expr(self, ref, cu, depth=0):
        """Type expression without declarator name."""
        if ref is None:
            return "void"
        if depth > 30:
            return "int /*deep*/"
        it = self.resolve(ref, cu)
        if it is None:
            return "void /*UNRESOLVED*/"
        k = it["kind"]
        if k in ("base_type", "typedef", "structure_type", "union_type",
                 "class_type", "enumeration_type"):
            return self.tname(it, it["die_off"])
        if k == "pointer_type":
            inner = it.get("type_ref")
            if inner is None:
                return "void *"
            return "%s *" % self.type_expr(inner, it.get("cu"), depth + 1)
        if k in ("reference_type", "rvalue_reference_type"):
            return "%s *" % self.type_expr(it.get("type_ref"), it.get("cu"), depth + 1)
        if k in ("const_type", "volatile_type", "restrict_type", "packed_type"):
            inner = it.get("type_ref")
            if inner is None:
                return "const void *"
            sub = self.type_expr(inner, it.get("cu"), depth + 1)
            return sub if sub.startswith("const ") else "const %s" % sub
        if k == "array_type":
            ali = self.array_alias.get(it["die_off"]) \
                or self.array_alias.get(self.array_key(it))
            if ali:
                return ali
            return "%s * /*array-decays*/" % self.type_expr(
                it.get("type_ref"), it.get("cu"), depth + 1)
        if k == "subroutine_type":
            return self.fn_ptr_type(it, "", depth + 1)
        return "int /*kind:%s*/" % k

    def array_key(self, it):
        """Content identity for array types (GCC vector typedefs repeat per CU
        with distinct DIE offsets)."""
        _sr, n = self.array_len(it)
        elem = self.type_expr(it.get("type_ref"), it.get("cu"))
        return (elem, str(n))

    def array_len(self, arr_die):
        sr = self.ty.subranges.get(arr_die["die_off"])
        if sr is None:
            return None, "?"
        if sr.get("count") is not None:
            return sr, sr["count"]
        if sr.get("upper_bound") is not None:
            return sr, sr["upper_bound"] + 1
        return sr, "?"

    def param_list(self, sub, cu, depth=0):
        """Parameter list of a subprogram/subroutine_type DIE item."""
        out = []
        params = sub.get("params") or []
        for p in params:
            if p.get("name") == "..." and p.get("type_ref") is None:
                out.append("...")
                continue
            pn = p.get("name") or ""
            pt = p.get("type_ref")
            if pt is None and pn == "":
                # DW_TAG_unspecified_parameters without a name
                out.append("...")
                continue
            out.append(self.decl_for(pt, pn, p.get("cu") or cu, depth + 1))
        if not out:
            return "void"
    # keep ellipsis last; DWARF already lists it last
        return ", ".join(x if x.strip() else "int" for x in out)

    def decl_for(self, ref, name, cu, depth=0):
        """Declarator-aware rendering (arrays + function pointers)."""
        if ref is None:
            return ("void " + name).strip()
        it = self.resolve(ref, cu)
        if it is not None:
            k = it["kind"]
            if k == "array_type":
                _sr, n = self.array_len(it)
                if n == "?":
                    return "%s %s[1] /*DWARF: flexible/unknown len*/" % (
                        self.type_expr(it.get("type_ref"), it.get("cu"), depth + 1), name)
                return "%s %s[%s]" % (
                    self.type_expr(it.get("type_ref"), it.get("cu"), depth + 1), name, n)
            if k == "pointer_type":
                tgt = self.resolve(it.get("type_ref"), it.get("cu"))
                if tgt is not None and tgt["kind"] == "subroutine_type":
                    return self.fn_ptr_type(tgt, name, depth + 1)
        return "%s %s" % (self.type_expr(ref, cu, depth + 1), name)

    def fn_ptr_type(self, sub, name, depth=0):
        ret = self.type_expr(sub.get("type_ref"), sub.get("cu"), depth + 1)
        params = self.param_list(sub, sub.get("cu"), depth + 1)
        return "%s (*%s)(%s)" % (ret, name, params)

    def proto(self, sub, name=None, static=False, for_definition=False):
        """Render a function prototype/definition signature."""
        name = name or sub.get("name") or ("_anonfn_%x" % sub["die_off"])
        ret = self.type_expr(sub.get("type_ref"), sub.get("cu"))
        params = self.param_list(sub, sub.get("cu"))
        pre = "static " if static else ""
        return "%s%s %s(%s)" % (pre, ret, name, params)


def member_lines(r, st, cu, indent="    ", depth=0):
    lines = []
    members = st.get("members") or []
    if not members:
        sz = st.get("byte_size")
        lines.append("%schar _twc_opaque[%d];  /* DWARF: no member info */" %
                     (indent, (sz or 4) if (sz or 4) > 0 else 4))
        return lines
    for m in members:
        if not m.get("name"):
            continue
        decl = r.decl_for(m.get("type_ref"), m["name"], m.get("cu") or cu, depth + 1)
        bs = m.get("bit_size")
        bit = (" : %d" % bs) if bs else ""
        off = m.get("data_member_location")
        tag = "  /* +%s%s */" % (off if off is not None else "?",
                                 ", bitfield" if bs else "")
        lines.append("%s%s;%s" % (indent, decl + bit, tag))
    return lines


def struct_def_lines(r, st, kind_word, tag_name, depth=0):
    lines = ["%s %s {" % (kind_word, tag_name)]
    lines += member_lines(r, st, st.get("cu"), depth=depth + 1)
    lines.append("};")
    return lines


def topo_order(items, deps_of):
    """Kahn topological sort; items is a list of keys, deps_of(key)->iterable keys.
    On cycles the remaining items are appended in input order (and the gate
    reports anything genuinely cyclic)."""
    items_set = set(items)
    deps = {k: set(d for d in deps_of(k) if d != k and d in items_set)
            for k in items}
    users = {}
    for k, ds in deps.items():
        for d in ds:
            users.setdefault(d, []).append(k)
    out = []
    seen = set()
    ready = [k for k in items if not deps[k]]
    while ready:
        k = ready.pop()
        if k in seen:
            continue
        seen.add(k)
        out.append(k)
        for j in users.get(k, ()):
            if j not in seen:
                deps[j].discard(k)
                if not deps[j]:
                    ready.append(j)
    for k in items:
        if k not in seen:
            out.append(k)
    return out


# ---------------------------------------------------------------- main flow
def build_canon(t, ty):
    """Canonicalize the per-CU duplicate enum/struct DIEs. Shared by main()
    and the group-0 refiner so canonical tag spelling stays identical.
    Returns a dict with the renderer and the canonical maps."""
    r = Renderer(ty)
    # Anonymous enum DIEs repeat per CU with per-CU tags but identical
    # enumerators; C shares one enumerator namespace, so canonicalize every
    # enum by its value list and alias duplicate DIEs to the canonical tag.
    enum_tag_of = {}      # die_off -> canonical tag
    sig_to_tag = {}       # value-signature -> canonical tag (named wins)
    for e in t["enums"]:
        sig = tuple((v.get("name"), v.get("value")) for v in e.get("values") or [])
        nm = e.get("name")
        if sig not in sig_to_tag:
            sig_to_tag[sig] = nm or ("_twcanon_%x" % e["die_off"])
        elif nm:
            sig_to_tag[sig] = nm          # prefer a real name as canonical tag
    for e in t["enums"]:
        sig = tuple((v.get("name"), v.get("value")) for v in e.get("values") or [])
        enum_tag_of[e["die_off"]] = sig_to_tag[sig]
    r.enum_tag_of = enum_tag_of
    print("enums: %d DIEs -> %d canonical tags" % (len(t["enums"]), len(sig_to_tag)))

    # Struct/union DIEs also repeat per CU (every CU re-parses the headers).
    # Identity for a C type is its declaring location; canonicalize copies to
    # one tag so typedef dedupe and by-value member ordering stay consistent.
    import posixpath
    groups = {}
    for st in t["structs"]:
        kind = st.get("kind", "structure_type")
        if kind not in ("structure_type", "union_type", "class_type"):
            continue
        df = posixpath.normpath((st.get("decl_file") or "").replace("\\", "/"))
        key = ("decl", df, st.get("decl_line")) if df and st.get("decl_line") \
            else ("die", st["die_off"])
        groups.setdefault(key, []).append(st)
    struct_tag_of = {}
    st_canon = {}       # canonical tag -> best DIE copy
    for key, copies in groups.items():
        named = [c for c in copies if c.get("name")]
        if named:
            tag = named[0]["name"]
        else:
            tag = "_twct_%x" % min(c["die_off"] for c in copies)
        best = max(copies, key=lambda c: len(c.get("members") or []))
        st_canon.setdefault(tag, best)
        for c in copies:
            struct_tag_of[c["die_off"]] = tag
    r.struct_tag_of = struct_tag_of
    # typedef aliases of array types (GCC vector typedefs): references that
    # bypass the typedef must still render as the alias name (a function may
    # not return the raw array type). Keyed by content: array DIEs repeat per
    # CU like structs do.
    for td in t["typedefs"]:
        it = ty.resolve(td.get("type_ref"), td.get("cu"))
        if it is not None and it["kind"] == "array_type" and td.get("name") \
                and re.match(r"^__(m|v)[0-9]", td["name"]):
            r.array_alias[r.array_key(it)] = td["name"]
            r.array_alias[it["die_off"]] = td["name"]
    print("structs: %d DIEs -> %d canonical bodies" % (len(t["structs"]), len(st_canon)))

    # File-local enums (declared in a .c) that clash with other enums'
    # enumerator names (PROP_0, ACMOD_*, LAST_SIGNAL, ...) cannot share one
    # translation unit; the original build kept them per TU. Keep them out of
    # the shared prelude and hand them to the refiner for per-file emission.
    canon_enums = {}      # canonical tag -> first enum DIE item
    for e in t["enums"]:
        tag = enum_tag_of[e["die_off"]]
        canon_enums.setdefault(tag, e)
    name_count = {}
    for tag, e in canon_enums.items():
        for v in e.get("values") or []:
            name_count[v.get("name")] = name_count.get(v.get("name"), 0) + 1
    clash_names = {n for n, c in name_count.items() if c > 1 and n}

    def is_file_local_clash(e):
        df = (e.get("decl_file") or "").replace("\\", "/")
        if not df.endswith(".c"):
            return False
        return any((v.get("name") in clash_names) for v in e.get("values") or [])

    local_enum_dies = [e for e in t["enums"] if is_file_local_clash(e)]
    prelude_skip_tags = {enum_tag_of[e["die_off"]] for e in local_enum_dies
                         if not any(ty.resolve(td.get("type_ref"), td.get("cu")) is not None
                                    and ty.resolve(td.get("type_ref"), td.get("cu"))["die_off"]
                                    == e["die_off"] for td in t["typedefs"])}
    print("file-local clashing enums: %d DIEs kept per-CU (%d tags still shared)"
          % (len(local_enum_dies),
             len({enum_tag_of[e['die_off']] for e in local_enum_dies}) - len(prelude_skip_tags)))
    return {"r": r, "enum_tag_of": enum_tag_of, "struct_tag_of": struct_tag_of,
            "st_canon": st_canon, "prelude_skip_tags": prelude_skip_tags,
            "local_enum_dies": local_enum_dies}


def main():
    t = json.load(open(os.path.join(i2jpaths.meta_dir("hd"), "dwarf_types.json"), encoding="utf-8"))
    m = json.load(open(os.path.join(i2jpaths.meta_dir("hd"), "cu_manifest.json"), encoding="utf-8"))
    ty = rt.Types(t, m)
    canon = build_canon(t, ty)
    r = canon["r"]
    enum_tag_of = canon["enum_tag_of"]
    struct_tag_of = canon["struct_tag_of"]
    st_canon = canon["st_canon"]
    prelude_skip_tags = canon["prelude_skip_tags"]
    local_enum_dies = canon["local_enum_dies"]

    # ---- fresh DIE pass: variables + DW_AT_external flags -------------
    pe = dp.PE(i2jpaths.binary_path(os.environ.get("I2J_BINARY"), "hd"))
    dw = dp.Dwarf(pe)
    dw.parse()

    fresh_sub_ext = {}     # die_off -> bool(external)
    fresh_sub_name = {}    # die_off -> subprogram name
    fresh_var_items = []   # (cu_name, die, function_name_or_None)
    cu_root_off = {}
    for cu in dw.cus:
        dies = cu["dies"]
        root = dies[0] if dies else None
        cu_name = dp.Dwarf.av(root, "name", "?") if root else "?"
        cu_root_off[cu["off"]] = cu_name
        for die in dies:
            attrs = die["attrs"]
            if die["tag"] == "subprogram":
                fresh_sub_ext[die["off"]] = ("external" in attrs)
                fresh_sub_name[die["off"]] = dp.Dwarf.av(die, "name")
            elif die["tag"] == "variable":
                parent = die.get("parent")
                if parent == (root["off"] if root else None):
                    fresh_var_items.append((cu_name, die, None))
                else:
                    # function scope: a static lives at a fixed address
                    # (DW_OP_addr) while locals are frame-relative (DW_OP_fbreg)
                    loc = attrs.get("location")
                    loc = loc[1] if isinstance(loc, tuple) else loc
                    if isinstance(loc, (bytes, bytearray)) and loc[:1] == b"\x03":
                        fresh_var_items.append(
                            (cu_name, die, fresh_sub_name.get(parent)))

    def is_external_sub(sub):
        if sub.get("low_pc") is not None:
            return fresh_sub_ext.get(sub["die_off"], True)
        return True   # declaration-only: import or cross-CU extern

    def is_static_sub(sub):
        return (sub.get("low_pc") is not None and
                not fresh_sub_ext.get(sub["die_off"], True))

    # ---- group0_decls.json: per-CU functions + variables --------------
    decls = {}
    for cu_file in sorted(MY_CUS):
        decls[cu_file] = {"functions": [], "variables": []}
    sub_by_cu = {}
    for s in t["subprograms"]:
        cu = s.get("cu")
        base = os.path.basename((cu or "").replace("\\", "/"))
        if cu and base in MY_CUS:
            sub_by_cu.setdefault(base, []).append(s)

    for cu_file, subs in sub_by_cu.items():
        seen = set()
        # prefer DIEs that carry a body (decl-only DIEs lose the dedupe round)
        subs = sorted(subs, key=lambda s: 0 if s.get("low_pc") is not None else 1)
        for s in subs:
            if s.get("name") in seen:
                continue
            seen.add(s.get("name"))
            static = is_static_sub(s)
            decls[cu_file]["functions"].append({
                "name": s.get("name"),
                "start": s.get("low_pc"),
                "end": s.get("high_pc"),
                "decl_file": s.get("decl_file"),
                "decl_line": s.get("decl_line"),
                "static": static,
                "has_body": s.get("low_pc") is not None,
                "prototype": r.proto(s, static=False),
                "params": [
                    {"name": p.get("name"), "type": (r.decl_for(p.get("type_ref"),
                     p.get("name") or "", p.get("cu") or s.get("cu")))}
                    for p in (s.get("params") or [])
                    if not (p.get("name") == "..." and p.get("type_ref") is None)
                ],
            })

    all_vars = []
    for cu_name, die, func_name in fresh_var_items:
        attrs = die["attrs"]
        nm = dp.Dwarf.av(die, "name")
        if not nm or nm in ("__FUNCTION__", "__PRETTY_FUNCTION__", "__func__"):
            continue
        cu_file = os.path.basename((cu_name or "").replace("\\", "/"))
        ext = "external" in attrs
        decl_only = "declaration" in attrs
        vtype = r.decl_for(attrs.get("type"), nm, cu_name)
        entry = {
            "name": nm, "type": vtype, "external": ext,
            "declaration_only": bool(decl_only),
            "function": func_name,
            "decl_file": None,
            "decl_line": dp.Dwarf.av(die, "decl_line"),
            "cu": cu_file,
        }
        # decl_file in fresh DIEs is a line-table index; resolve via CU line files
        idx = dp.Dwarf.av(die, "decl_file")
        root = None
        for cu in dw.cus:
            if cu_root_off.get(cu["off"]) == cu_name:
                root = cu["dies"][0] if cu["dies"] else None
                files = dw.line_files.get(dp.Dwarf.av(root, "stmt_list")) \
                    if root is not None else None
                if files and isinstance(idx, int) and idx < len(files):
                    entry["decl_file"] = files[idx]
                break
        all_vars.append(entry)
        if cu_file in decls:
            decls[cu_file]["variables"].append(entry)

    # per-CU file-local enums (to be emitted inside the refined .c itself)
    for e in local_enum_dies:
        cu_file = os.path.basename((e.get("decl_file") or "").replace("\\", "/"))
        if cu_file in decls:
            decls[cu_file].setdefault("local_enums", []).append({
                "decl_file": e.get("decl_file"),
                "decl_line": e.get("decl_line"),
                "values": [[v.get("name"), v.get("value")] for v in e.get("values") or []],
            })

    with open(os.path.join(HERE, "group0_decls.json"), "w", encoding="utf-8") as f:
        json.dump(decls, f, indent=1)

    # ---- prelude: full type universe ----------------------------------
    os.makedirs(STUBS, exist_ok=True)
    p = []
    p.append("""/* dwarf_prelude.h -- SYNTAX-CHECK SCAFFOLDING (group 0 refinement).
 * AUTO-GENERATED by scripts/group0_types.py from the DWARF of I2JPipeline.exe
 * (.ida/dwarf_types.json).  Every declaration carries DWARF provenance.
 * NOT part of the reconstructed source: it stands in for the external header
 * set (glib-2.0, GStreamer-1.0, MinGW, TwcGstSdk) while running
 *   gcc -fsyntax-only -I include -I scripts/syntax_stubs
 * Include order: enums, typedefs, struct/union bodies (DWARF order preserved).
 */
#pragma once

#ifndef NULL
#define NULL ((void *)0)   /* real headers provide this via <stddef.h> */
#endif

/* Hex-Rays/MinGW byte- & dword-extraction helpers used verbatim by the
 * decompilation (MinGW <winnt.h> defines the byte forms; LODWORD/HIDWORD are
 * Hex-Rays pseudo-ops for the two 32-bit halves of a 64-bit slot). Defined
 * lvalue-capable because the decompilation assigns LOBYTE(x) = ... */
#ifndef LOBYTE
#define LOBYTE(a)  (((unsigned char *)&(a))[0])
#define BYTE1(a)   (((unsigned char *)&(a))[1])
#define BYTE2(a)   (((unsigned char *)&(a))[2])
#define HIBYTE(a)  (((unsigned char *)&(a))[3])
#define LOWORD(a)  (((unsigned short *)&(a))[0])
#define HIWORD(a)  (((unsigned short *)&(a))[1])
#define LODWORD(a) (((unsigned int *)&(a))[0])
#define HIDWORD(a) (((unsigned int *)&(a))[1])
#endif

/* Hex-Rays 64-bit pair pseudo-macros (hi:lo concatenation on i386). */
#ifndef __PAIR64__
#define __PAIR64__(hi, lo) (((unsigned long long)(hi) << 32) | (unsigned int)(lo))
#define __PAIR32__(hi, lo) (((unsigned int)(hi) << 16) | (unsigned short)(lo))
#endif

""")

    def emit_guarded(name, body_lines, kind="type"):
        g = guard_for(name, kind)
        p.append("#ifndef %s\n#define %s\n" % (g, g))
        p.extend(body_lines)
        p.append("\n#endif /* %s */\n\n" % g)

    # 1) base types are plain C fundamentals ("int", "unsigned int", ...):
    #    referenced by name, nothing to emit.

    # 2) enums first (enum tags may not be forward-declared in C).
    p.append("/* ===== enums ===== */\n\n")
    done = set()
    for e in t["enums"]:
        nm = r.enum_tag_of.get(e["die_off"]) or e.get("name") \
            or ("_twcanon_%x" % e["die_off"])
        if nm in done or nm in prelude_skip_tags:
            continue
        done.add(nm)
        lines = ["enum %s {" % nm]
        for v in e.get("values") or []:
            lines.append("    %s = %s," % (v.get("name") or ("_ev_%x" % e["die_off"]),
                                           v.get("value")))
        lines.append("};")
        emit_guarded(nm, [l + "\n" for l in lines], kind="tag")

    # 3) typedefs (function pointers handled declarator-aware), topologically
    #    ordered so alias chains (`typedef BYTE BOOLEAN;`) compile.
    p.append("/* ===== typedefs ===== */\n\n")
    td_by_name = {}
    for td in t["typedefs"]:
        nm = td.get("name")
        if nm and nm not in td_by_name:
            td_by_name[nm] = td
    td_decl = {}
    for nm, td in td_by_name.items():
        td_decl[nm] = r.decl_for(td.get("type_ref"), nm, td.get("cu"))
    name_pat = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")
    td_keys = list(td_by_name)

    def td_deps(nm):
        return {w for w in name_pat.findall(td_decl[nm])
                if w in td_by_name and w != nm}

    done = set()
    for nm in topo_order(td_keys, td_deps):
        if nm in done:
            continue
        done.add(nm)
        decl = td_decl[nm]
        # GCC vector types are DWARF array typedefs, but C cannot declare a
        # function returning an array (emmintrin.h _mm_* intrinsics do). Wrap
        # them in a union carrying the member names Hex-Rays uses when it
        # splats vectors (.m128i_i64 etc.): identical layout, usable as value.
        vec = re.match(r"^(.+?) (__m[0-9]+[a-z]*)\[([0-9?]+)\];$", decl + ";")
        if vec:
            elem, vname, cnt = vec.group(1), vec.group(2), int(vec.group(3))
            mname = vname.lstrip("_")     # IDA member spelling: m128i_i64 ...
            body = ["typedef union {"]
            body.append("    %s _e[%d];" % (elem, cnt))
            for w, c in ((8, cnt), (4, cnt * 2), (2, cnt * 4), (1, cnt * 8)):
                body.append("    %s %s_i%d[%d];" %
                            ({8: "long long", 4: "int", 2: "short",
                              1: "char"}[w], mname, w * 8, c))
                body.append("    unsigned %s %s_u%d[%d];" %
                            ({8: "long long", 4: "int", 2: "short",
                              1: "char"}[w], mname, w * 8, c))
            body.append("    int i[%d];   /* Hex-Rays short member spelling */"
                        % (cnt * 2))
            if elem in ("float", "double"):
                body.append("    float %s_f32[%d];" % (mname, cnt * 2))
                body.append("    double %s_f64[%d];" % (mname, cnt))
            body.append("} %s;" % vname)
            emit_guarded(nm, [l + "\n" for l in body])
            continue
        emit_guarded(nm, ["typedef %s;  %s\n" % (decl, rt.src_tag(td_by_name[nm]))])

    # 4) struct / union bodies, full; ordered so by-value members (which may
    #    reach another struct through typedef/qualifier/array chains) come after
    #    the member type's own body.
    p.append("/* ===== struct / union bodies ===== */\n\n")
    st_by_key = st_canon    # canonical tag -> representative DIE copy

    def by_value_struct(ref, cu, depth=0):
        it = ty.resolve(ref, cu)
        if it is None or depth > 24:
            return None
        k = it["kind"]
        if k in ("structure_type", "union_type", "class_type"):
            return struct_tag_of.get(it["die_off"]) \
                or it.get("name") or ("_twcanon_%x" % it["die_off"])
        if k in ("typedef", "const_type", "volatile_type", "packed_type",
                 "restrict_type", "array_type"):
            return by_value_struct(it.get("type_ref"), it.get("cu"), depth + 1)
        return None    # pointers never require the body

    def st_deps(nm):
        st = st_by_key[nm]
        out = set()
        for m in st.get("members") or []:
            d = by_value_struct(m.get("type_ref"), m.get("cu") or st.get("cu"))
            if d and d in st_by_key and d != nm:
                out.add(d)
        return out

    done = set()
    for nm in topo_order(list(st_by_key), st_deps):
        if nm in done:
            continue
        done.add(nm)
        st = st_by_key[nm]
        kind = st.get("kind", "structure_type")
        kw = "union" if kind == "union_type" else "struct"
        body = struct_def_lines(r, st, kw, nm)
        body[0] = body[0] + "  " + rt.src_tag(st)
        emit_guarded(nm, [l + "\n" for l in body], kind="tag")

    with open(os.path.join(STUBS, "dwarf_prelude.h"), "w", encoding="utf-8") as f:
        f.write("".join(p))

    # ---- funcs: extern prototypes ------------------------------------
    f_out = []
    f_out.append("""/* dwarf_funcs.h -- SYNTAX-CHECK SCAFFOLDING (group 0 refinement).
 * AUTO-GENERATED from DWARF subprogram declarations of I2JPipeline.exe:
 * imported APIs (glib/GStreamer/MinGW) + exported TWC functions.
 * File-static functions are intentionally absent.
 */
#pragma once
""")
    # Functions DEFINED in group-0 CUs are skipped (their declarations live in
    # the reconstructed include/<name>.h -- some keep the decompiler's
    # register-arg signatures and would conflict here). File-static TWC
    # helpers are skipped too (several CUs reuse names like _open/plugin_init),
    # but static inline functions from system headers (emmintrin.h _mm_*) are
    # imports and stay.
    my_defined = {s.get("name") for s in t["subprograms"]
                  if s.get("name") and s.get("low_pc") is not None
                  and os.path.basename((s.get("cu") or "").replace("\\", "/"))
                  in MY_CUS}
    seen = {}
    for s in t["subprograms"]:
        nm = s.get("name")
        if not nm or nm in my_defined:
            continue
        if (is_static_sub(s)
                and not rt.is_external(s.get("decl_file"), nm)):
            continue
        sig = r.proto(s, static=False)
        if seen.get(nm) == sig:
            continue
        if nm in seen and seen[nm] != sig:
            # same name, differing DWARF prototype (overloaded statics) -> skip
            # the later one; definitions in src/ carry their own declarations.
            continue
        seen[nm] = sig
        f_out.append("extern %s;  %s\n" % (sig, rt.src_tag(s)))
    with open(os.path.join(STUBS, "dwarf_funcs.h"), "w", encoding="utf-8") as f:
        f.write("".join(f_out))

    # ---- globals ------------------------------------------------------
    g_out = []
    g_out.append("""/* dwarf_globals.h -- SYNTAX-CHECK SCAFFOLDING (group 0 refinement).
 * AUTO-GENERATED from DWARF DW_TAG_variable (file scope, DW_AT_external).
 */
#pragma once
""")
    seen_vars = set()
    for v in all_vars:
        if not v["external"]:
            continue
        key = (v["name"], v["type"])
        if key in seen_vars:
            continue
        seen_vars.add(key)
        g_out.append("extern %s;  /* %s:%s */\n" %
                     (v["type"], v.get("decl_file") or "?", v.get("decl_line")))
    # imported data symbols (e.g. __gst_debug_min) may lack DW_TAG_variable;
    # declare the known ones with their DWARF-typical types, marked.
    g_out.append("\n/* [INFERRED-stub] imported GStreamer data symbol (from gstinfo.h).\n"
                 " * DWARF carries no DIE for it; type per GStreamer 1.x gstinfo.h. */\n")
    g_out.append("extern gint __gst_debug_min;\n")
    g_out.append("\n/* [INFERRED-stub] glib hash/equal functions referenced by address\n"
                 " * (&g_direct_hash): DWARF has no declaration DIE; signatures per\n"
                 " * glib-2.0 ghashfunc.h. */\n")
    g_out.append("extern guint g_direct_hash(gconstpointer v);\n")
    g_out.append("extern gboolean g_direct_equal(gconstpointer a, gconstpointer b);\n")
    g_out.append("extern guint g_str_hash(gconstpointer v);\n")
    g_out.append("extern gboolean g_str_equal(gconstpointer a, gconstpointer b);\n")
    g_out.append("extern void g_cclosure_marshal_generic();  /* [INFERRED-stub] "
                 "gobject marshaller (gclosure.h); used by address */\n")
    g_out.append("extern int udc_addbytes();  /* [INFERRED-stub] DolbyDecSdk "
                 "udc_api.h byte-accumulate (IDA import alias "
                 "_TwcDolbyDecoderApi_udc_addbytes) */\n")
    # GCC intrinsics the DWARF carries no declaration DIE for (static inline in
    # emmintrin.h/xmmintrin.h, fully inlined away). Signatures are the public
    # MinGW <emmintrin.h>/<xmmintrin.h> ones.
    MM_STUBS = {
        "_mm_cvtsi32_si128": "__m128i _mm_cvtsi32_si128(int __i)",
        "_mm_cvtepi16_epi32": "__m128i _mm_cvtepi16_epi32(__m128i __A)",
        "_mm_load_si128": "__m128i _mm_load_si128(const __m128i *__P)",
        "_mm_mullo_epi32": "__m128i _mm_mullo_epi32(__m128i __A, __m128i __B)",
        "_mm_shuffle_epi32": "__m128i _mm_shuffle_epi32(__m128i __A, int __mask)",
        "_mm_slli_epi32": "__m128i _mm_slli_epi32(__m128i __A, int __count)",
        "_mm_sub_epi32": "__m128i _mm_sub_epi32(__m128i __A, __m128i __B)",
        "_mm_sub_epi64": "__m128i _mm_sub_epi64(__m128i __A, __m128i __B)",
        "_mm_unpacklo_epi32": "__m128i _mm_unpacklo_epi32(__m128i __A, __m128i __B)",
        "_mm_and_si128": "__m128i _mm_and_si128(__m128i __A, __m128i __B)",
        "_mm_or_si128": "__m128i _mm_or_si128(__m128i __A, __m128i __B)",
        "_mm_mul_ps": "__m128 _mm_mul_ps(__m128 __A, __m128 __B)",
        "_mm_shuffle_ps": "__m128 _mm_shuffle_ps(__m128 __A, __m128 __B, int __mask)",
        "_mm_sub_ps": "__m128 _mm_sub_ps(__m128 __A, __m128 __B)",
        "_mm_add_ps": "__m128 _mm_add_ps(__m128 __A, __m128 __B)",
        "_mm_cvtsi64_si128": "__m128i _mm_cvtsi64_si128(long long __i)",
        "_mm_cvtsi128_si32": "int _mm_cvtsi128_si32(__m128i __A)",
    }
    raw_dir = i2jpaths.raw_dir("hd")
    used = set()
    for fn in os.listdir(raw_dir):
        if fn.endswith(".c"):
            txt = open(os.path.join(raw_dir, fn), encoding="utf-8",
                       errors="replace").read()
            used.update(re.findall(r"\b_mm_[a-z0-9_]+", txt))
    # fallback vector typedefs for names DWARF never names explicitly
    g_out.append("\n/* [INFERRED-stub] GCC vector types not named by DWARF "
                 "(emmintrin.h/xmmintrin.h layouts). */\n")
    for vt, elem, cnt, mname in (
            ("__m128", "float", 4, "m128"), ("__m128d", "double", 2, "m128d"),
            ("__m64", "long long", 1, "m64")):
        g = guard_for(vt, "type")
        g_out.append("#ifndef %s\n#define %s\ntypedef union { %s _e[%d]; "
                     "int %s_i32[%d]; %s %s_f%d[%d]; } %s;\n#endif\n" %
                     (g, g, elem, cnt, mname, (cnt * (8 if elem == "double" else
                                                      4 if elem == "float" else 8)) // 4,
                     elem, mname, 32 if elem != "double" else 64,
                     cnt if elem != "double" else cnt, vt))
    missing = [n for n in sorted(used) if n not in seen and n in MM_STUBS]
    if missing:
        g_out.append("\n/* [INFERRED-stub] GCC SIMD intrinsics with no DWARF "
                     "declaration DIE (emmintrin.h/xmmintrin.h signatures). */\n")
        for n in missing:
            g_out.append("extern %s;\n" % MM_STUBS[n])
    print("dwarf_globals.h: %d exported variables, %d intrinsic stubs"
          % (sum(1 for v in all_vars if v["external"]), len(missing)))
    with open(os.path.join(STUBS, "dwarf_globals.h"), "w", encoding="utf-8") as f:
        f.write("".join(g_out))

    # ---- include shims -------------------------------------------------
    shim = ('/* shim: syntax-gate only. Real header: %s (external SDK). */\n'
            '#pragma once\n'
            '#include "dwarf_prelude.h"\n'
            '#include "dwarf_funcs.h"\n'
            '#include "dwarf_globals.h"\n')
    for h in STUB_HEADERS:
        path = os.path.join(STUBS, h.replace("/", os.sep))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            f.write(shim % h)
    shim2 = shim % "winnt.h (Hex-Rays byte helpers)"
    with open(os.path.join(STUBS, "winnt.h"), "w", encoding="utf-8") as f:
        f.write(shim2 + """
/* Hex-Rays/MinGW byte-extraction helpers used verbatim by the decompilation.
 * Definitions match MinGW <winnt.h>; LODWORD/HIDWORD are Hex-Rays pseudo-ops
 * for the two 32-bit halves of a 64-bit slot (x86 little-endian). */
#ifndef LOBYTE
#define LOBYTE(a)  ((unsigned char)((a) & 0xff))
#define BYTE1(a)   ((unsigned char)(((a) >> 8) & 0xff))
#define BYTE2(a)   ((unsigned char)(((a) >> 16) & 0xff))
#define HIBYTE(a)  ((unsigned char)(((a) >> 24) & 0xff))
#define LOWORD(a)  ((unsigned short)((a) & 0xffff))
#define HIWORD(a)  ((unsigned short)(((a) >> 16) & 0xffff))
#define LODWORD(a) (((unsigned int *)&(a))[0])
#define HIDWORD(a) (((unsigned int *)&(a))[1])
#endif
""")

    n_fn = sum(len(v["functions"]) for v in decls.values())
    n_var = sum(len(v["variables"]) for v in decls.values())
    print("group0_decls.json: %d CUs, %d functions, %d variables" %
          (len(decls), n_fn, n_var))
    print("dwarf_prelude.h: %d enums, %d typedefs, %d struct/union bodies" %
          (len(t["enums"]), len(t["typedefs"]), len(t["structs"])))
    print("dwarf_funcs.h: %d prototypes" % len(seen))
    print("dwarf_globals.h: %d exported variables" %
          sum(1 for v in all_vars if v["external"]))
    print("shims: %d" % len(STUB_HEADERS))


if __name__ == "__main__":
    main()
