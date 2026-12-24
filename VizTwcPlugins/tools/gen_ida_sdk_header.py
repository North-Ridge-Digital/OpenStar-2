"""Generate a C-only header of every viz.exe import declared by the Viz 2.8 plugin SDK
(PLUGIN_EXTERN functions in ThirdParty/vizrt-plugin-sdk-2.8/*.h), for IDA's type parser.

C++ is lowered ABI-preservingly: references become pointers, classes become opaque structs,
default arguments are dropped. Output: one declaration per line.
usage: python gen_ida_sdk_header.py <sdk-dir> <out.h>"""
import os, re, sys

sdk, out = sys.argv[1], sys.argv[2]
text = ""
for f in sorted(os.listdir(sdk)):
    if f.lower().endswith(".h"):
        text += open(os.path.join(sdk, f), encoding="latin-1").read() + "\n"
text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
text = re.sub(r"//[^\n]*", " ", text)
classes = set(re.findall(r"\b(?:class|struct)\s+([A-Za-z_]\w*)", text))
decls = []
for m in re.finditer(r"PLUGIN_EXTERN\s+([^;{#]*?\))\s*;", text, flags=re.S):
    d = " ".join(m.group(1).split())
    d = re.sub(r"\s*=\s*[^,()]+(?=[,)])", "", d)           # default args
    d = d.replace("&", "*")
    d = re.sub(r"\bconst\s+(?=\*)", "", d)
    if "(" not in d or "operator" in d:
        continue
    decls.append(d)
seen, lines = set(), []
for d in decls:
    name = re.search(r"([A-Za-z_]\w*)\s*\(", d).group(1)
    if name in seen:
        continue
    seen.add(name)
    lines.append(d + ";")
prelude = ["typedef unsigned char uchar;"] + [f"struct {c};" for c in sorted(classes)]
# typedef'd names used bare (e.g. 'SCENE *') need a struct typedef
prelude += [f"typedef struct {c} {c};" for c in sorted(classes)]
open(out, "w").write("\n".join(prelude + lines) + "\n")
print(len(lines), "declarations")
