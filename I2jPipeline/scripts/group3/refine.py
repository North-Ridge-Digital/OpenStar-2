#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""group3 refine engine.

Turns decomp_raw/<file>.c (raw Hex-Rays export) into src/<file>.c (readable
reconstructed source) for SOURCE FILE GROUP 3.

Per-file content (file header, per-function summaries, semantic edits) lives in
scripts/group3/data_<Name>.py modules.  The engine does the mechanical part:
  * replaces the raw export banner with the hand-written file header
  * collapses the 8-line function banners into compact traceability comments
    (original name + address + orig source line + DWARF DIE + one-line summary)
  * normalizes Hex-Rays artifacts (MSVC integer spellings, __usercall register
    annotations, nullptr, qmemcpy, call-site string-literal casts, asm local
    allocation comments)
Nothing semantic is invented: semantic edits come from the per-file EDITS list
(markers preserved), everything else is a pure pretty-print of the export.
"""

import importlib.util
import re
import sys
import textwrap
from pathlib import Path

ROOT = Path(r"G:\I2jPipeline")
RAW_DIR = ROOT / "decomp_raw"
SRC_DIR = ROOT / "src"
DATA_DIR = ROOT / "scripts" / "group3"

# Files owned by GROUP 3 (original CU names -> raw harvest file is basename).
OWNED = [
    "I2jRpcSvr", "TwcA52b", "TwcAudioMixer", "TwcCirrusMon", "TwcEmAudioMgr",
    "TwcFrameMux", "TwcGstUtil", "TwcLog", "TwcNullOutMgr", "TwcPrcPlayer",
    "TwcTsCcChecker", "TwcTsSrc", "TwcVideoMixerBlend", "pesparse",
    "tsmuxstream",
]


def load_data(name):
    path = DATA_DIR / ("data_%s.py" % name)
    spec = importlib.util.spec_from_file_location("data_%s" % name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# --------------------------------------------------------------------------
# mechanical transforms
# --------------------------------------------------------------------------

# MSVC/Hex-Rays integer spellings -> glib spellings (same widths).
TYPE_MAP = [
    (r"\bunsigned __int8\b", "guint8"),
    (r"\bunsigned __int16\b", "guint16"),
    (r"\bunsigned __int32\b", "guint32"),
    (r"\bunsigned __int64\b", "guint64"),
    (r"\bsigned __int8\b", "gint8"),
    (r"\b__int8\b", "gint8"),
    (r"\b__int16\b", "gint16"),
    (r"\b__int32\b", "gint32"),
    (r"\b__int64\b", "gint64"),
    (r"\b_BYTE\b", "guint8"),
    (r"\b_WORD\b", "guint16"),
    (r"\b_DWORD\b", "guint32"),
    (r"\b_QWORD\b", "guint64"),
    (r"\b_LONG64\b", "gint64"),
]

# Call-site casts in front of string literals (Hex-Rays ttype guesses).
STR_CAST_RE = re.compile(
    r'\((?:int|DWORD|guint32|_DWORD|I2JPipeline\s*\*|const char\s*\*)\)\s*'
    r'("(?:[^"\\]|\\.)*")')

# __usercall register annotations:  name@<reg>
UCALL_PARAM_RE = re.compile(r"\b([A-Za-z_]\w*)@<([A-Za-z]+)>")
UCALL_KW_RE = re.compile(r"\b__(?:usercall|userpurge)\b\s*")

DECL_COMMENT_RE = re.compile(
    r"^(?P<decl>[^\"/]*;\s*)//\s*(?P<c>[^\"]*)$")
ASM_NOTE_TOKEN_RE = re.compile(
    r"^(\s*(\[[^\]]*\]|[A-Za-z_][A-Za-z0-9_]*|\d+|,|\.\.\.|const|unsigned|signed)\s*)+$")

WARN_LOCALALLOC = "// local variable allocation has failed, the output may be wrong!"


def normalize_types(text):
    for pat, rep in TYPE_MAP:
        text = re.sub(pat, rep, text)
    return text


def strip_decl_comments(text):
    out = []
    for line in text.split("\n"):
        if line.strip() == WARN_LOCALALLOC:
            out.append("  /* NOTE: Hex-Rays reports 'local variable allocation has failed':"
                       " the register/stack locals in this function may be misattributed. */")
            continue
        m = DECL_COMMENT_RE.match(line)
        if m and ASM_NOTE_TOKEN_RE.match(m.group("c") or ""):
            out.append(m.group("decl").rstrip())
        else:
            out.append(line)
    return "\n".join(out)


def split_functions(text):
    """Return list of (banner_lines, body_lines) plus prologue lines."""
    lines = text.split("\n")
    prologue, chunks, cur = [], [], None
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("/* ====="):
            # collect full banner
            banner = [line]
            i += 1
            while i < len(lines):
                banner.append(lines[i])
                if lines[i].startswith(" * ====="):
                    i += 1
                    break
                i += 1
            cur = (banner, [])
            chunks.append(cur)
            continue
        if cur is None:
            prologue.append(line)
        else:
            cur[1].append(line)
        i += 1
    return prologue, chunks


BANNER_FIELD_RE = re.compile(r"^ \* ([A-Z ]+?): (.*)$")


def parse_banner(banner):
    info = {}
    for line in banner:
        m = BANNER_FIELD_RE.match(line)
        if m:
            info[m.group(1).strip()] = m.group(2).strip()
    return info


def compact_banner(info, summary, abi_note):
    name = info.get("FUNCTION", "?")
    addr = info.get("ADDRESS", "?")
    ea = addr.split("(")[-1].rstrip(")").replace("IDA ea ", "")
    span = addr.split("(")[0].strip()
    src = info.get("SOURCE", "?").split("(")[0].strip()
    die = info.get("DWARF", "?").replace("DW_TAG_subprogram DIE @ ", "")
    status = info.get("STATUS", "ok")
    out = []
    out.append("/* %s @ %s   [%s]" % (name, ea, span))
    out.append(" *   orig %s   DWARF %s" % (src, die))
    wrapped = textwrap.wrap(summary, 72) or [""]
    out.append(" *   %s" % wrapped[0])
    for cont in wrapped[1:]:
        out.append(" *     %s" % cont)
    if abi_note:
        out.append(" *   %s" % abi_note)
    if status and not status.startswith("ok"):
        out.append(" *   STATUS: %s" % status)
    out.append(" */")
    return "\n".join(out)


def fix_usercall(text):
    """Strip __usercall/__userpurge + @<reg> annotations; return (text, notes dict fn->note).

    Operates per function chunk; register args recorded as ABI note."""
    notes = []
    def repl(m):
        notes.append((m.group(1), m.group(2)))
        return m.group(1)
    text = UCALL_PARAM_RE.sub(repl, text)
    text = UCALL_KW_RE.sub("", text)
    note = ""
    if notes:
        note = "ABI (asm): register args " + \
               ", ".join("%s in %%%s" % (n, r) for n, r in notes)
    return text, note


def apply_edits(text, edits, fname):
    for old, new in edits:
        n = text.count(old)
        if n != 1:
            raise SystemExit("[%s] EDITS entry matches %d times (want 1):\n%r"
                             % (fname, n, old[:120]))
        text = text.replace(old, new)
    return text


def refine_one(name):
    data = load_data(name)
    raw = (RAW_DIR / data.FILE).read_text(encoding="utf-8", errors="replace")
    text = apply_edits(raw, getattr(data, "EDITS", []), data.FILE)

    prologue, chunks = split_functions(text)
    out_body = []
    missing = []
    seen = []
    for banner, body in chunks:
        info = parse_banner(banner)
        fn = info.get("FUNCTION", "?")
        seen.append(fn)
        summary = getattr(data, "SUMMARIES", {}).get(fn)
        if summary is None:
            summary = "(summary not yet written; see DWARF line info)"
            missing.append(fn)
        chunk_text = "\n".join(body)
        chunk_text, abi = fix_usercall(chunk_text)
        for old, new in getattr(data, "RENAME", {}).items():
            chunk_text = re.sub(r"\b%s\b" % re.escape(old), new, chunk_text)
        out_body.append(compact_banner(info, summary, abi))
        out_body.append(chunk_text)

    body = "\n".join(out_body)
    body = strip_decl_comments(body)
    body = body.replace("nullptr", "NULL")
    body = re.sub(r"\bqmemcpy\b", "memcpy", body)
    body = STR_CAST_RE.sub(r"\1", body)
    body = normalize_types(body)
    # MSVC-style __m128i spellings -> GCC intrinsics
    body = body.replace("(__m128i)0LL", "_mm_setzero_si128()")
    # Hex-Rays C++-style enum scoping -> plain C enumerators
    body = re.sub(r"\b(TsMuxStreamState|TsMuxStreamType)::", "", body)
    # leftover __noreturn / __declspec
    body = re.sub(r"\b__noreturn\b\s*", "", body)
    body = re.sub(r"\b__declspec\([^)]*\)\s*", "", body)
    body = re.sub(r"\n{3,}", "\n\n", body)

    includes = "\n".join(getattr(data, "INCLUDES", []))
    prelude = getattr(data, "SRC_PRELUDE", "")
    header = data.SRC_HEADER.rstrip()
    out = [header, "", includes]
    if prelude.strip():
        out += ["", prelude.rstrip()]
    out += ["", body.strip(), ""]
    SRC_DIR.mkdir(parents=True, exist_ok=True)
    (SRC_DIR / data.FILE).write_text("\n".join(out), encoding="utf-8")
    return seen, missing, getattr(data, "SUMMARIES", {})


def main():
    total_fns = 0
    problems = []
    todo = sys.argv[1:] or OWNED
    for name in todo:
        seen, missing, summaries = refine_one(name)
        extra = [k for k in summaries if k not in seen]
        total_fns += len(seen)
        status = "ok" if not missing and not extra else "REVIEW"
        print("%-18s %3d fns  %s" % (name, len(seen), status))
        if missing:
            problems.append((name, "missing summaries: %s" % ", ".join(missing)))
        if extra:
            problems.append((name, "summaries for unknown fns: %s" % ", ".join(extra)))
    print("total functions: %d" % total_fns)
    for name, prob in problems:
        print("  !! %s: %s" % (name, prob))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
