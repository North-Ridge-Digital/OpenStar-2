"""Turn ILSpy project exports of the i2 stack into per-part OS2 repositories.

Usage: python -I scaffold.py <ilspy-stage-dir> <os2-root> [repo ...]

Each assembly is placed at <os2-root>/<Repo>/src/<Assembly>/ with an SDK-style project
targeting the original framework. References to other TWC assemblies become
ProjectReferences into the sibling repositories; third-party assemblies are referenced
from <os2-root>/ThirdParty/lib. The untouched ILSpy output is kept read-only under
<Repo>/decomp_raw/<Assembly>/ so every later cleanup is a reviewable diff against it.
Existing src/ trees are never overwritten (cleanup work lives there).
"""
import hashlib, json, os, re, shutil, sys
import xml.etree.ElementTree as ET

STACK = r"E:/Program Files (x86)/TWC"

# assembly -> (repo, original binary relative to STACK)
PARTS = {
    "TWC.Util": ("TWC.Util", "i2/TWC.Util.dll"),
    "TWC.SE.Util": ("TWC.SE", "i2/TWC.SE.Util.dll"),
    "TWC.SE.SNMP": ("TWC.SE", "i2/TWC.SE.SNMP.dll"),
    "TWC.SE.WCFContracts": ("TWC.SE", "i2/TWC.SE.WCFContracts.dll"),
    "TWC.SE.StarBundle": ("TWC.SE", "i2/TWC.SE.StarBundle.dll"),
    "TWC.SE.Build": ("TWC.SE", "i2/TWC.SE.Build.dll"),
    "TWC.SE.GDIImageUtil": ("TWC.SE", "i2/TWC.SE.GDIImageUtil.dll"),
    "TWC.SE.Audio": ("TWC.SE.Audio", "i2/TWC.SE.Audio.dll"),
    "TWC.I2.MsgEncode": ("TWC.I2.MsgEncode", "i2/TWC.I2.MsgEncode.dll"),
    "I2Common": ("I2Common", "i2/I2Common.dll"),
    "libtsiinet": ("libtsiinet", "i2/libtsiinet.dll"),
    "SmoothInterface": ("SmoothInterface", "i2/SmoothInterface.dll"),
    "TextToSpeechInterface": ("TextToSpeechInterface", "i2/TextToSpeechInterface.dll"),
    "TWC.ProcessMonitor": ("TWC.ProcessMonitor", "i2/TWC.ProcessMonitor.dll"),
    "TWC.ProcessMonitor.Stop": ("TWC.ProcessMonitor", "i2/TWC.ProcessMonitor.Stop.exe"),
    "TWC.I2FSharpBaseLib": ("TWC.I2FSharpBaseLib", "i2/TWC.I2FSharpBaseLib.dll"),
    "TWC.I2Libs": ("TWC.I2Libs", "i2/TWC.I2Libs.dll"),
    "TWC.I2FSharpLib": ("TWC.I2FSharpLib", "i2/TWC.I2FSharpLib.dll"),
    "TWC.I2Service": ("TWC.I2Service", "i2/TWC.I2Service.exe"),
    "TWC.DataPump": ("TWC.DataPump", "i2/TWC.DataPump.exe"),
    "TWC.Executioner": ("TWC.Executioner", "i2/TWC.Executioner.exe"),
    "TWC.RenderController": ("TWC.RenderController", "i2/TWC.RenderController.exe"),
    "TWC.PipelineController": ("TWC.PipelineController", "i2/TWC.PipelineController.exe"),
    "TWC.RemoteManagement": ("TWC.RemoteManagement", "i2/TWC.RemoteManagement.exe"),
    "TWC.Updater": ("TWC.Updater", "i2/TWC.Updater.exe"),
    "TWC.Msg": ("TWC.Msg", "i2/TWC.Msg.dll"),
    "TWC.MsgFeeder": ("TWC.Msg", "i2/TWC.MsgFeeder.exe"),
    "TWC.MsgIngester": ("TWC.Msg", "i2/TWC.MsgIngester.exe"),
    "TWC.MsgProcessor": ("TWC.Msg", "i2/TWC.MsgProcessor.exe"),
    "exec": ("I2Tools", "i2/exec.exe"),
    "prov": ("I2Tools", "i2/prov.exe"),
    "rseval": ("I2Tools", "i2/rseval.exe"),
    "RefreshData": ("I2Tools", "i2/RefreshData.exe"),
    "KillViz": ("I2Tools", "i2/KillViz.exe"),
    "IRDMonitor": ("I2Tools", "i2/IRDMonitor.exe"),
    "VizRemotingInterface": ("VizRemotingInterface", "i2/Util/VizRemotingInterface.dll"),
    "ShellDotNet": ("I2Shell", "I2Shell/ShellDotNet.exe"),
    "ShellLib": ("I2Shell", "I2Shell/ShellLib.dll"),
    "TWCExplore": ("I2Shell", "I2Shell/TWCExplore.exe"),
    "I2AutoShell": ("I2AutoShell", "I2AutoShell/I2AutoShell.exe"),
    "i2JrLEDManager": ("I2LEDManager", "LED Manager/i2JrLEDManager.exe"),
    "TsiiDriverPostConfig": ("TsiiDriverInstaller", "tsiiDriverInstaller/TsiiDriverPostConfig.exe"),
    "tsii_driver_upgrader": ("TsiiDriverInstaller", "tsiiDriverInstaller/tsii_driver_upgrader.exe"),
}
# Parts rebuilt as C++/CLI: consumers reference their .vcxproj (build with VS MSBuild).
FSHARP = {"TWC.I2FSharpBaseLib", "TWC.I2FSharpLib", "tsii_driver_upgrader"}
CPPCLI = {"libtsiinet", "SmoothInterface", "TextToSpeechInterface"}
THIRD_PARTY = {"FSharp.Core", "FreeImageNET", "ICSharpCode.SharpZipLib", "Interop.SpeechLib.5.4",
               "Microsoft.DirectX", "Microsoft.DirectX.DirectSound", "NAudio", "SnmpSharpNet",
               "System.Data.SQLite", "System.Management.Automation", "IronPython", "IronMath"}
# Framework assemblies ILSpy omits but the sources need (found by trial builds).
# Framework assemblies whose original identity is not in the target's reference pack:
# vendored copies under ThirdParty/lib (original identity in the comment).
VENDORED = {"Microsoft.Build.Utilities": "net20/Microsoft.Build.Utilities.dll"}  # 2.0.0.0, b03f5f7f11d50a3a
EXTRA_FRAMEWORK = {"TWC.Util": ["System.Xaml", "PresentationFramework", "WindowsBase"]}


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def project(asm, src_proj, repo_dir):
    t = ET.parse(src_proj).getroot()
    g = lambda tag: (t.find(f".//{tag}").text if t.find(f".//{tag}") is not None else None)
    out_type, tfm, plat = g("OutputType") or "Library", g("TargetFramework"), g("PlatformTarget")
    winforms, wpf = g("UseWindowsForms") == "True", g("UseWPF") == "True"
    fw, proj, third = [], [], []
    for r in t.iter("Reference"):
        n = r.get("Include")
        if n in PARTS:
            other_repo = PARTS[n][0]
            ext = ".vcxproj" if n in CPPCLI else ".fsproj" if n in FSHARP else ".csproj"
            proj.append(os.path.relpath(f"{os.path.dirname(repo_dir)}/{other_repo}/src/{n}/{n}{ext}",
                                        f"{repo_dir}/src/{asm}").replace("/", "\\"))
        elif n in VENDORED:
            third.append(n)
        elif n in THIRD_PARTY:
            third.append(n)
        elif n == "Microsoft.VisualC" or n.startswith("Microsoft.Build"):
            fw.append(n)
        else:
            fw.append(n)
    if winforms:
        fw += ["System.Windows.Forms", "System.Drawing"]
    if wpf:
        fw += ["PresentationFramework", "PresentationCore", "WindowsBase", "System.Xaml"]
    fw += EXTRA_FRAMEWORK.get(asm, [])
    extra = [ET.tostring(e, encoding="unicode") for ig in t.findall("ItemGroup")
             for e in ig if e.tag in ("EmbeddedResource", "None", "Compile", "Content")]
    tp_root = os.path.relpath(f"{os.path.dirname(repo_dir)}/ThirdParty/lib", f"{repo_dir}/src/{asm}").replace("/", "\\")
    L = ['<Project Sdk="Microsoft.NET.Sdk">', "  <PropertyGroup>",
         f"    <AssemblyName>{asm}</AssemblyName>", f"    <OutputType>{out_type}</OutputType>",
         f"    <TargetFramework>{tfm}</TargetFramework>"]
    if plat:
        L.append(f"    <PlatformTarget>{plat}</PlatformTarget>")
    L += ["    <GenerateAssemblyInfo>false</GenerateAssemblyInfo>", "    <LangVersion>latest</LangVersion>",
          "    <AllowUnsafeBlocks>true</AllowUnsafeBlocks>", "    <Nullable>disable</Nullable>",
          "    <RootNamespace />", "    <NoWarn>$(NoWarn);CS0168;CS0219;CS0162;CS0414;CS0649;CS0169;CS8981</NoWarn>",
          "  </PropertyGroup>", "  <ItemGroup>",
          '    <PackageReference Include="Microsoft.NETFramework.ReferenceAssemblies" Version="1.0.3" PrivateAssets="all" />']
    for n in sorted(set(fw)):
        L.append(f'    <Reference Include="{n}" />')
    for n in sorted(set(third)):
        L.append(f'    <Reference Include="{n}"><HintPath>{tp_root}\\{VENDORED.get(n, n + ".dll").replace("/", chr(92))}</HintPath></Reference>')
    for p in sorted(set(proj)):
        L.append(f'    <ProjectReference Include="{p}" />')
    L.append("  </ItemGroup>")
    if extra:
        L += ["  <ItemGroup>"] + ["    " + e.strip() for e in extra] + ["  </ItemGroup>"]
    L.append("</Project>")
    return "\n".join(L) + "\n"


def main():
    stage, root = sys.argv[1], sys.argv[2]
    only = set(sys.argv[3:])
    manifest = {}
    for asm, (repo, rel) in PARTS.items():
        if only and repo not in only:
            continue
        src = os.path.join(stage, asm)
        if not os.path.isdir(src):
            print("missing stage", asm); continue
        repo_dir = os.path.join(root, repo).replace("\\", "/")
        raw = os.path.join(repo_dir, "decomp_raw", asm)
        if not os.path.isdir(raw):
            shutil.copytree(src, raw)
        dst = os.path.join(repo_dir, "src", asm)
        proj_src = next(f for f in os.listdir(src) if f.endswith(".csproj"))
        if not os.path.isdir(dst):
            shutil.copytree(src, dst, ignore=shutil.ignore_patterns("*.csproj"))
            cfg = os.path.join(STACK, rel + ".config")
            if os.path.isfile(cfg):
                shutil.copy(cfg, os.path.join(dst, "App.config"))
        if asm in CPPCLI or os.path.isfile(os.path.join(dst, asm + ".vcxproj")):
            pass  # reconstructed by hand as C++/CLI; never regenerate a C# project here
        else:
            with open(os.path.join(dst, asm + ".csproj"), "w", newline="\r\n") as f:
                f.write(project(asm, os.path.join(src, proj_src), repo_dir))
        orig = os.path.join(STACK, rel)
        manifest.setdefault(repo, []).append({"assembly": asm, "original": orig.replace("/", "\\"),
                                              "size": os.path.getsize(orig), "sha256": sha256(orig)})
    for repo, items in manifest.items():
        if os.path.isfile(os.path.join(root, repo, "PROVENANCE.json")):
            continue  # parts own their provenance once created (agents extend it)
        with open(os.path.join(root, repo, "PROVENANCE.json"), "w") as f:
            json.dump({"decompiler": "ilspycmd 9.1.0.7988", "assemblies": items}, f, indent=2)
        print(repo, ", ".join(i["assembly"] for i in items))


if __name__ == "__main__":
    main()
