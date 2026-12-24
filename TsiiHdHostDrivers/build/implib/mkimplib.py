"""Build x86 kernel import libraries (ntoskrnl.lib, hal.lib, ndis.lib) from decorated name lists.

WDK 10.0.26100 ships no x86 kernel-mode import libraries (only the x86 KMDF libs), so the
tsii 1.0.9 drivers (x86, WDK 7600) cannot link against Microsoft's. This script builds
equivalent ones: for every list <dll>.txt it compiles a stub "DLL" whose functions carry the
exact decorated names (_Name@N stdcall, @Name@N fastcall, _Name cdecl, data), links it with a
.def file of undecorated export names, and keeps only the import library. The linker then
records name type "undecorate" for each import, as Microsoft's own x86 kernel libs do.

    python mkimplib.py <out-dir> [msvc-bin-dir]      (msvc-bin-dir = ...\\bin\\Hostx64\\x86)
"""
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    out = os.path.abspath(sys.argv[1])
    msvc = sys.argv[2] if len(sys.argv) > 2 else sorted(glob.glob(
        r"G:\VisualStudio\2022\*\VC\Tools\MSVC\*\bin\Hostx64\x86"))[-1]
    os.makedirs(out, exist_ok=True)
    for lst in sorted(glob.glob(os.path.join(HERE, "*.txt"))):
        dll, names = None, []
        for line in open(lst):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            if line.startswith("DLL "):
                dll = line[4:].strip()
                continue
            parts = line.split()
            names.append((parts[0], len(parts) > 1 and parts[1] == "DATA"))
        stem = os.path.splitext(os.path.basename(lst))[0]
        c, d = [], ["LIBRARY %s" % dll, "EXPORTS"]
        c.append("#pragma warning(disable: 4028 4211 4273 4565 4985)")
        c.append("#pragma warning(disable: 4164)\n#pragma function(memset, memcpy)")
        for n, is_data in names:
            m = re.match(r"^([_@])(.+?)(?:@(\d+))?$", n)
            lead, base, size = m.group(1), m.group(2), m.group(3)
            if is_data:
                c.append("__declspec(dllexport) int %s;" % base)
                d.append("    %s DATA" % base)
                continue
            if size is None:
                cc, args = "__cdecl", "void"
            else:
                cc = "__fastcall" if lead == "@" else "__stdcall"
                k = int(size) // 4
                args = ", ".join("int a%d" % i for i in range(k)) or "void"
            c.append("int %s %s(%s) { return 0; }" % (cc, base, args))
            d.append("    %s" % base)
        src = os.path.join(out, stem + "_stub.c")
        open(src, "w").write("\n".join(c) + "\n")
        open(os.path.join(out, stem + ".def"), "w").write("\n".join(d) + "\n")
        subprocess.check_call([os.path.join(msvc, "cl.exe"), "/nologo", "/c", "/Zl", "/GS-", "/O1",
                               "/Fo" + os.path.join(out, stem + "_stub.obj"), src])
        subprocess.check_call([os.path.join(msvc, "link.exe"), "/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB",
                               "/MACHINE:X86", "/DEF:" + os.path.join(out, stem + ".def"),
                               "/OUT:" + os.path.join(out, stem + "_stub.dll"),
                               "/IMPLIB:" + os.path.join(out, stem + ".lib"),
                               os.path.join(out, stem + "_stub.obj")])
        print("mkimplib: %s.lib (%s, %d names)" % (stem, dll, len(names)))


if __name__ == "__main__":
    main()
