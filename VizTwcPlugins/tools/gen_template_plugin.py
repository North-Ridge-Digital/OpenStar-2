"""First-pass source generator for TWC's "parameter-only" Viz plugins.

Twenty of the TWC plugins share one VC9 template (PDB: <Plugin>.cpp/.h, class C<Plugin> with
static PLUGIN_NAME/PLUGIN_FOLDER/PLUGIN_INFO, methods OnUpdateUI/OnChanged/OnCommand/
OnExecPerField/OnSave, ctor/dtor, static Register, and eight PLUGIN_* exports that forward to
them). This script turns the raw exports in decomp_native/<Plugin>/ into readable source:

  * class layout       <- <Plugin>.types.h  (PDB type of C<Plugin>)
  * string constants   <- <Plugin>.data.json (PDB globals) and the original image (pefile)
  * method bodies      <- <Plugin>.c (Hex-Rays with SDK prototypes applied), lightly rewritten
  * version resource   <- the original image's VS_VERSIONINFO

The output is a starting point that is then reviewed by hand (every function keeps its original
address in a comment). Re-running it overwrites src/<Plugin>/; the committed files are the
reviewed ones. usage: python gen_template_plugin.py <repo> <original.evp> <Plugin> [--force]
"""
import json, os, re, sys, uuid
import pefile

repo, orig, P = sys.argv[1], sys.argv[2], sys.argv[3]
C = "C" + P
dn = os.path.join(repo, "decomp_native", P)
out = os.path.join(repo, "src", P)
if os.path.exists(os.path.join(out, P + ".cpp")) and "--force" not in sys.argv:
    sys.exit(f"{out} exists (use --force)")
os.makedirs(out, exist_ok=True)

pe = pefile.PE(orig)
base = pe.OPTIONAL_HEADER.ImageBase


def cstring_at(va):
    rva = va - base
    data = pe.get_data(rva, 65536)
    return data.split(b"\0", 1)[0].decode("latin-1")


def c_literal(s, indent="    "):
    esc = s.replace("\\", "\\\\").replace('"', '\\"').replace("\t", "\\t").replace("\r", "\\r")
    esc = "".join(ch if 32 <= ord(ch) < 127 or ch == "\n" else "\\%03o" % ord(ch) for ch in esc)
    lines = esc.split("\n")
    if len(lines) == 1:
        return f'"{lines[0]}"'
    parts = [f'"{l}\\n"' for l in lines[:-1]] + ([f'"{lines[-1]}"'] if lines[-1] else [])
    return ("\n" + indent).join(parts)


# ---------------------------------------------------------------- functions
src = open(os.path.join(dn, P + ".c"), encoding="utf-8").read()
funcs = {}
for m in re.finditer(r"/\* =+\n \* FUNCTION : (.*?)\n \* ADDRESS  : (0x[0-9a-f]+) \.\. (0x[0-9a-f]+).*?\n \* STATUS   : (.*?)\n \* =+ \*/\n(.*?)(?=\n/\* =+\n \* FUNCTION|\Z)", src, re.S):
    funcs[m.group(1).strip()] = (int(m.group(2), 16), int(m.group(3), 16), m.group(4), m.group(5))
# untyped export (same database before the SDK prototypes were applied) keeps &unk_<addr>
raw_src = open(os.path.join(dn, P + ".untyped.c"), encoding="utf-8").read() if os.path.exists(os.path.join(dn, P + ".untyped.c")) else ""


def method(name):
    for k, v in funcs.items():
        if f"{C}::{name}(" in k or k.endswith(f"{C}::{name}"):
            return k, v
    return None, None


def body_of(text):
    text = re.sub(r"^//[^\n]*\n", "", text.strip(), flags=re.M)
    i, j = text.index("{"), text.rindex("}")
    return text[i + 1:j].strip("\n")


def rewrite(body, unk_strings):
    body = re.sub(r"\s*// \[esp[^\n]*", "", body)
    body = re.sub(r"\s*// [a-z]+@[^\n]*", "", body)
    body = re.sub(r"\b_ev(\w+)\(", r"ev\1(", body)
    body = re.sub(r"\b_api(\w+)\(", r"_api\1(", body)
    body = re.sub(r"(?<=[(,\s])([A-Za-z_]\w*): (?!:)", "", body)
    body = body.replace(f"{C}::", "")
    body = body.replace("nullptr", "NULL")
    it = iter(unk_strings)
    body = re.sub(r"(?<![\w\"])&?\b(def|check|unk_[0-9A-F]+|byte_[0-9A-F]+)\b(?!\s*[:\[])",
                  lambda m: c_literal(next(it, "/*UNRESOLVED*/")), body)
    # re-flow calls that Hex-Rays split over several lines
    body = re.sub(r"\(\n\s+", "(", body)
    body = re.sub(r",\n\s+", ", ", body)
    return body


untyped = {}
for m in re.finditer(r"FUNCTION : (.*?)\n.*?\*/\n(.*?)(?=\n/\* =+\n \* FUNCTION|\Z)", raw_src, re.S):
    untyped[m.group(1).strip()] = m.group(2)

# ---------------------------------------------------------------- layout and statics
types = open(os.path.join(dn, P + ".types.h"), encoding="utf-8").read()
m = re.search(r"struct __cppobj " + C + r"\n\{\n(.*?)\n\};", types, re.S)
members = [l.strip() for l in m.group(1).splitlines()] if m else []
data = json.load(open(os.path.join(dn, P + ".data.json")))["items"]
statics = []
for it in data:
    d = it["demangled"]
    if f" {C}::" in d and "(" not in d:
        nm = d.split("::")[-1]
        val = cstring_at(it["dword"]) if "dword" in it else None   # full string from the image
        statics.append((it["ea"], d.split(f" {C}::")[0].strip(), nm, val))

# ---------------------------------------------------------------- emit header
methods = ["OnUpdateUI", "OnChanged", "OnCommand", "OnExecPerField", "OnSave"]
sig = {"OnUpdateUI": "void OnUpdateUI()", "OnChanged": "void OnChanged(int iVarID)",
       "OnCommand": "void OnCommand(int nID)", "OnExecPerField": "void OnExecPerField()", "OnSave": "void OnSave()"}
H = [f"// {P}.h - reconstructed from {os.path.basename(orig)} (TWC i2 7.0.0.19713, VC9) and its PDB.",
     f"// Original: d:\\buildsrc\\tags\\7.0.0-release\\viz-plugins\\{P}\\{P}.h (PDB source list).",
     f"// Layout of {C} = PDB type (decomp_native/{P}/{P}.types.h); Viz fills the parameter",
     "// fields in registration order (see Register).", "#pragma once", "",
     "#include <evCommon.h>", "", f"class {C}", "{", "public:"]
for s in statics:
    H.append(f"    static {s[1]} {s[2]};")
H.append("")
for mname in methods:
    k, v = method(mname)
    if v:
        H.append(f"    {sig[mname]};")
H += [f"    ~{C}();", f"    {C}();", "", "    static int Register();", ""]
if members:
    H.append("public:")
    H += [f"    {mm}" for mm in members]
H += ["};", ""]

# ---------------------------------------------------------------- emit source
S = [f"// {P}.cpp - reconstructed from {os.path.basename(orig)} (TWC i2 7.0.0.19713, VC9) and its PDB.",
     f"// Original: d:\\buildsrc\\tags\\7.0.0-release\\viz-plugins\\{P}\\{P}.cpp (PDB source list).",
     f"// Every function carries its address in the original image; raw output: decomp_native/{P}/.",
     f'#include "{P}.h"', "#include <new>", ""]
for ea, ty, nm, val in statics:
    S.append(f"// {ea:#010x}")
    S.append(f"{ty} {C}::{nm} =\n    {c_literal(val)};" if "\n" in (val or "") else f"{ty} {C}::{nm} = {c_literal(val or '')};")
    S.append("")


def emit(proto, key, v, unk=()):
    b = rewrite(body_of(v[3]), unk)
    if proto.startswith(f"{C}::{C}()"):
        b = re.sub(r"^\s*return this;\s*$", "", b, flags=re.M).strip("\n")
    S.append(f"// {v[0]:#010x} {key}")
    S.append(proto)
    S.append("{")
    if b.strip(" ;\n"):
        S.append(b)
    S.append("}")
    S.append("")


for mname in methods:
    k, v = method(mname)
    if v:
        emit(f"void {C}::{sig[mname][5:]}", k, v)
k, v = method(f"~{C}")
emit(f"{C}::~{C}()", k, v)
k, v = method(C)
emit(f"{C}::{C}()", k, v)
k, v = method("Register")
unk = []
if k in untyped:
    for a in re.findall(r"&?\b(?:unk|byte)_([0-9A-F]+)\b(?!\s*[:\[])", untyped[k]):
        unk.append(cstring_at(int(a, 16)))
ntyped = len(re.findall(r"(?<![\w\"])&?\b(def|check|unk_[0-9A-F]+|byte_[0-9A-F]+)\b(?!\s*[:\[])",
                        re.sub(r"(?<=[(,\s])([A-Za-z_]\w*): (?!:)", "", body_of(v[3]))))
if ntyped != len(unk):
    print(f"WARNING {P}: {ntyped} unnamed string operands in typed Register, {len(unk)} in untyped")
emit(f"int {C}::Register()", k, v, unk)

exports = [
    ("PLUGIN_SAVE", "void *pData", f"static_cast<{C}*>(pData)->OnSave();"),
    ("PLUGIN_GUI_STATUS", "void *pData", f"static_cast<{C}*>(pData)->OnUpdateUI();"),
    ("PLUGIN_CHANGED_CALLBACK", "void *pData, int iVarID", f"static_cast<{C}*>(pData)->OnChanged(iVarID);"),
    ("PLUGIN_EXEC_ACTION", "void *pData, int nID", f"static_cast<{C}*>(pData)->OnCommand(nID);"),
    ("PLUGIN_EXEC_PER_FIELD", "void *pData", f"static_cast<{C}*>(pData)->OnExecPerField();"),
    ("PLUGIN_CLEANUP_FUNCTION", "void *pData", f"static_cast<{C}*>(pData)->~{C}();"),
    ("PLUGIN_INIT_FUNCTION", "void *pData", f"new (pData) {C};"),
    ("PLUGIN_INIT", "", f"{C}::Register();"),
]
S.append("// ------------------------------------------------------------------ plugin entry points")
for name, args, call in exports:
    v = funcs.get("_" + name)
    if not v:
        continue
    S += [f"// {v[0]:#010x} _{name}", f"PLUGINFUNC void {name}({args})", "{", f"    {call}", "}", ""]

open(os.path.join(out, P + ".h"), "w", newline="\r\n").write("\n".join(H))
open(os.path.join(out, P + ".cpp"), "w", newline="\r\n").write("\n".join(S))

# ---------------------------------------------------------------- version resource
st = {}
for fi in pe.FileInfo[0] if hasattr(pe, "FileInfo") else []:
    if fi.Key == b"StringFileInfo":
        for t in fi.StringTable:
            st = {k.decode(): v.decode("utf-8", "replace") for k, v in t.entries.items()}
if st:
    ver = st["FileVersion"].replace(".", ",")
    rc = ["// Version resource of the original (AssemblyInfo.res in the PDB module list).",
          "#include <winver.h>", "", "VS_VERSION_INFO VERSIONINFO",
          f" FILEVERSION {ver}", f" PRODUCTVERSION {st['ProductVersion'].replace('.', ',')}",
          " FILEFLAGSMASK 0x3fL", " FILEFLAGS 0x0L", " FILEOS 0x4L", " FILETYPE 0x2L", " FILESUBTYPE 0x0L",
          "BEGIN", '    BLOCK "StringFileInfo"', "    BEGIN", '        BLOCK "040904b0"', "        BEGIN"]
    for key in ["Comments", "CompanyName", "FileDescription", "FileVersion", "LegalCopyright", "ProductName", "ProductVersion"]:
        if key in st:
            rc.append(f'            VALUE "{key}", "{re.sub(r"[^\x20-\x7e]+", lambda m: "\\251", st[key])}"')
    rc += ["        END", "    END", '    BLOCK "VarFileInfo"', "    BEGIN", '        VALUE "Translation", 0x409, 1200', "    END", "END", ""]
    open(os.path.join(out, "AssemblyInfo.rc"), "w", newline="\r\n", encoding="latin-1").write("\n".join(rc))

# ---------------------------------------------------------------- project
guid = str(uuid.uuid5(uuid.NAMESPACE_URL, "OS2/VizTwcPlugins/" + P)).upper()
proj = f"""<?xml version="1.0" encoding="utf-8"?>
<!-- {P}.evp: TWC Viz 2.8 plugin (original: viz-plugins\\{P}, VC9 Release, {len(exports)} exports). -->
<Project DefaultTargets="Build" ToolsVersion="17.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|Win32"><Configuration>Debug</Configuration><Platform>Win32</Platform></ProjectConfiguration>
    <ProjectConfiguration Include="Release|Win32"><Configuration>Release</Configuration><Platform>Win32</Platform></ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <ProjectGuid>{{{guid}}}</ProjectGuid>
    <Keyword>Win32Proj</Keyword>
    <RootNamespace>{P}</RootNamespace>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration">
    <ConfigurationType>DynamicLibrary</ConfigurationType>
    <PlatformToolset>v143</PlatformToolset>
    <CharacterSet>MultiByte</CharacterSet>
    <UseDebugLibraries Condition="'$(Configuration)'=='Debug'">true</UseDebugLibraries>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <Import Project="..\\..\\build\\VizTwcPlugin.props" />
  <PropertyGroup><TargetName>{P}</TargetName></PropertyGroup>
  <ItemDefinitionGroup Condition="'$(Configuration)'=='Release'">
    <ClCompile><Optimization>Disabled</Optimization><PreprocessorDefinitions>NDEBUG;%(PreprocessorDefinitions)</PreprocessorDefinitions></ClCompile>
  </ItemDefinitionGroup>
  <ItemGroup>
    <ClCompile Include="{P}.cpp" />
    <ClInclude Include="{P}.h" />
    <ResourceCompile Include="AssemblyInfo.rc" />
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
</Project>
"""
open(os.path.join(out, P + ".vcxproj"), "w", newline="\r\n").write(proj)
print("generated", out)
