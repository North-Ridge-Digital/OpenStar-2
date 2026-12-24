#!/usr/bin/env python3
# refine_g2.py - SOURCE FILE GROUP 2 refiner.
# Assembles readable src/<name>.c from decomp_raw/<name>.c + per-CU spec data
# (g2_specs.py): file header + includes, per-function SUMMARY lines in the
# traceability banners, mechanical type normalization (IDA-isms -> C),
# targeted renames and inline notes.  Function bodies are kept faithful to
# the Hex-Rays output apart from those documented transforms.
import re, sys, os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import i2jpaths  # noqa: E402
RAW = i2jpaths.raw_dir("hd")
OUT = i2jpaths.repo("src")
from g2_specs import SPECS

BANNER_RE = re.compile(r"^ \* FUNCTION : (\S+)")
BANNER_END_RE = re.compile(r"^ \* =+ \*/$")


def _balanced(text, i):
    """text[i] == '(' ; return index just past the matching ')'."""
    depth = 0
    while i < len(text):
        if text[i] == "(":
            depth += 1
        elif text[i] == ")":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return i


def _macro_pass(text, name, fmt):
    """Replace name(args) using fmt % args-string (paren-balanced)."""
    out = []
    i = 0
    pat = re.compile(r"\b" + re.escape(name) + r"\s*\(")
    while True:
        m = pat.search(text, i)
        if not m:
            out.append(text[i:])
            break
        out.append(text[i:m.start()])
        end = _balanced(text, m.end() - 1)
        out.append(fmt % text[m.end():end - 1])
        i = end
    return "".join(out)


MACROS = [
    ("LODWORD", "((guint32)(%s))"),
    ("HIDWORD", "((guint32)(((guint64)(%s)) >> 32))"),
    ("SHIDWORD", "((gint32)(((guint64)(%s)) >> 32))"),
    ("HIBYTE", "((guint8)(((guint32)(%s)) >> 24))"),
    ("BYTE3", "((guint8)(((guint32)(%s)) >> 24))"),
    ("BYTE2", "((guint8)(((guint32)(%s)) >> 16))"),
    ("BYTE1", "((guint8)(((guint32)(%s)) >> 8))"),
    ("LOBYTE", "((guint8)(%s))"),
    ("SLOBYTE", "((gint8)(%s))"),
    ("LOWORD", "((guint16)(%s))"),
    ("HIWORD", "((guint16)(((guint32)(%s)) >> 16))"),
]


def _pair64(text):
    out = []
    i = 0
    pat = re.compile(r"\b__PAIR64__\s*\(")
    while True:
        m = pat.search(text, i)
        if not m:
            out.append(text[i:])
            break
        out.append(text[i:m.start()])
        end = _balanced(text, m.end() - 1)
        inner = text[m.end():end - 1]
        # split top-level comma
        depth = 0
        for j, c in enumerate(inner):
            depth += (c == "(") - (c == ")")
            if c == "," and depth == 0:
                hi, lo = inner[:j], inner[j + 1:]
                break
        else:
            hi, lo = inner, "0"
        out.append("(((guint64)(%s) << 32) | (guint32)(%s))" % (hi.strip(), lo.strip()))
        i = end
    return "".join(out)


# lvalue byte/word/dword-part writes:  LOBYTE(x) = v  etc.  The macro names a
# sub-word of x; the C form keeps the other bits of x and replaces that field
# (=, +=, -= supported).  Applied BEFORE the read-only macro expansion.
_LV = {  # name -> (mask, shift, cast)
    "LOBYTE": ("0xFF", 0, "guint8"), "HIBYTE": ("0xFF", 24, "guint8"),
    "BYTE3": ("0xFF", 24, "guint8"), "BYTE2": ("0xFF", 16, "guint8"),
    "BYTE1": ("0xFF", 8, "guint8"),
    "LOWORD": ("0xFFFF", 0, "guint16"), "HIWORD": ("0xFFFF", 16, "guint16"),
    "LODWORD": ("0xFFFFFFFFu", 0, "guint32"), "HIDWORD": ("0xFFFFFFFFu", 32, "guint32"),
}
_LV_RE = re.compile(
    r"\b(LOBYTE|LOWORD|LODWORD|HIBYTE|BYTE3|BYTE2|BYTE1|HIWORD|HIDWORD)"
    r"\(([A-Za-z_][\w]*(?:(?:->|\.)[A-Za-z_][\w]*(?:\[[^\]]*\])?)?)\)\s*(=|\+=|-=|\|=|&=|\^=)\s*([^;]+);")


def _lvalue_pass(t):
    def rep(m):
        name, lhs, op, rhs = m.groups()
        mask, shift, cast = _LV[name]
        field = "((%s)(%s) & %s)" % (cast, lhs, mask) if shift == 0 else \
                "(((guint64)(%s) >> %d) & %s)" % (lhs, shift, mask)
        if op == "=":
            new_field = "((guint64)(%s) & %s)" % (rhs, mask)
        else:
            new_field = "(%s %s (%s))" % (field, op[0], rhs)
        return ("%s = (%s & ~((guint64)%s << %d)) | ((%s & %s) << %d);"
                % (lhs, lhs, mask, shift, new_field, mask, shift))
    return _LV_RE.sub(rep, t)


def _sse_pass(t):
    """Normalize the Hex-Rays SSE-lifted 64-bit idioms to plain C.  Runs after
    macro expansion, so arguments may be parenthesized (balanced-scan parsed)."""
    def split_args(s):
        args, depth, cur = [], 0, []
        for c in s:
            depth += (c == "(") - (c == ")")
            if c == "," and depth == 0:
                args.append("".join(cur)); cur = []
            else:
                cur.append(c)
        args.append("".join(cur))
        return [a.strip() for a in args]

    def cvts(arg):
        arg = arg.strip()
        if not arg.startswith("_mm_cvtsi32_si128("):
            return None
        end = _balanced(arg, arg.index("("))
        inner = arg[len("_mm_cvtsi32_si128("):end - 1]
        rest = arg[end:]
        return inner if (rest == "" or re.match(r"^\s*\.m128i_i64\[0\]$", rest)) else None

    out, i = [], 0
    pat = re.compile(r"_mm_(?:unpacklo_epi32|cvtsi32_si128)\s*\(")
    while True:
        m = pat.search(t, i)
        if not m:
            out.append(t[i:])
            break
        out.append(t[i:m.start()])
        end = _balanced(t, m.end() - 1)
        inner = t[m.end():end - 1]
        tail = t[end:]
        mk = re.match(r"\s*\.m128i_i64\[0\]", tail)
        if m.group(0).startswith("_mm_cvtsi32"):
            x = cvts("_mm_cvtsi32_si128(%s)" % inner)
            if mk and x is not None:
                out.append("((gint64)(%s))" % x)
                i = end + mk.end()
                continue
            out.append(t[m.start():end])
            i = end
            continue
        args = split_args(inner)
        a = cvts(args[0]) if len(args) == 2 else None
        b = cvts(args[1]) if len(args) == 2 else None
        if mk and a is not None and b is not None:
            out.append("((gint64)(((guint64)(%s) << 32) | (guint32)(%s)))" % (b, a))
            i = end + mk.end()
        else:
            out.append(t[m.start():end])
            i = end
    return "".join(out)


def mech(t):
    t = t.replace("nullptr", "NULL")
    t = re.sub(r"\bunsigned __int64\b", "unsigned long long", t)
    t = re.sub(r"\bsigned __int64\b", "signed long long", t)
    t = re.sub(r"\b__int64\b", "long long", t)
    t = re.sub(r"\b_DWORD\b", "guint32", t)
    t = re.sub(r"\b_WORD\b", "guint16", t)
    t = re.sub(r"\b_BYTE\b", "guint8", t)
    t = re.sub(r"\b_QWORD\b", "guint64", t)
    t = re.sub(r"\bqmemcpy\(", "memcpy(", t)
    t = re.sub(r"\(\s*int\s*\)\s*(?=\")", "", t)   # (int)"literal" IDA noise
    t = re.sub(r"\b_UNKNOWN\b", "void", t)          # IDA unknown-type casts
    t = re.sub(r"\b__user(?:call|purge)\s+", "", t) # IDA calling-convention tags
    t = re.sub(r"@<[^>\n]*>", "", t)                # IDA register annotations
    t = _lvalue_pass(t)                             # LOBYTE(x) = v and friends
    t = re.sub(r"\bbool\b", "gboolean", t)          # Hex-Rays C++-ism
    # spurious IDA casts (decompiler type noise)
    t = re.sub(r"\(\s*I2JPipeline\s*\*\)\s*(?=\")", "", t)
    t = re.sub(r"g_mutex_unlock\(\(TwcA52MetaQueueSrc\s*\*\)\s*([^()]+)\)",
               r"g_mutex_unlock(\1)", t)
    t = re.sub(r"g_free\(\((?:TwcGstThreadInfo|TwcPrcMgr|TwcBarAvBin|TwcA52MetaQueueSrc|TwcCcQueue|TwcOutMgr)\s*\*\)\s*([^()]+)\)",
               r"g_free(\1)", t)
    for name, fmt in MACROS:
        t = _macro_pass(t, name, fmt)
    t = _pair64(t)
    t = _sse_pass(t)                                # SSE-lifted 64-bit math (after macros)
    return t


def renames(t, pairs):
    for old, new in pairs:
        t = re.sub(r"\b" + re.escape(old) + r"\b", new, t)
    return t


def split_blocks(text):
    """Yield ('pre'|'func', name, lines)."""
    blocks = []
    cur = []
    kind, name = "pre", None
    for line in text.splitlines(True):
        if line.startswith("/* ====...") or (line.startswith("/* ====") and cur and not cur[-1].strip().startswith("*")):
            pass
        if line.startswith("/* ====") and (not cur or cur[-1].strip() == ""):
            if cur:
                blocks.append((kind, name, cur))
            cur, kind, name = [line], "pre", None
            continue
        m = BANNER_RE.match(line.rstrip("\n"))
        if m and cur and cur[0].startswith("/* ===="):
            kind, name = "func", m.group(1)
        cur.append(line)
    if cur:
        blocks.append((kind, name, cur))
    return blocks


def refine(name):
    spec = SPECS[name]
    raw = open(os.path.join(RAW, name + ".c"), encoding="utf-8", errors="replace").read()
    # drop generated preamble (up to and including the "functions in this file" line)
    m = re.search(r"/\* functions in this file:.*?\*/\n", raw, re.S)
    body = raw[m.end():] if m else raw
    out = [spec["header"].rstrip("\n"), ""]
    missing = []
    for kind, fname, lines in split_blocks(body):
        chunk = "".join(lines)
        if kind == "func":
            summ = spec.get("summary", {}).get(fname)
            if summ is None:
                missing.append(fname)
            else:
                # insert SUMMARY before the closing banner line
                for i, l in enumerate(lines):
                    if BANNER_END_RE.match(l.rstrip("\n")):
                        lines.insert(i, " * SUMMARY  : %s\n" % summ)
                        break
            chunk = "".join(lines)
            chunk = renames(chunk, spec.get("renames", []))
            chunk = mech(chunk)
            # notes: comment block inserted at the top of the function body
            # (a list of comment lines, or a list of (anchor, lines) tuples to
            # place them above the first body line containing the anchor)
            entries = spec.get("notes", {}).get(fname, [])
            if entries and isinstance(entries[0], str):
                entries = [(None, entries)]
            for entry in entries:
                anchor, comments = entry if isinstance(entry, tuple) else (None, [entry])
                clines = chunk.splitlines(True)
                pos = None
                if anchor:
                    for i, l in enumerate(clines):
                        if BANNER_END_RE.match(l.rstrip("\n")):
                            body_start = i + 1
                        if anchor in l and not l.lstrip().startswith("*"):
                            pos = i
                            break
                if pos is None:
                    for i, l in enumerate(clines):
                        if BANNER_END_RE.match(l.rstrip("\n")):
                            pos = i + 1
                            break
                if pos is not None:
                    indent = "  " if anchor else ""
                    if anchor:
                        indent = re.match(r"\s*", clines[pos]).group(0)
                    ins = "".join(indent + c + "\n" for c in comments)
                    clines.insert(pos, ins)
                    chunk = "".join(clines)
        else:
            chunk = mech(chunk)
        out.append(chunk.rstrip("\n"))
        out.append("")
    open(os.path.join(OUT, name + ".c"), "w", encoding="utf-8").write("\n".join(out) + "\n")
    print("%-20s -> %s  (%d summaries%s)" % (name, os.path.join(OUT, name + ".c"),
          len(spec.get("summary", {})), ", MISSING: " + ",".join(missing) if missing else ""))


if __name__ == "__main__":
    for n in (sys.argv[1:] or list(SPECS)):
        refine(n)
