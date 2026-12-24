#!/usr/bin/env python3
"""Group-0 source refinement: decomp_raw/*.c -> src/*.c + include/*.h.

For each owned CU this produces:
  - src/<name>.c      readable source: authored file header
    (purpose, structures, GStreamer hookup, element/property inventory),
    real-world include set, DWARF file-scope statics + file-local enums,
    then every function with its traceability header (name, IDA address,
    DWARF source line), an authored one-line SUMMARY, the DWARF-rendered
    signature and the Hex-Rays body with normalized types/names.
  - include/<name>.h  public API: types owned by this CU
    (full DWARF rendering) + prototypes of its exported functions, plus a
    transitive closure of foreign type declarations they need.

Author content lives in group0_content.py. Bodies are never re-semanticized:
only type spellings are normalized and Hex-Rays temporaries renamed where
group0_content.py asserts the semantics is clear (marked [INFERRED] where
applicable).

Run:  python -I scripts/group0_refine.py [name.c ...]
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import i2jpaths                      # noqa: E402
ROOT = i2jpaths.REPO

import render_types as rt            # noqa: E402
import group0_types as g0            # noqa: E402
import group0_content as content     # noqa: E402

RAW_DIR = i2jpaths.raw_dir("hd")
SRC_DIR = os.path.join(ROOT, "src")
INC_DIR = os.path.join(ROOT, "include")

# ------------------------------------------------------------------ normalize
# Hex-Rays/decompiler type spellings -> GLib spellings.  Same type, better
# readability; applied to signatures and bodies alike.
TYPE_MAP = [
    (r"\bsigned __int64\b", "gint64"),
    (r"\bsigned __int32\b", "gint32"),
    (r"\bsigned __int16\b", "gint16"),
    (r"\bsigned __int8\b", "gint8"),
    (r"\bunsigned __int8\b", "guint8"),
    (r"\bunsigned __int16\b", "guint16"),
    (r"\bunsigned __int32\b", "guint32"),
    (r"\bunsigned __int64\b", "guint64"),
    (r"\b__int8\b", "gint8"),
    (r"\b__int16\b", "gint16"),
    (r"\b__int32\b", "gint32"),
    (r"\b__int64\b", "gint64"),
    (r"\b_BYTE\b", "guint8"),
    (r"\b_WORD\b", "guint16"),
    (r"\b_DWORD\b", "guint32"),
    (r"\b_QWORD\b", "guint64"),
    (r"\b_UNKNOWN\b", "void"),
    (r"\bshort unsigned int\b", "guint16"),
    (r"\blong long unsigned int\b", "guint64"),
    (r"\blong long int\b", "gint64"),
    (r"\bnullptr\b", "NULL"),
    (r"\bbool\b", "gboolean"),
]

# GObject's ref_count member is const in DWARF but the decompilation stores to
# it through field-slot idioms; route those writes through a cast.
REFCOUNT_STORE_RE = re.compile(
    r"\b([A-Za-z_][A-Za-z0-9_\[\]\.\->]*)\.ref_count(\s*)=(?!=)")
MEMORY_RE = re.compile(r"\bMEMORY\[([^\]]+)\]")

STRIP_PATTERNS = [
    (re.compile(r";[ \t]*//\[esp\+[0-9A-Fa-f]+h\]\s*\[ebp-[0-9A-Fa-f]+h\](?:\s*BYREF)?"), ";"),
    (re.compile(r";[ \t]*//[ \t]*(?:e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][xlh]|[sd]il?|[sb]pl?|di|bp)\b"), ";"),
    (re.compile(r"[ \t]+BYREF\b"), ""),
]

CAST_INT_RE = re.compile(
    r"\((?:int|unsigned int|guint32|gint32|DWORD|LONG|ULONG)\s*\)\s*"
    r"(\"(?:[^\"\\]|\\.)*\"|NULL\b)")
# i386 decompiler casts on string literals / data labels are type noise
CAST_BEFORE_LITERAL_RE = re.compile(
    r"\((?:[A-Za-z_][A-Za-z0-9_]*\s*\*+|[A-Za-z_][A-Za-z0-9_]*)\s*\)\s*"
    r"(\"(?:[^\"\\]|\\.)*\"|NULL\b|&unk_[0-9A-Fa-f]+\b)")

CALL_NAME_RE = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
CALL_KEYWORDS = {"if", "while", "for", "switch", "sizeof", "return", "else",
                 "do", "case", "break", "continue", "goto", "defined"}


def split_call_args(text, open_idx):
    """Given text[open_idx] == '(', return (arg_count, close_idx) honoring
    nested parens and string/char literals."""
    depth = 0
    commas = 0
    i = open_idx
    n = len(text)
    saw_token = False
    while i < n:
        ch = text[i]
        if ch in "\"'":
            q = ch
            saw_token = True
            i += 1
            while i < n and text[i] != q:
                if text[i] == "\\":
                    i += 1
                i += 1
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                return (commas + (1 if saw_token else 0)), i
        elif ch == "," and depth == 1:
            commas += 1
        elif not ch.isspace() and depth >= 1:
            saw_token = True
        i += 1
    return None, open_idx


def wrap_degenerate_calls(body, proto_arity):
    """Wrap calls whose visible argument count contradicts the DWARF prototype
    in an old-style () function-pointer cast: the decompiler lost/mangled the
    argument list at these sites (documented per-file), and C would otherwise
    reject the call."""
    out = []
    pos = 0
    changed = []
    for m in CALL_NAME_RE.finditer(body):
        name = m.group(1)
        if name in CALL_KEYWORDS or name not in proto_arity:
            continue
        if m.start() < pos:
            continue
        fixed, has_ell = proto_arity[name]
        open_idx = m.end() - 1
        argc, close_idx = split_call_args(body, open_idx)
        if argc is None:
            continue
        if has_ell and argc >= fixed:
            continue
        if argc == fixed or (fixed == 0 and argc == 0):
            continue
        out.append(body[pos:m.start()])
        out.append("((gint64 (*)())%s)(" % name)
        pos = m.end()
        changed.append((name, argc, fixed))
    out.append(body[pos:])
    return "".join(out), changed


def normalize_text(txt, ptr_names=()):
    for pat, rep in TYPE_MAP:
        txt = re.sub(pat, rep, txt)
    for pat, rep in STRIP_PATTERNS:
        txt = pat.sub(rep, txt)
    # pointer<->int casts are i386 decompiler noise: drop them where the
    # operand is a string literal, NULL, or a known pointer object
    txt = CAST_INT_RE.sub(r"\1", txt)
    txt = CAST_BEFORE_LITERAL_RE.sub(r"\1", txt)
    txt = REFCOUNT_STORE_RE.sub(r"*(guint *)&\1.ref_count\2=", txt)
    txt = MEMORY_RE.sub(r"*(guint32 *)(\1)", txt)
    if ptr_names:
        alt = "|".join(re.escape(n) for n in sorted(ptr_names, key=len, reverse=True))
        # keep casts on SUBSCRIPTED pointers ((unsigned int)a2[7] converts a
        # slot value to int on purpose); bare pointer objects are 32-bit noise
        txt = re.sub(r"\((?:int|unsigned int|guint32|gint32|DWORD|LONG|ULONG)\s*\)\s*\b(%s)\b(?!\s*\[)" % alt,
                     r"\1", txt)
    return txt


def collect_ptr_names(block):
    """Names used as pointers (pointer/array locals + pointer parameters)."""
    names = set()
    for m in re.finditer(r"\b[A-Za-z_][A-Za-z0-9_]*(?:\s+[A-Za-z_][A-Za-z0-9_]*)?\s+\*+\s*"
                        r"([A-Za-z_][A-Za-z0-9_]*(?:\s*\[[^\]]*\])?)", block):
        nm = m.group(1).split("[")[0].strip()
        names.add(nm)
    for m in re.finditer(r"\b[A-Za-z_][A-Za-z0-9_ ]*\b\s+([A-Za-z_][A-Za-z0-9_]*)\s*\[[^\]]*\]\s*;",
                         block):
        names.add(m.group(1))          # arrays decay to pointers
    for m in re.finditer(r"\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*[,)]", block.split("{", 1)[0]):
        names.add(m.group(1))
    return names


# ------------------------------------------------------------------ structure
BLOCK_RE = re.compile(r"/\* =+\n \* FUNCTION : (\S+)\n((?: \* [^\n]*\n)*) \* =+ \*/\n",
                      re.M)


def split_blocks(raw):
    """-> (preamble, [(name, header_match, body_text)])"""
    out = []
    pos = 0
    first = None
    for m in BLOCK_RE.finditer(raw):
        if first is None:
            first = m.start()
        out.append((m.group(1), m, None))
    # capture each block's code text (from end of header to start of next header)
    blocks = []
    for i, (name, m, _) in enumerate(out):
        start = m.end()
        end = out[i + 1][1].start() if i + 1 < len(out) else len(raw)
        blocks.append((name, m, raw[start:end]))
    preamble = raw[:first] if first else raw
    return preamble, blocks


SIG_RE = re.compile(r"^(.*?)^\{$", re.S | re.M)


def clean_usercall_sig(raw_sig):
    """Register-arg __usercall signatures -> ordinary C prototype text (kept
    verbatim otherwise: DWARF's prototype may disagree with the decompiler's
    split-parameter view, and the body's identifiers follow the raw)."""
    raw_sig = re.sub(r"//[^\n]*", "", raw_sig)   # IDA comments can sit in sigs
    proto = re.sub(r"@<[^>]*>", "", raw_sig)
    proto = proto.replace("__usercall ", "").replace("__cdecl ", "") \
                 .replace("__noreturn ", "")
    proto = " ".join(proto.split())          # signatures may span lines
    return normalize_text(proto)


def sig_param_names(sig):
    """Parameter names in order from a C signature/prototype string."""
    m = re.search(r"\((.*)\)", sig, re.S)
    if not m:
        return []
    inner = re.sub(r"//[^\n]*", "", m.group(1))
    names = []
    for part in re.split(r",(?![^(]*\))", inner):
        part = part.strip()
        if not part or part == "void":
            continue
        mm = re.search(r"([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^\]]*\])?\s*$", part)
        names.append(mm.group(1) if mm else "")
    return names


def prescan_usercall(raw):
    """name -> cleaned signature for every __usercall function in the raw."""
    out = {}
    _preamble, blocks = split_blocks(raw)
    for name, m, code in blocks:
        sig, _body = split_sig_body(code)
        if sig and "__usercall" in sig:
            out[name] = clean_usercall_sig(sig)
    return out


def ida_name_map(names):
    """IDA decorates colliding static names (set_ccq_5, g_define_type_id_
    _volatile_16075) and import data (___mb_cur_max). Map every observed
    spelling back to its DWARF name."""
    m = {}
    for d in names:
        cands = {d, "_" + d}
        if d.startswith("_"):
            cands.add(d.lstrip("_"))
        for c in cands:
            m[c] = d
    return m


def apply_ida_renames(txt, name_map):
    if not name_map:
        return txt
    pat = re.compile(r"\b(%s)(?:_\d+)?\b" %
                    "|".join(re.escape(c) for c in
                             sorted(name_map, key=len, reverse=True)))
    return pat.sub(lambda mm: name_map[mm.group(1)], txt)


def split_sig_body(code):
    m = SIG_RE.search(code)
    if not m:
        return None, code
    return m.group(1), code[m.end():]


# ------------------------------------------------------------------ generation
def build_header_file(cu_file, cu_path, r, t, decls, c):
    """include/<name>.h content."""
    base = cu_file[:-2]   # strip .c
    own = {"typedefs": [], "structs": [], "enums": []}

    def decl_base(df):
        return os.path.basename((df or "").replace("\\", "/"))[:-2] if df else ""

    for td in t["typedefs"]:
        if decl_base(td.get("decl_file")) == base:
            own["typedefs"].append(td)
    for st in t["structs"]:
        if decl_base(st.get("decl_file")) == base:
            own["structs"].append(st)
    for e in t["enums"]:
        if decl_base(e.get("decl_file")) == base:
            own["enums"].append(e)

    fns = [f for f in decls.get(cu_file, {}).get("functions", [])
           if f.get("has_body") and not f.get("static")]

    p = []
    hc = c.get("header_comment", "").rstrip()
    p.append("/* %s.h -- %s\n" % (base, c.get("header_title", "")))
    for ln in hc.splitlines():
        p.append((" * " + ln).rstrip() + "\n")
    p.append(" *\n"
             " * Reconstructed from I2JPipeline.exe DWARF (CU %s).\n"
             " * Types owned by this CU render with their DWARF member layout;\n"
             " * foreign types are forward declarations (full dumps: include_raw/types_*.h).\n"
             " */\n#pragma once\n\n" % cu_path)
    for inc in c.get("includes", []):
        p.append("#include <%s>\n" % inc)
    for inc in c.get("local_includes", []):
        p.append('#include "%s"\n' % inc)
    p.append("\n")

    # owned enums (only non-clashing ones; clashing PROP enums live in the .c)
    skip = c.get("_prelude_skip_tags", set())
    for e in own["enums"]:
        tag = c["_enum_tag_of"].get(e["die_off"], e.get("name"))
        if tag in skip:
            continue
        p.append("#ifndef %s\n#define %s\n" % (g0.guard_for(tag, "tag"),
                                              g0.guard_for(tag, "tag")))
        p.append("enum %s {  %s\n" % (tag, rt.src_tag(e)))
        for v in e.get("values") or []:
            p.append("    %s = %s,\n" % (v.get("name"), v.get("value")))
        p.append("};\n#endif\n\n")

    # owned typedefs + struct/union bodies (canonical copies only)
    emitted = set()
    for st in own["structs"]:
        tag = c["_struct_tag_of"].get(st["die_off"])
        if not tag or tag in emitted:
            continue
        emitted.add(tag)
        st2 = c["_st_canon"].get(tag, st)
        kind = st2.get("kind", "structure_type")
        kw = "union" if kind == "union_type" else "struct"
        p.append("#ifndef %s\n#define %s\n" % (g0.guard_for(tag, "tag"),
                                              g0.guard_for(tag, "tag")))
        body = g0.struct_def_lines(r, st2, kw, tag)
        body[0] += "  " + rt.src_tag(st2)
        for ln in body:
            p.append(ln + "\n")
        p.append("#endif\n\n")
    for td in own["typedefs"]:
        nm = td.get("name")
        if not nm or nm in emitted:
            continue
        emitted.add(nm)
        p.append("#ifndef %s\n#define %s\n" % (g0.guard_for(nm, "type"),
                                              g0.guard_for(nm, "type")))
        p.append("typedef %s;  %s\n#endif\n\n" %
                 (r.decl_for(td.get("type_ref"), nm, td.get("cu")), rt.src_tag(td)))

    if fns:
        p.append("/* ---- public API (DWARF decl lines in comments) ---- */\n\n")
    for f in sorted(fns, key=lambda x: x["name"]):
        proto = c.get("_usercall", {}).get(f["name"]) \
            or normalize_text(f["prototype"])
        extra = ""
        if f["name"] in c.get("_usercall", {}):
            extra = "  /* register-arg ABI; DWARF prototype: %s */" % \
                    normalize_text(f["prototype"])
        p.append("extern %s;  /* %s:%s */%s\n" %
                 (proto, f.get("decl_file"), f.get("decl_line"), extra))
    statics = [f["name"] for f in decls.get(cu_file, {}).get("functions", [])
               if f.get("has_body") and f.get("static")]
    if statics:
        p.append("\n/* File-static in the original build (defined in %s, not exported):\n"
                 " *   %s\n */\n" % (cu_file, ", ".join(sorted(statics))))
    return "".join(p)


def gen_source(cu_file, cu_path, raw, r, decls, c, proto_arity=None):
    """src/<name>.c content."""
    base = cu_file[:-2]
    fns = {f["name"]: f for f in decls.get(cu_file, {}).get("functions", [])
           if f.get("has_body")}
    vars_ = decls.get(cu_file, {}).get("variables", [])
    ida_map = ida_name_map(list(fns) + [v["name"] for v in vars_])
    preamble, blocks = split_blocks(raw)

    p = []
    head = (c.get("file_header") or c.get("header_comment") or "").rstrip()
    p.append("/* ===========================================================================\n")
    p.append(" * %s -- %s\n" % (cu_file, c.get("title", "")))
    for ln in head.splitlines():
        p.append((" * " + ln).rstrip() + "\n")
    p.append(" *\n"
             " * TRACEABILITY -- decompiled from I2JPipeline.exe (PE32 i386 MinGW/GCC 4.7.0,\n"
             " * DWARF v2, image base 0x400000), Hex-Rays 9.4. Original CU:\n"
             " *   %s\n"
             " * Every function keeps its FUNCTION/ADDRESS/SOURCE/DWARF header below.\n"
             " * Types are normalized to GLib spellings; DWARF names kept; renamed\n"
             " * Hex-Rays temporaries only where marked [INFERRED]. Raw output:\n"
             " *   decomp_raw/%s\n"
             " * ========================================================================= */\n\n"
             % (cu_path, cu_file))
    for inc in c.get("includes", []):
        p.append("#include <%s>\n" % inc)
    for inc in c.get("local_includes", []):
        p.append('#include "%s"\n' % inc)
    p.append('#include "%s.h"\n\n' % base)

    # file-scope statics (DWARF DW_TAG_variable, no DW_AT_external). The
    # G_DEFINE_TYPE-style registration statics appear once per inlining site;
    # they are ONE object per name, so hoist a single file-scope copy.
    seen_static = set()
    statics = []
    for v in vars_:
        if v.get("external") or v.get("declaration_only") or v["name"] in seen_static:
            continue
        seen_static.add(v["name"])
        statics.append(v)
    if statics or c.get("extra_statics"):
        p.append("/* ---- file-scope objects (DWARF DW_TAG_variable) ---- */\n\n")
        for v in statics:
            scope_note = ("originally function-scope; one shared object, hoisted"
                          if v.get("function") else "")
            p.append("static %s;  /* DWARF %s:%s %s */\n" %
                     (v["type"], v.get("decl_file"), v.get("decl_line"), scope_note))
        for line in c.get("extra_statics", []):
            p.append(line + "\n")
        p.append("\n")

    # forward declarations for the file's own static functions (class_init
    # tables reference them before their definitions, as the originals did
    # through their headers)
    static_fns = [f for f in decls.get(cu_file, {}).get("functions", [])
                  if f.get("has_body") and f.get("static")]
    if static_fns:
        p.append("/* ---- file-static functions (forward declarations) ---- */\n\n")
        for f in sorted(static_fns, key=lambda x: x["name"]):
            proto = c.get("_usercall", {}).get(f["name"]) \
                or normalize_text(f["prototype"])
            p.append("static %s;  /* %s:%s */\n" %
                     (proto, f.get("decl_file"), f.get("decl_line")))
        p.append("\n")

    # file-local enums (PROP_*/ACMOD_*... clashing names, original .c scope)
    for e in decls.get(cu_file, {}).get("local_enums", []):
        p.append("/* File-local enum (DWARF %s:%s): kept .c-local as in the original\n"
                 " * build -- its enumerator names collide with other TUs' copies. */\n"
                 % (e.get("decl_file"), e.get("decl_line")))
        p.append("enum {\n")
        for nm, val in e["values"]:
            p.append("    %s = %s,\n" % (nm, val))
        p.append("};\n\n")

    # functions
    notes = c.get("notes", {})
    renames = c.get("renames", {})
    summaries = c.get("summaries", {})
    replacements = [(re.compile(a), b) for a, b in c.get("replacements", [])]
    missing = []
    wrapped_all = []
    for name, m, code in blocks:
        sig, body = split_sig_body(code)
        f = fns.get(name)
        raw_sig = (sig or "")
        summ = summaries.get(name, "")
        if "asm fallback" in m.group(0) or (sig is None and "\tmov" in code):
            # Hex-Rays returned no C; the raw keeps IDA's asm listing. Preserve
            # it verbatim as evidence, excluded from compilation.
            hdr_lines = m.group(0).rstrip().splitlines()
            hdr_lines.insert(len(hdr_lines) - 1,
                             " * SUMMARY  : %s" % (summ or "(see asm listing)"))
            p.append("\n".join(hdr_lines) + "\n")
            p.append("/* [NOT-DECOMPILED] Hex-Rays returned no pseudo-C for this\n"
                     " * function; IDA's asm listing is preserved below verbatim\n"
                     " * (excluded from compilation). DWARF prototype: %s */\n"
                     % (normalize_text(f["prototype"]) if f else "?"))
            p.append("#if 0   /* asm listing as evidence only */\n")
            p.append(code if code.endswith("\n") else code + "\n")
            p.append("#endif\n")
            continue
        if "__usercall" in raw_sig:
            # register-arg ABI: keep the decompiled signature (the DWARF
            # prototype may not line up 1:1 with Hex-Rays' split parameters)
            proto = clean_usercall_sig(raw_sig)
        elif f is None:
            missing.append(name)
            proto = normalize_text(" ".join(
                raw_sig.replace("__cdecl ", "").replace("__usercall ", "")
                       .replace("__noreturn ", "").split()))
        else:
            proto = normalize_text(f["prototype"])
        for pat, repl in replacements:
            proto = pat.sub(repl, proto)
        raw_hdr = m.group(0)
        # pair raw parameter names with the DWARF ones positionally: the
        # decompiler sometimes keeps a1/a2 where DWARF has real names
        param_renames = {}
        if f is not None and "__usercall" not in raw_sig:
            raw_names = sig_param_names(normalize_text(" ".join(
                re.sub(r"//[^\n]*", "", raw_sig).split())))
            dwarf_names = [p.get("name") or "" for p in f.get("params", [])]
            if len(raw_names) == len(dwarf_names):
                for rn, dn in zip(raw_names, dwarf_names):
                    if rn and dn and rn != dn and not re.match(r"^v\d+$", dn):
                        param_renames[rn] = dn
        if "__usercall" in raw_sig:
            reg_note = " * NOTE     : __usercall register-arg ABI in the binary; " \
                       "signature kept as decompiled (DWARF prototype: %s)" % \
                       (normalize_text(f["prototype"]) if f else "?")
        else:
            reg_note = ""
        summ = summaries.get(name, "")
        hdr = raw_hdr.replace(" * ============ */\n",
                              " * ============ */\n")
        # insert SUMMARY + NOTE lines right before the closing rule of header
        hdr_lines = hdr.rstrip().splitlines()
        insert_at = len(hdr_lines) - 1   # before the closing ' * ===== */' line
        add = []
        if summ:
            add.append(" * SUMMARY  : %s" % summ)
        if reg_note:
            add.append(reg_note.rstrip())
        hdr_lines[insert_at:insert_at] = add
        p.append("\n".join(hdr_lines) + "\n")

        # signature
        static_kw = "static " if (f and f.get("static")) else ""
        p.append("%s%s\n{\n" % (static_kw, proto))

        # body with renames + inline notes
        b = body.split("\n", 1)[1] if body.startswith("\n") else body
        # drop the '{' remnants: split_sig_body kept text after '{' line
        b = normalize_text(b, collect_ptr_names(code))
        b = apply_ida_renames(b, ida_map)
        for old, new in param_renames.items():
            b = re.sub(r"\b%s\b" % re.escape(old), new, b)
        rmap = renames.get(name, {})
        if rmap:
            for old, new in rmap.items():
                b = re.sub(r"\b%s\b" % re.escape(old), new, b)
        for pat, repl in replacements:
            b = pat.sub(repl, b)
        if proto_arity:
            b, wrapped = wrap_degenerate_calls(b, proto_arity)
            wrapped_all.extend(wrapped)
        # inline notes: comment before first line matching anchor
        for anchor, comment in notes.get(name, []):
            pat = re.compile(anchor)
            lines = b.split("\n")
            for i, ln in enumerate(lines):
                if pat.search(ln):
                    indent = re.match(r"\s*", ln).group(0)
                    lines[i] = "%s/* %s */\n%s" % (indent, comment, ln)
                    break
            b = "\n".join(lines)
        p.append(b)

    # one file-level note for the GStreamer debug-log guard idiom
    whole = "".join(p)
    if "__gst_debug_min >=" in whole and "[GST-DEBUG-GUARD]" not in whole:
        whole = whole.replace(
            "if ( __gst_debug_min >=",
            "/* [GST-DEBUG-GUARD] __gst_debug_min >= L && &__gst_debug_min != "
            "(void *)L is the i386/MinGW rendering of the gst_debug_log() "
            "level guard from <gst/gstinfo.h>; kept verbatim. */\n"
            "  if ( __gst_debug_min >=", 1)
    if wrapped_all:
        names = sorted({w[0] for w in wrapped_all})
        whole += ("\n/* [ARG-COUNT-NOT-RECOVERED] calls wrapped in an old-style "
                  "() cast where the visible argument list contradicts the DWARF "
                  "prototype: %s (scripts/group0_refine.py wrap_degenerate_calls) "
                  "*/\n" % ", ".join(names))
    return whole, missing


def main(only=None):
    os.makedirs(SRC_DIR, exist_ok=True)
    os.makedirs(INC_DIR, exist_ok=True)
    t = json.load(open(os.path.join(i2jpaths.meta_dir("hd"), "dwarf_types.json"), encoding="utf-8"))
    m = json.load(open(os.path.join(i2jpaths.meta_dir("hd"), "cu_manifest.json"), encoding="utf-8"))
    ty = rt.Types(t, m)
    canon = g0.build_canon(t, ty)
    r = canon["r"]
    decls = json.load(open(os.path.join(HERE, "group0_decls.json"), encoding="utf-8"))

    raw_manifest = json.load(open(os.path.join(RAW_DIR, "_export_manifest.json"),
                                 encoding="utf-8"))
    cu_paths = {os.path.basename(v["cu"].replace("\\", "/")): v["cu"]
                for v in raw_manifest["index"].values()}

    # DWARF prototype arity for the degenerate-call wrapper
    proto_arity = {}
    for s in t["subprograms"]:
        nm = s.get("name")
        if not nm or nm in proto_arity:
            continue
        params = s.get("params") or []
        has_ell = any(p.get("name") == "..." for p in params)
        fixed = sum(1 for p in params if p.get("name") != "...")
        proto_arity[nm] = (fixed, has_ell)

    total_fns = 0
    for cu_file, c in sorted(content.FILES.items()):
        if only and cu_file not in only:
            continue
        c = dict(c)
        c["_enum_tag_of"] = canon["enum_tag_of"]
        c["_struct_tag_of"] = canon["struct_tag_of"]
        c["_st_canon"] = canon["st_canon"]
        c["_prelude_skip_tags"] = canon["prelude_skip_tags"]
        cu_path = cu_paths.get(cu_file, cu_file)
        raw = open(os.path.join(RAW_DIR, cu_file), encoding="utf-8", errors="replace").read()
        c["_usercall"] = prescan_usercall(raw)
        src, missing = gen_source(cu_file, cu_path, raw, r, decls, c, proto_arity)
        with open(os.path.join(SRC_DIR, cu_file), "w", encoding="utf-8") as f:
            f.write(src)
        hdr = build_header_file(cu_file, cu_path, r, t, decls, c)
        with open(os.path.join(INC_DIR, cu_file[:-2] + ".h"), "w", encoding="utf-8") as f:
            f.write(hdr)
        n = raw.count("FUNCTION : ")
        total_fns += n
        warn = ("  [missing DWARF proto: %s]" % ",".join(missing)) if missing else ""
        print("%-26s %3d functions -> src/ + include/%s.h%s"
              % (cu_file, n, cu_file[:-2], warn))
    print("total: %d functions refined" % total_fns)


if __name__ == "__main__":
    main(sys.argv[1:] or None)
