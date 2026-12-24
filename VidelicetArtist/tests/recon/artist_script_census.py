"""Static census of the Viz Artist UI scripts: which commands do they call that neither Tcl/Tk/itcl/itk/Tix nor the scripts themselves define?

usage: python -I artist_script_census.py --viz <VIZ_PATH scratch copy: main\\ and library\\> --modern <modern_commands.txt>
                                         [--ops <ops_table.tsv>] [--engine-src <src dir>] --out <census.md> [--json <census.json>]

* The scripts are parsed as Tcl (words, braces, quotes, bracket substitutions; the bodies of if/while/for/foreach/proc/method/body/
  constructor/class/catch/after/eval/switch/bind, of -command style options and of itk_component add are parsed recursively).
* "Defined by the modern stack" is a live dump of a wish with Tk, [incr Tcl], [incr Tk] and Tix loaded (tools/artist-tcl/dump_commands.tcl).
* "Defined by the scripts" are procs, classes, methods, bodies, instance commands of classes and images, renames and interp aliases.
* "Engine provided" are the commands that tix4180.dll's Everest_Init registers (tix4180.dll is the Tix build that ships with viz; viz.exe itself
  registers no Tcl command: it has no Tcl import and no Tcl strings), plus the Togl widget command of the same DLL.
* The engine command protocol strings the scripts send (`write`, `write_and_wait`, `everest put`) are normalised to templates
  (`$x` and `[..]` become `<v>`) and joined with the A2 operation table (scene_edit_ops_table) and with the literals of src/viz_engine.cpp.
Nothing is copied from the scripts except short call-site excerpts (file:line and the first words of the call).
"""
import argparse
import bisect
import collections
import json
import os
import re
import sys

# --- what viz registers for the GUI (tix4180.dll Everest_Init 1002B5F0 and Togl_Init) ----------------------------------------------------------
ENGINE_COMMANDS = {
    "everest": "sub_1002C370 (open, put, get, process, RemoveWindowBorder)",
    "send_everest_icon_request": "sub_1002CA60",
    "check_everest_icon_queue": "sub_1002CB60",
    "find_photo": "sub_1002B6D0",
    "update_color_selector": "sub_1002B720",
    "togl": "Togl_Init 1001FF00 (OpenGL widget)",
}
# commands the scripts create by renaming (startup.itk: rename ::itcl::class class ...) are found by the rename scan; these are the tk 8.0 private names
# [incr Tcl] class body keywords (commands of the class body, not of the global namespace)
ITCL_BODY = {"public", "private", "protected", "common", "variable", "inherit", "constructor", "destructor", "local"}
TK80_PRIVATE = re.compile(r"^tk[A-Z]")
CONTROL_OPTION = re.compile(r"^-\w*(command|cmd|callback|script)$", re.I)


class Word:
    __slots__ = ("text", "kind", "pos")

    def __init__(self, text, kind, pos):
        self.text, self.kind, self.pos = text, kind, pos


def skip_braced(s, i):
    """s[i] == '{': index after the matching '}'."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
            continue
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def skip_quoted(s, i):
    n = len(s)
    i += 1
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
            continue
        if c == "[":
            i = skip_bracket(s, i)
            continue
        if c == '"':
            return i + 1
        i += 1
    return n


def skip_bracket(s, i):
    """s[i] == '[': index after the matching ']'."""
    depth = 0
    n = len(s)
    while i < n:
        c = s[i]
        if c == "\\":
            i += 2
            continue
        if c == "{":
            i = skip_braced(s, i)
            continue
        if c == '"':
            i = skip_quoted(s, i)
            continue
        if c == "[":
            depth += 1
        elif c == "]":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def parse_word(s, i):
    n = len(s)
    start = i
    c = s[i]
    if c == "{":
        j = skip_braced(s, i)
        return Word(s[i + 1:max(i + 1, j - 1)], "brace", start), j
    if c == '"':
        j = skip_quoted(s, i)
        return Word(s[i + 1:max(i + 1, j - 1)], "quote", start), j
    while i < n:
        c = s[i]
        if c in " \t\r\n;":
            break
        if c == "\\":
            i += 2
            continue
        if c == "[":
            i = skip_bracket(s, i)
            continue
        if c == "$":
            if i + 1 < n and s[i + 1] == "{":
                i = skip_braced(s, i + 1)
                continue
            i += 1
            while i < n and (s[i].isalnum() or s[i] in "_:"):
                i += 1
            if i < n and s[i] == "(":
                j = s.find(")", i)
                i = n if j < 0 else j + 1
            continue
        i += 1
    return Word(s[start:i], "bare", start), i


def parse_commands(s):
    """-> list of (words, offset) in source order (offset of the first word)."""
    out = []
    i, n = 0, len(s)
    while i < n:
        while i < n and s[i] in " \t\r\n;":
            i += 1
        if i >= n:
            break
        if s[i] == "#":
            while i < n and s[i] != "\n":
                if s[i] == "\\":
                    i += 1
                i += 1
            continue
        words = []
        first = i
        while i < n and s[i] not in "\n;":
            while i < n and s[i] in " \t\r":
                i += 1
            if i < n and s[i] == "\\" and i + 1 < n and s[i + 1] == "\n":
                i += 2
                continue
            if i >= n or s[i] in "\n;":
                break
            w, i = parse_word(s, i)
            words.append(w)
        if words:
            out.append((words, first))
    return out


def literal(text):
    """The command name when the word is a plain literal, else None."""
    if not text or re.search(r"[$\[\\]", text):
        return None
    return text


def list_elements(text):
    """Elements of a braced Tcl list (word parse, newlines count as blanks)."""
    out = []
    i, n = 0, len(text)
    while i < n:
        while i < n and text[i] in " \t\r\n":
            i += 1
        if i >= n:
            break
        if text[i] == "#":
            # switch bodies may hold comments only inside bodies; treat as list data
            pass
        w, i = parse_word(text, i)
        out.append(w)
    return out


class Census:
    def __init__(self):
        self.calls = []          # (name, file, line, snippet)
        self.dynamic = 0         # commands whose first word is not a literal
        self.defined = set()     # script defined names
        self.classes = set()
        self.instances = []      # (class name word, instance literal) resolved after the scan
        self.sends = []          # (file, line, template, how)
        self.dynamic_sends = 0
        self.everest_subs = collections.Counter()
        self.method_calls_on_communication = collections.Counter()
        self.renames = set()
        self.file = ""
        self.line_starts = []
        self.base_offset = 0

    # line of an offset inside the current top level text (nested scripts carry absolute offsets through `base`)
    def line_at(self, absolute):
        return bisect.bisect_right(self.line_starts, absolute)

    def scan_file(self, path, text, label):
        self.file = label
        self.line_starts = [0] + [m.end() for m in re.finditer("\n", text)]
        self.walk_script(text, 0)

    def snippet(self, text, absolute):
        line_start = self.line_starts[self.line_at(absolute) - 1]
        end = text.find("\n", absolute)
        return None

    def walk_script(self, s, base):
        for words, off in parse_commands(s):
            self.walk_command(words, base)

    def subst(self, word, base):
        """Command substitutions inside a word."""
        t = word.text
        i = 0
        while i < len(t):
            c = t[i]
            if c == "\\":
                i += 2
                continue
            if c == "[":
                j = skip_bracket(t, i)
                self.walk_script(t[i + 1:j - 1], base + word.pos + (1 if word.kind != "bare" else 0) + i + 1)
                i = j
                continue
            i += 1

    def script_word(self, word, base):
        """A word known to hold a script (braced, or quoted)."""
        if word.kind == "brace":
            self.walk_script(word.text, base + word.pos + 1)
        else:
            self.subst(word, base)

    def expr_word(self, word, base):
        self.subst(word, base + (0 if word.kind == "bare" else 0))

    def walk_command(self, words, base):
        w0 = words[0]
        name = literal(w0.text) if w0.kind != "brace" else None
        absolute = base + w0.pos
        line = self.line_at(absolute)
        if name is None:
            self.dynamic += 1
            if re.search(r"communication", w0.text) and len(words) > 1:
                m = literal(words[1].text)
                if m:
                    self.method_calls_on_communication[m] += 1
                if m in ("write", "write_and_wait") and len(words) > 2:
                    self.send(words[2], line, "communication " + m)
        else:
            norm = name[2:] if name.startswith("::") else name
            self.calls.append((norm, self.file, line, " ".join(w.text.replace("\n", " ")[:40] for w in words[:3])))
            self.definitions(norm, words, line)
            if norm == "everest" and len(words) > 1 and literal(words[1].text):
                self.everest_subs[words[1].text] += 1
                if words[1].text == "put" and len(words) > 2:
                    self.send(words[2], line, "everest put")
        # command substitutions in every non-braced word (braced ones only when they are scripts/expressions below)
        for w in words:
            if w.kind != "brace":
                self.subst(w, base)
        self.bodies(name, words, base)

    def send(self, word, line, how):
        tpl = template_of(word)
        if tpl is None:
            self.dynamic_sends += 1
        else:
            self.sends.append((self.file, line, tpl, how))

    def definitions(self, name, words, line):
        n = len(words)

        def lit(i):
            return literal(words[i].text) if i < n else None

        if name in ("proc", "itcl::body", "body", "method", "public", "protected", "private", "constructor", "destructor", "configbody",
                    "class", "itcl::class", "rename", "namespace") or name in self.renames:
            pass
        if name == "proc" and lit(1):
            self.add_def(lit(1))
        elif name in ("class", "itcl::class") and lit(1):
            self.classes.add(lit(1).split("::")[-1])
            self.add_def(lit(1))
        elif name in ("body", "itcl::body", "configbody") and lit(1):
            self.add_def(lit(1))
        elif name == "method" and lit(1):
            self.add_def(lit(1))
        elif name in ("public", "protected", "private") and lit(1) in ("method", "proc") and lit(2):
            self.add_def(lit(2))
        elif name == "rename" and lit(2):
            self.add_def(lit(2))
            self.renames.add(lit(2))
        elif name == "interp" and lit(1) == "alias" and n > 3 and lit(3):
            self.add_def(lit(3))
        elif name == "image" and lit(1) == "create" and n > 3 and lit(3):
            self.add_def(lit(3))
        elif n > 1 and lit(1) and not lit(1).startswith("."):
            self.instances.append((name, lit(1)))

    def add_def(self, name):
        name = name[2:] if name.startswith("::") else name
        self.defined.add(name)
        if "::" in name:
            self.defined.add(name.split("::")[-1])

    def bodies(self, name, words, base):
        n = len(words)
        W = lambda i: words[i] if i < n else None

        def script(i):
            if W(i) is not None:
                self.script_word(W(i), base)

        def expr(i):
            if W(i) is not None and W(i).kind == "brace":
                self.subst(W(i), base)

        if name == "if":
            expr(1)
            i = 2
            if W(i) is not None and literal(W(i).text) == "then":
                i += 1
            script(i)
            i += 1
            while i < n:
                t = literal(words[i].text)
                if t == "elseif":
                    expr(i + 1)
                    j = i + 2
                    if j < n and literal(words[j].text) == "then":
                        j += 1
                    script(j)
                    i = j + 1
                elif t == "else":
                    script(i + 1)
                    i += 2
                else:
                    i += 1
        elif name == "while":
            expr(1)
            script(2)
        elif name == "for":
            script(1)
            expr(2)
            script(3)
            script(4)
        elif name == "foreach":
            script(n - 1)
        elif name in ("proc", "method", "body", "itcl::body", "public", "protected", "private"):
            if name in ("public", "protected", "private"):
                if literal(W(1).text if W(1) else "") in ("method", "proc") and n >= 5:
                    script(4)
            elif n >= 4:
                script(3)
        elif name in ("constructor",):
            if n >= 4:
                script(2)
                script(3)
            else:
                script(n - 1)
        elif name in ("destructor",):
            script(1)
        elif name == "configbody":
            script(2)
        elif name in ("class", "itcl::class"):
            script(2)
        elif name == "namespace":
            if literal(W(1).text if W(1) else "") in ("eval",):
                script(3)
            if literal(W(1).text if W(1) else "") == "inscope" and n > 3:
                self.command_from_words(words[3:], base)
        elif name == "catch":
            script(1)
        elif name == "after":
            sub = literal(words[1].text) if n > 1 else None
            if sub in ("cancel", "info"):
                pass
            elif sub == "idle":
                if n >= 3:
                    self.command_from_words(words[2:], base)
            elif n >= 3:
                if words[2].kind == "brace":
                    self.script_word(words[2], base)
                else:
                    self.command_from_words(words[2:], base)
        elif name == "eval":
            if n == 2:
                self.script_word(words[1], base)
            elif n > 2:
                self.command_from_words(words[1:], base)
        elif name == "uplevel":
            script(n - 1)
        elif name == "bind":
            script(3)
        elif name == "switch":
            body = None
            for i in range(1, n):
                t = words[i].text
                if t == "--":
                    continue
                if t.startswith("-") and words[i].kind == "bare":
                    continue
                # words[i] is the string, words[i + 1:] the pattern/body pairs
                rest = words[i + 1:]
                if len(rest) == 1 and rest[0].kind == "brace":
                    elems = list_elements(rest[0].text)
                    for k in range(1, len(elems), 2):
                        e = elems[k]
                        if e.kind == "brace" and not re.fullmatch(r"-", e.text.strip()):
                            self.walk_script(e.text, base + rest[0].pos + 1 + e.pos + 1)
                        else:
                            self.subst(e, base + rest[0].pos + 1)
                else:
                    for k in range(1, len(rest), 2):
                        self.script_word(rest[k], base)
                break
        elif name == "itk_component" and literal(W(1).text if W(1) else "") == "add":
            if n >= 5:
                self.script_word(words[4], base)
            if n >= 6:
                self.script_word(words[5], base)
        # options whose value is a script, on any command (button -command {...}, scrollbars, menu entries, ...)
        for i in range(1, n - 1):
            if words[i].kind == "bare" and CONTROL_OPTION.match(words[i].text) and words[i + 1].kind == "brace":
                self.walk_script(words[i + 1].text, base + words[i + 1].pos + 1)

    def command_from_words(self, words, base):
        if words:
            self.walk_command(words, base)


def template_of(word):
    """Normalise a protocol string: variables and substitutions become <v>. None if the word is entirely dynamic."""
    t = word.text
    t = re.sub(r"\\\n\s*", " ", t)
    t = re.sub(r"\[[^\[\]]*(\[[^\[\]]*\][^\[\]]*)*\]", "<v>", t)
    t = re.sub(r"\$\{[^}]*\}", "<v>", t)
    t = re.sub(r"\$[A-Za-z_][A-Za-z0-9_:]*(\([^)]*\))?", "<v>", t)
    t = t.replace('\\"', '"')
    t = re.sub(r"\s+", " ", t).strip()
    if not t or re.fullmatch(r"(<v>)+", t.replace(" ", "")):
        return None
    return t


def collect_defs_from_library(root):
    """Procs and classes defined by the unit's own (8.0 era) library scripts."""
    names = set()
    pat = re.compile(r"^\s*(?:proc|class|itcl::class|body)\s+([^\s{]+)", re.M)
    auto = re.compile(r"auto_index\(([^)]+)\)")
    for dirpath, _, files in os.walk(root):
        for f in files:
            p = os.path.join(dirpath, f)
            if not f.lower().endswith((".tcl", ".itk", ".itcl", "tclindex")):
                continue
            try:
                text = open(p, encoding="latin-1").read()
            except OSError:
                continue
            for m in pat.finditer(text):
                names.add(m.group(1).lstrip(":"))
            for m in auto.finditer(text):
                names.add(m.group(1).lstrip(":"))
    return names


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--viz", required=True)
    ap.add_argument("--modern", required=True)
    ap.add_argument("--ops")
    ap.add_argument("--engine-src")
    ap.add_argument("--out", required=True)
    ap.add_argument("--json")
    ap.add_argument("--tsv")
    a = ap.parse_args()

    modern = set()
    modern_tail = set()
    for line in open(a.modern, encoding="utf-8"):
        line = line.strip()
        if not line:
            continue
        modern.add(line.lstrip(":"))
        if line.count("::") == 1 and line.startswith("::"):
            modern_tail.add(line[2:])
    census = Census()
    scripts = []
    for sub in ("main", "library/everest"):
        d = os.path.join(a.viz, *sub.split("/"))
        for f in sorted(os.listdir(d)):
            if f.lower().endswith(".itk") or f == "tclIndex":
                scripts.append((os.path.join(d, f), sub + "/" + f))
    n_lines = 0
    for path, label in scripts:
        text = open(path, encoding="latin-1").read()
        n_lines += text.count("\n") + 1
        if label.endswith("tclIndex"):
            for m in re.finditer(r"auto_index\(([^)]+)\)", text):
                census.add_def(m.group(1))
            continue
        census.scan_file(path, text, label)
    for cls, inst in census.instances:
        if cls in census.classes or cls in modern_tail and cls.startswith("tix"):
            census.add_def(inst)
    legacy = collect_defs_from_library(os.path.join(a.viz, "library")) - modern_tail - modern
    # legacy library files that are also scanned as scripts (library/everest) count as script definitions already
    used = collections.defaultdict(list)
    for name, f, line, snip in census.calls:
        used[name].append((f, line, snip))

    buckets = collections.defaultdict(dict)
    for name, sites in used.items():
        last = name.split("::")[-1]
        if name.startswith(("%", ".")):
            continue  # %W substitutions and window paths are not command names
        if name in ENGINE_COMMANDS:
            b = "engine"
        elif name in ITCL_BODY:
            b = "modern"
        elif name in modern or last in modern_tail and "::" not in name:
            b = "modern"
        elif name in census.defined or last in census.defined:
            b = "script"
        elif name in modern or ("::" + name) in modern:
            b = "modern"
        elif name in legacy:
            b = "legacy_library"
        elif TK80_PRIVATE.match(name):
            b = "tk80_private"
        else:
            b = "unresolved"
        buckets[b][name] = sites

    def site_sample(sites, k=3):
        return "; ".join("`%s:%d` %s" % (f, line, ("`" + snip + "`") if snip else "") for f, line, snip in sites[:k])

    total_calls = len(census.calls)
    out = []
    P = out.append
    P("# Viz Artist script census (phase A3)\n")
    P("Generated by `tests/recon/artist_script_census.py` from a scratch copy of the `main\\` and `library\\everest\\` scripts of one i2xD unit (not committed) "
      "and a live dump of the modern Tcl 8.6.18 / Tk / itcl 3.4 / itk 3.4 / Tix 8.4.3 stack (`tools/artist-tcl/dump_commands.tcl`).")
    P("The scripts are Tcl 8.0 / itcl 3.0 / itk 3.0 / Tix 4.1.8.0 era (the unit ships `tcl80.dll`, `tk80.dll`, `itcl30.dll`, `itk30.dll`, `tix4180.dll`).\n")
    P("## Numbers\n")
    P("| | |")
    P("|---|---|")
    P("| script files scanned | %d (%d lines): `main\\*.itk` and `library\\everest\\*.itk` |" % (len([s for s in scripts if not s[1].endswith('tclIndex')]), n_lines))
    P("| statically visible command calls | %d (+ %d calls whose command word is dynamic: `$var`, `[..]`, `$obj method`) |" % (total_calls, census.dynamic))
    P("| distinct literal command names | %d |" % len(used))
    for key, title in (("modern", "defined by Tcl/Tk/itcl/itk/Tix (modern stack)"), ("script", "defined by the scripts themselves"),
                       ("engine", "**engine provided** (registered by `tix4180.dll`)"),
                       ("tk80_private", "Tk 8.0 private commands (`tkXxx`, renamed to `::tk::` in 8.4): compat shim needed"),
                       ("legacy_library", "defined only by the unit's own 8.0-era library scripts"),
                       ("unresolved", "**unresolved** (not defined anywhere we can see)")):
        names = buckets.get(key, {})
        P("| %s | %d names, %d calls |" % (title, len(names), sum(len(v) for v in names.values())))
    P("")
    P("## Engine provided Tcl surface (the commands the host must implement)\n")
    P("viz.exe registers **no** Tcl command: its import table has no Tcl library and its image has none of these strings. The commands come from "
      "`tix4180.dll` (Vizrt's Tix build; `Everest_Init` 1002B5F0 creates five commands, `Togl_Init` one more). They talk to viz.exe over two TCP sockets "
      "(command port 6999, icon port 6998; `Communication::Init` 0054C230 opens both). The in-process bridge replaces the sockets.\n")
    P("| command | registered by | call sites | sample call sites |")
    P("|---|---|---|---|")
    for name, where in ENGINE_COMMANDS.items():
        sites = used.get(name, [])
        P("| `%s` | %s | %d | %s |" % (name, where, len(sites), site_sample(sites)))
    P("")
    P("`everest` subcommands the scripts use: " + ", ".join("`%s` x%d" % kv for kv in sorted(census.everest_subs.items())) +
      ". The decompiled command also accepts `process <hwnd>` (pumps that window's messages) and `RemoveWindowBorder <hex hwnd>`.\n")
    P("Methods the scripts call on the communication object (literal method names): " +
      ", ".join("`%s` x%d" % kv for kv in census.method_calls_on_communication.most_common()) + "\n")
    for key, title, limit in (("unresolved", "Unresolved names", 400), ("tk80_private", "Tk 8.0 private commands used", 400),
                              ("legacy_library", "Defined only by the unit's 8.0-era library scripts", 400)):
        names = buckets.get(key, {})
        P("## %s (%d)\n" % (title, len(names)))
        if not names:
            P("none\n")
            continue
        P("| name | calls | first call sites |")
        P("|---|---|---|")
        for name, sites in sorted(names.items(), key=lambda kv: (-len(kv[1]), kv[0]))[:limit]:
            P("| `%s` | %d | %s |" % (name, len(sites), site_sample(sites, 2)))
        P("")

    # ------------------------------------------------------------------------------------------------ protocol strings
    P("## Engine command protocol strings the scripts send\n")
    sends = census.sends
    P("%d literal `write` / `write_and_wait` / `everest put` calls were found (%d more send a string that is entirely built at run time). "
      "Templates replace `$var` and `[..]` by `<v>`.\n" % (len(sends), census.dynamic_sends))
    ops_words = []
    if a.ops:
        for line in open(a.ops, encoding="utf-8"):
            f = line.rstrip("\n").split("\t")
            if len(f) >= 8:
                ops_words.append((f[0], f[2], f[3], f[7]))
    engine_literals = set()
    if a.engine_src:
        for dirpath, _, files in os.walk(a.engine_src):
            for fn in files:
                if fn.endswith((".cpp", ".hpp")):
                    try:
                        txt = open(os.path.join(dirpath, fn), encoding="utf-8", errors="replace").read()
                    except OSError:
                        continue
                    if fn in ("viz_engine.cpp",) or "scene_edit" in dirpath:
                        engine_literals.update(re.findall(r'"([A-Z][A-Z0-9_]+)"', txt))
    by_template = collections.OrderedDict()
    for f, line, tpl, how in sends:
        by_template.setdefault(tpl, []).append((f, line))

    def split_template(tpl):
        parts = tpl.split(" ", 2)
        loc = parts[0]
        # a numbered/timed prefix is not used by the scripts; first token is the location
        verb = parts[1] if len(parts) > 1 else ""
        return loc, verb

    def classify(tpl):
        loc, verb = split_template(tpl)
        fields = [x for x in loc.split("*") if x and x != "<v>"]
        verb_word = re.match(r"[A-Z][A-Z0-9_]*", verb)
        verb_word = verb_word.group(0) if verb_word else ""
        status = "missing"
        # A2 editor: some op row whose path ends with the last location fields and whose verb list contains the verb
        for family, path, verbs, how in ops_words:
            p = [x for x in re.split(r"[*/ ]+", re.sub(r"<[^>]*>", "", path)) if x]
            vwords = re.findall(r"[A-Z][A-Z0-9_]+", verbs)
            if fields and verb_word and verb_word in vwords and (loc.startswith("<v>*") or loc.startswith("SCENE*")):
                if p and fields[-1] == p[-1]:
                    return "editor (scene_edit: %s)" % family
        if fields and verb_word and fields[-1] in engine_literals and verb_word in engine_literals:
            return "serve (literal match, heuristic)"
        return status

    classes = collections.Counter()
    rows = []
    for tpl, sites in by_template.items():
        c = classify(tpl)
        classes[c.split(" (")[0]] += len(sites)
        rows.append((tpl, sites, c))
    P("Distinct templates: %d. By call site: %s.\n" % (len(by_template), ", ".join("%s %d" % kv for kv in classes.most_common())))
    P("The join is a word match, not a behavioural proof: `editor` = an `Op` row of `scene_edit_ops_table` (A2) has the same last location field "
      "and lists the verb; `serve` = both the last location field and the verb appear as string literals of `src/viz_engine.cpp` or `src/scene_edit`; "
      "`missing` = neither. `missing` rows are the engine-side work list for A3/A4.\n")
    # grouped summary: by root location field, then the (last field, verb) keys
    def key_of(tpl):
        loc, verb = split_template(tpl)
        fields = [x for x in loc.split("*") if x]
        root = fields[0] if fields else "?"
        tail = [x for x in fields if x != "<v>"]
        vw = re.match(r"[A-Z][A-Z0-9_]*", verb)
        return root, (tail[-1] if tail else "<v>"), (vw.group(0) if vw else verb)

    agg = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, ""]))
    for tpl, sites, c in rows:
        root, last, verb = key_of(tpl)
        entry = agg[(root, c.split(" (")[0])][(last, verb)]
        entry[0] += len(sites)
        entry[1] = entry[1] or tpl
    P("### By root location field and status\n")
    P("| root | status | distinct (field, verb) keys | call sites |")
    P("|---|---|---|---|")
    for (root, status), keys in sorted(agg.items(), key=lambda kv: (-sum(v[0] for v in kv[1].values()), kv[0])):
        P("| `%s` | %s | %d | %d |" % (root, status, len(keys), sum(v[0] for v in keys.values())))
    P("")
    P("### Missing keys, most called first (`FIELD VERB (calls)`, one example template each is in the TSV)\n")
    missing = collections.Counter()
    for (root, status), keys in agg.items():
        if status == "missing":
            for (last, verb), (n, _) in keys.items():
                missing[(last, verb)] += n
    P(", ".join("`%s %s` (%d)" % (l, v, n) for (l, v), n in missing.most_common(150)))
    P("")
    if a.tsv:
        with open(a.tsv, "w", encoding="utf-8") as fh:
            fh.write("template\tcalls\tstatus\tfirst_site\n")
            for tpl, sites, c in sorted(rows, key=lambda r: (r[2], r[0])):
                fh.write("%s\t%d\t%s\t%s:%d\n" % (tpl[:160], len(sites), c, sites[0][0], sites[0][1]))
    open(a.out, "w", encoding="utf-8").write("\n".join(out))
    if a.json:
        json.dump({"engine": {k: len(used.get(k, [])) for k in ENGINE_COMMANDS},
                   "buckets": {k: {n: len(v) for n, v in names.items()} for k, names in buckets.items()},
                   "templates": {t: len(s) for t, s, c in rows}}, open(a.json, "w", encoding="utf-8"), indent=1)
    print("calls", total_calls, "dynamic", census.dynamic, "distinct", len(used), {k: len(v) for k, v in buckets.items()}, "templates", len(by_template))


if __name__ == "__main__":
    main()
