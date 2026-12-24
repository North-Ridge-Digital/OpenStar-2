"""Inventory of the viz.exe command dispatcher (every `<Class>::command` / `_command`), built from Hex-Rays output.

usage: python -I command_inventory.py <cmd_all.c> <viz_engine.cpp> <out.json> [out.md]

<cmd_all.c> is the output of ida_decompile_matching.py with the regex '[Cc]ommand'. For each command function the script lists
  * parts   : the location fields it compares (`Location*PART*...`), i.e. the sub-objects it delegates to,
  * verbs   : the command verbs it compares (`... VERB args`), with, per verb, the callees in the verb's block, the highest
              argument index read (`arguments[n]`), and the error / usage strings in the block,
  * errors  : every literal that is passed to error_cb.
A verb block is the statement that follows the `if ( operator==(verb, "VERB") )` condition.
The implemented / partial / missing mark compares the verb and part literals with the literals in viz_engine.cpp (a literal match is
only a first filter: the evidence page marks the high-ranked rows by hand).
"""
import json
import re
import sys

HDR = re.compile(r"^// (\S+) @ ([0-9A-F]{8}) \((\d+) bytes\)$")


def split_functions(text):
    out = []
    lines = text.split("\n")
    cur = None
    for line in lines:
        m = HDR.match(line)
        if m:
            if cur:
                out.append(cur)
            cur = {"raw": m.group(1), "addr": m.group(2), "size": int(m.group(3)), "body": []}
        elif cur is not None:
            cur["body"].append(line)
    if cur:
        out.append(cur)
    for f in out:
        f["body"] = "\n".join(f["body"])
    return out


def demangle(raw):
    # ?command@CONTAINER@@UAE... -> CONTAINER::command ; ?_command@AN_BASE@@... ; ??0Foo -> skip
    m = re.match(r"^\?+([A-Za-z_0-9]+)@([A-Za-z_0-9@$?]+?)@@", raw)
    if not m:
        return raw
    cls = m.group(2).split("@")[0]
    return "%s::%s" % (cls, m.group(1))


def balanced(text, start, open_ch, close_ch):
    depth = 0
    i = start
    while i < len(text):
        c = text[i]
        if c == open_ch:
            depth += 1
        elif c == close_ch:
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return len(text) - 1


def statement_after(text, pos):
    """Text of the statement beginning at/after pos (a { } block or a single statement up to the next ';')."""
    i = pos
    while i < len(text) and text[i] in " \n\t":
        i += 1
    if i < len(text) and text[i] == "{":
        end = balanced(text, i, "{", "}")
        return text[i : end + 1], end + 1
    end = text.find(";", i)
    if end < 0:
        end = len(text)
    return text[i : end + 1], end + 1


LOC_ASSIGN = re.compile(r"(\w+)\s*=\s*(?:\([^()]*\))?\s*OTC_Record::operator\[\]\(\s*(?:location|Location|loc)\s*,")
CMP = re.compile(r'OTC_String::operator==\(\s*(?:\([^()]*\)\s*)?(&?[\w>\-\.\[\]]+|OTC_Record::operator\[\]\([^()]*\))\s*,\s*"([^"]*)"\s*\)')
ARGIDX = re.compile(r"OTC_Record::operator\[\]\(\s*(?:arguments|p_f|args)\s*,\s*(\d+)\s*\)")
CALLEE = re.compile(r"\b((?:[A-Za-z_][A-Za-z_0-9]*::)+~?[A-Za-z_][A-Za-z_0-9]*|[a-z][a-z_0-9]{3,})\s*\(")
ERRSTR = re.compile(r'OTC_String::OTC_String\(\s*&?\w+\s*,\s*"([^"]{4,})"\s*\)')
NOISE_CALLEE = {
    "OTC_String::OTC_String", "OTC_String::operator==", "OTC_String::operator!=", "OTC_String::operator=", "OTC_String::operator+=",
    "OTC_Record::operator[]", "OTC_Record::numFields", "std::string::c_str", "std::string::string", "std::string::~string",
    "std::string::operator[]", "operator+", "answer_cb", "error_cb", "command_cb", "operator new", "_atoi", "_atof", "strcmp", "sprintf",
    "OTC_String::c_str", "__invalid_parameter_noinfo", "std::string::assign", "std::string::append", "_strrchr", "strlen",
}


def analyse(fn):
    body = fn["body"]
    # variable names that hold a location field
    loc_vars = set(m.group(1) for m in LOC_ASSIGN.finditer(body))
    parts, verbs = {}, {}
    for m in CMP.finditer(body):
        expr, lit = m.group(1), m.group(2)
        if lit == "" or not re.match(r"^[A-Za-z0-9_#@$*\- .:/]+$", lit):
            continue
        is_loc = ("OTC_Record::operator[]" in expr) or (expr.lstrip("&") in loc_vars)
        # block that follows the `if ( ... )` condition containing this comparison
        cond_start = body.rfind("if (", 0, m.start())
        block = ""
        if cond_start >= 0:
            par = body.find("(", cond_start)
            close = balanced(body, par, "(", ")")
            if close > m.end():
                block, _ = statement_after(body, close + 1)
        # keep only the first (outermost) occurrence's block for the callee/arg summary; later ones add nothing new
        table = parts if is_loc else verbs
        rec = table.setdefault(lit, {"callees": set(), "max_arg": -1, "errors": set(), "count": 0})
        rec["count"] += 1
        for a in ARGIDX.finditer(block):
            rec["max_arg"] = max(rec["max_arg"], int(a.group(1)))
        for c in CALLEE.finditer(block):
            name = c.group(1)
            if name in NOISE_CALLEE or name.startswith("OTC_") or name.startswith("std::"):
                continue
            rec["callees"].add(name)
        for e in ERRSTR.finditer(block):
            rec["errors"].add(e.group(1))
    errors = sorted(set(m.group(1) for m in ERRSTR.finditer(body)))
    for table in (parts, verbs):
        for rec in table.values():
            rec["callees"] = sorted(rec["callees"])[:14]
            rec["errors"] = sorted(rec["errors"])[:6]
    return parts, verbs, errors


def main():
    text = open(sys.argv[1], encoding="utf-8").read()
    engine = open(sys.argv[2], encoding="utf-8").read()
    engine_literals = set(re.findall(r'"([^"\n]{2,40})"', engine))
    funcs = split_functions(text)
    result = []
    for fn in funcs:
        name = demangle(fn["raw"])
        if not re.search(r"(^|::)(_?command|_command|renderbase_command|docommand)$", name) and "::command" not in name:
            continue
        parts, verbs, errors = analyse(fn)
        for table in (parts, verbs):
            for lit, rec in table.items():
                rec["engine"] = "literal in viz_engine.cpp" if (lit in engine_literals or any(lit in e for e in engine_literals if len(e) > 3 and len(lit) > 3 and e == lit)) else "no literal"
        result.append({"name": name, "addr": fn["addr"], "size": fn["size"], "parts": parts, "verbs": verbs, "errors": errors})
    result.sort(key=lambda r: r["addr"])
    with open(sys.argv[3], "w", encoding="utf-8") as fh:
        json.dump(result, fh, indent=1)
    if len(sys.argv) > 4:
        with open(sys.argv[4], "w", encoding="utf-8") as fh:
            for r in result:
                if not r["verbs"] and not r["parts"]:
                    continue
                fh.write("### %s  %s  (%d bytes)\n" % (r["name"], r["addr"], r["size"]))
                if r["parts"]:
                    fh.write("parts: " + ", ".join("%s%s" % (p, "" if v["engine"].startswith("lit") else "*") for p, v in sorted(r["parts"].items())) + "\n")
                for lit, rec in sorted(r["verbs"].items()):
                    fh.write("  %-26s args<=%d  %s  | %s\n" % (lit, rec["max_arg"] + 1, rec["engine"], ", ".join(rec["callees"][:8])))
                fh.write("\n")
    print("%d command functions, %d with verbs or parts" % (len(result), sum(1 for r in result if r["verbs"] or r["parts"])))


if __name__ == "__main__":
    main()
