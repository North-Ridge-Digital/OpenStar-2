"""Classify the full (all members) ApiDiff of an F# 2.0 assembly against its rebuild with the current
F# compiler (see README.md in this folder for why these differences exist).

usage: python -I classify_residue.py <apidiff-full-output.txt> [--show]

Reads the `- ...` / `+ ...` lines that `ApiDiff.exe <orig> <rebuilt>` prints and puts every line in
one known codegen class, or in UNEXPLAINED. Exit code 1 if anything is unexplained.

Known classes (F# 2.0 vs current fsc, same source):
  sealed-closure      type present on both sides, identical name/base/attributes except that the
                      current compiler adds `Sealed` (closures, seq state machines, nested types), and
                      `Serializable` / `Abstract` where F# 2.0 did not set them
  delegate-closure-static  closures behind delegates (`new Timer(fun _ -> ...)`, `Predicate`): F# 2.0
                      made an instance class with .ctor + Invoke, current fsc a static Invoke
  closure-singleton   `@_instance` static field + `.cctor` added to closures that capture nothing
  injected-attribute  System.Diagnostics.CodeAnalysis.DynamicDependencyAttribute and
                      DynamicallyAccessedMemberTypes (embedded by fsc, used on generated members)
  generated-tostring  `ToString()` override on records / unions / exceptions
  generated-equals    `Equals(T, IEqualityComparer)` on records / unions / exceptions
  exception-members   `GetObjectData` / `get_Message` overrides generated on F# exceptions
  closure-renumbered  compiler-named closures/lifted lambdas (`name@line-N`, `f@1-N`) present on both
                      sides with the same shape, differing only in the `-N` uniqueness suffix (F# 2.0
                      numbered them across the assembly, the current fsc per name); paired one to one
  interface-impl-name explicit interface implementation names: F# 2.0 `A-B-IFoo`1-M`, current fsc
                      `A.B.IFoo<T>.M` (generic ones contain '<' and are filtered by ApiDiff, so only
                      the `-` side shows) or `A.B.IFoo.M`
"""
import re, sys
from collections import defaultdict

path = sys.argv[1]
show = "--show" in sys.argv
lines = [l.rstrip("\n") for l in open(path, encoding="utf-8", errors="replace") if l[:2] in ("- ", "+ ")]

TYPE = re.compile(r"^([-+]) type (\S+) \[([^\]]*)\] : (.*)$")
classes = defaultdict(list)
types = {}
for l in lines:
    m = TYPE.match(l)
    if m:
        sign, name, attrs, base = m.groups()
        types.setdefault(name, {})[sign] = (set(a.strip() for a in attrs.split(",")), base, l)

def member_name(l):
    m = re.match(r"^[-+] \w+ (\S+?)::([^(\s]+)", l)
    return (m.group(1), m.group(2)) if m else (None, None)

def norm(l):
    l = re.sub(r"@(\d+)(-\d+)?", r"@\1", l)
    l = re.sub(r"\[([^\]]*)\]", lambda m: "[" + ", ".join(a for a in m.group(1).split(", ") if a != "Sealed") + "]", l)
    return l[1:]
pending = defaultdict(lambda: {"-": [], "+": []})
for l in lines:
    if "@" in l.split(" ", 3)[2] if len(l.split(" ", 3)) > 2 else False:
        pending[norm(l)][l[0]].append(l)
renumbered = set()
for k, d in pending.items():
    n = min(len(d["-"]), len(d["+"]))
    for a, b in zip(d["-"][:n], d["+"][:n]):
        if a[1:] != b[1:] and re.sub(r"Sealed, |, Sealed", "", a[1:]) != re.sub(r"Sealed, |, Sealed", "", b[1:]):
            renumbered.add(a); renumbered.add(b)

for l in lines:
    sign = l[0]
    if l in renumbered:
        classes["closure-renumbered"].append(l); continue
    m = TYPE.match(l)
    if m:
        name = m.group(2)
        if name.startswith("System.Diagnostics.CodeAnalysis."):
            classes["injected-attribute"].append(l); continue
        t = types[name]
        if "-" in t and "+" in t:
            a0, b0, _ = t["-"]; a1, b1, _ = t["+"]
            if b0 == b1 and a0 <= a1 and a1 - a0 and a1 - a0 <= {"Sealed", "Serializable", "Abstract"}:
                classes["sealed-closure"].append(l); continue
        classes["UNEXPLAINED"].append(l); continue
    tname, mname = member_name(l)
    if tname and tname.startswith("System.Diagnostics.CodeAnalysis."):
        classes["injected-attribute"].append(l); continue
    t = types.get(tname or "", {})
    if tname and "@" in tname and "-" in t and "+" in t and t["-"][1] == "System.Object" and (
            (sign == "-" and mname in (".ctor", "Invoke")) or (sign == "+" and mname == "Invoke" and ", Static]" in l)):
        classes["delegate-closure-static"].append(l); continue
    if sign == "+" and tname and "@" in tname and (mname == "@_instance" or mname == ".cctor"):
        classes["closure-singleton"].append(l); continue
    if sign == "+" and re.search(r"::ToString\(\) : String \[(Public|Assembly), Virtual\]", l):
        classes["generated-tostring"].append(l); continue
    if sign == "+" and re.search(r"::Equals\([^,]+, System\.Collections\.IEqualityComparer\) : Boolean \[(Public|Assembly)\]", l):
        classes["generated-equals"].append(l); continue
    if sign == "+" and re.search(r"::(GetObjectData\(System\.Runtime\.Serialization\.SerializationInfo, System\.Runtime\.Serialization\.StreamingContext\)|get_Message\(\)) : \w+ \[Public, Virtual\]", l):
        classes["exception-members"].append(l); continue
    if mname and "[Private, Virtual" in l and (
            (sign == "-" and "-" in mname and not mname.startswith("-")) or (sign == "+" and "." in mname)):
        classes["interface-impl-name"].append(l); continue
    classes["UNEXPLAINED"].append(l)

order = ["sealed-closure", "delegate-closure-static", "closure-singleton", "injected-attribute", "generated-tostring",
         "generated-equals", "exception-members", "closure-renumbered", "interface-impl-name", "UNEXPLAINED"]
total = 0
for c in order:
    ls = classes.get(c, [])
    total += len(ls)
    miss = sum(1 for l in ls if l[0] == "-"); extra = len(ls) - miss
    print(f"{c:20s} missing {miss:5d}  extra {extra:5d}")
    if ls and (show or c == "UNEXPLAINED"):
        for l in ls:
            print("    " + l)
print(f"{'total':20s} {total} lines")
sys.exit(1 if classes.get("UNEXPLAINED") else 0)
