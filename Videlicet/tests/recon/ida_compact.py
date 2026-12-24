"""Compacts Hex-Rays pseudocode of viz.exe command handlers for reading: drops the bounds-check guards, the OTC_String vtable / try-level bookkeeping and the
variable declarations, and shortens the OTC_String idioms. Reading aid only (the evidence is the original pseudocode).

usage: python -I ida_compact.py <in.c> <out.c>
"""
import re
import sys

src = open(sys.argv[1], encoding="utf-8").read().split("\n")
out = []
i = 0
decl = re.compile(r"^\s+(const |unsigned |struct |class )?[A-Za-z_][A-Za-z0-9_ ]*[ \*]+[A-Za-z_0-9\[\]]+(\[\d+\])?; // .*$")
while i < len(src):
    line = src[i]
    s = line.strip()
    # guard: if ( X == nullptr || N >= ... ) \n __invalid_parameter_noinfo();
    if s.startswith("if (") and ("nullptr ||" in s or "== nullptr" in s) and i + 1 < len(src) and "__invalid_parameter_noinfo" in src[i + 1]:
        i += 2
        continue
    if "__invalid_parameter_noinfo" in s and s.startswith("__invalid"):
        i += 1
        continue
    if re.match(r"^v\d+\.__vftable = ", s) or re.match(r"^[a-z_A-Z0-9]*\.__vftable = ", s):
        i += 1
        continue
    if re.match(r"^v\d+ = -?\d+;$", s) or re.match(r"^v\d+ = -?\d+;\s*$", s):
        i += 1
        continue
    if re.match(r"^[A-Za-z_0-9]+ = [A-Za-z_0-9.]*m_string;$", s) or s.startswith("std::string::~string("):
        i += 1
        continue
    if decl.match(line):
        i += 1
        continue
    line = re.sub(r"OTC_String::OTC_String\(&(\w+), (\"[^\"]*\"|[A-Za-z_0-9\[\]\.>-]+)\);", r"\1 = STR(\2);", line)
    line = re.sub(r"OTC_String::operator==\((&?[\w\[\]\.>-]+(?:\([^)]*\))?), (\"[^\"]*\")\)", r"EQ(\1, \2)", line)
    line = re.sub(r"\(const char \*\)std::string::c_str\(([\w\[\]\.>-]+)->m_string\)", r"cstr(\1)", line)
    out.append(line.rstrip())
    i += 1
open(sys.argv[2], "w", encoding="utf-8").write("\n".join(out))
