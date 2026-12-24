"""Strip decompiler boilerplate (string destructor lines, exception state bytes, variable declarations) from a Hex-Rays export to make it readable.
usage: python -I ida_compact_filter.py <in.c> <out.c>"""
import re
import sys

skip = [
    re.compile(r'^\s*LOBYTE\(v\d+\) = [-\dx]+;\s*$'),
    re.compile(r'__vftable = \(OTC_String_vtbl \*\)&OTC_String::`vftable\';'),
    re.compile(r'^\s*std::string::~string\('),
    re.compile(r'^\s*(const |unsigned |struct |class )?[A-Za-z_][\w:<>]*\s*\**\s*v\d+;\s*//.*$'),
    re.compile(r'^\s*(_BYTE|_DWORD|int|char|bool|__int64|OTC_String|OBJECTBASE|_finddata64i32_t)\s*\**\s*[\w\[\]]+;\s*(//.*)?$'),
]
text = open(sys.argv[1], encoding='utf-8').read().splitlines()
out = []
for line in text:
    if any(p.search(line) for p in skip):
        continue
    out.append(line)
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(out) + '\n')
