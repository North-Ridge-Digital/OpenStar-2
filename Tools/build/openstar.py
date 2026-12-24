"""Build a selected group of OpenStar2 Windows binaries in a fresh source checkout.

The MSBuild projects write to their normal local bin/obj or out directories.
All CMake outputs, temporary files and build diagnostics go under --output.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import json
import os
import shutil
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[2]


def products():
    """Application and library projects. Exclude harnesses that need appliance data."""
    items={}
    for part in sorted(ROOT.iterdir()):
        if not part.is_dir() or part.name.startswith("."):
            continue
        if part.name=="IronPython-TWC":
            folder,group=part/"build"/"sdk","managed"
        elif part.name=="VizTwcPlugins":
            folder,group=part/"src","plugins"
        elif part.name=="I2jPipeline":
            folder,group=part,"helpers"
        elif part.name in ("TsiiBusDriver","TsiiHdHostDrivers"):
            folder,group=part,"drivers"
        else:
            folder,group=part/"src","managed"
        for p in sorted(folder.rglob("*.*proj")):
            if p.suffix not in (".vcxproj",".csproj",".fsproj"):
                continue
            if not {"tests","obj","bin","out"}.isdisjoint(p.relative_to(ROOT).parts):
                continue
            if group=="helpers" and p.stem!="UdpMcTester":
                # Four projects require vendor SDKs in Debug, and VerifyStub
                # only exercises the interface. Use the MinGW helpers below.
                continue
            items[p]=group
    return items


def msbuild(path):
    if path: return path
    if exe:=shutil.which("MSBuild.exe"):
        return Path(exe)
    vswhere=Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio"/"Installer"/"vswhere.exe"
    root=subprocess.check_output([vswhere,"-latest","-products","*","-requires","Microsoft.Component.MSBuild",
                                  "-property","installationPath","-utf8"],encoding="utf-8").strip()
    if not root:
        raise ValueError("Install Visual Studio Build Tools with MSBuild or pass --msbuild.")
    return Path(root)/"MSBuild"/"Current"/"Bin"/"MSBuild.exe"


def environment(out,jobs):
    env=os.environ.copy()
    cache=Path(env.get("NUGET_PACKAGES",Path.home()/".nuget"/"packages"))
    tmp=out/"tmp"
    tmp.mkdir(parents=True,exist_ok=True)
    env.update(TEMP=str(tmp),TMP=str(tmp),DOTNET_CLI_HOME=str(out/"dotnet"),DOTNET_NOLOGO="1",
               NUGET_SCRATCH=str(out/"scratch"),NUGET_PACKAGES=str(cache),NUGET_HTTP_CACHE_PATH=str(out/"http"),
               DOTNET_CLI_TELEMETRY_OPTOUT="1",DOTNET_SKIP_FIRST_TIME_EXPERIENCE="1",
               DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE="true",MSBUILDDISABLENODEREUSE="1",
               DOTNET_PROCESSOR_COUNT=str(max(1,jobs)),CL_MPCount=str(max(1,jobs)))
    return env


def run(args,env,log):
    log.parent.mkdir(parents=True,exist_ok=True)
    print(log.stem,flush=True)
    with log.open("wb") as f:
        result=subprocess.run(args,cwd=ROOT,env=env,stdout=f,stderr=subprocess.STDOUT)
    if result.returncode:
        text=log.read_text("utf8",errors="replace").splitlines()
        errors=[l for l in text if "error" in l.lower() or "failed" in l.lower()]
        for line in errors[:6] or text[-5:]:
            print(line[:450],flush=True)
        print("Build failed. Inspect",log,flush=True)
    return result.returncode


def windows(opts,out,env):
    projects=products()
    chosen=[p for p,group in projects.items() if (opts.group=="windows" or group==opts.group)
            and (not opts.project or p.stem.casefold() in {value.casefold() for value in opts.project})]
    if not chosen:
        raise ValueError("No projects matched.")
    if opts.list:
        for p in chosen: print(projects[p],p.relative_to(ROOT))
        return 0
    exe=msbuild(opts.msbuild)
    flags=["-restore","-nologo","-v:m",f"-m:{opts.jobs}","-nr:false","-p:Configuration=Release",
           "-p:UseSharedCompilation=false"]
    if opts.jobs==1:
        flags.append("-p:BuildInParallel=false")
    if opts.offline:
        config=out/"offline.config"
        config.write_text("<configuration><packageSources><clear/></packageSources></configuration>","utf8")
        flags.extend(["-p:NuGetAudit=false",f"-p:RestoreConfigFile={config}"])
    if opts.wdk:
        flags.append("-p:WdkPackages="+opts.wdk.resolve().as_posix()+"/")
    results={}
    report=out/(opts.group+".json")
    for p in chosen:
        name=p.relative_to(ROOT).as_posix()
        logfile=out/"diagnostics"/(name.replace("/","-")+".log")
        platform=["-p:Platform=x64"] if p.parent.name=="TsiiBusDriver" else []
        results[name]=run([exe,p,*flags,*platform],env,logfile)
        report.write_text(json.dumps(results,indent=2),"utf8")
    failures=sum(code!=0 for code in results.values())
    print(f"{len(results)-failures} of {len(results)} projects built.")
    return int(bool(failures))


def pipeline_helpers(opts,out,env,prefix):
    # Mirror build_owndispatch.sh and build_dropins.sh. The latter's
    # watermarking backend is a passthrough and is kept separate.
    w=ROOT/"I2jPipeline"/"wrappers"
    h=ROOT/"I2jPipeline"/"helpers"
    dest=out/"pipeline-helpers"
    dest.mkdir(exist_ok=True)
    cc=prefix/"bin"/"gcc.exe"
    cxx=prefix/"bin"/"g++.exe"
    flags=["-O2","-Wall","-fms-extensions","-malign-double","-shared","-static-libgcc"]
    ms=w/"TwcMSDKApi"
    nielsen=w/"TwcNielsenApi"
    commands={
        "I2jPipelineUtil.exe":[cc,"-O1","-Wall",h/"I2jPipelineUtil"/"I2jPipelineUtil.c"],
        # This dispatcher uses C's pre-C23 unprototyped function pointer convention.
        "TwcMSDKApi.dll":[cc,"-std=gnu17",*flags,ms/"TwcMSDKApi.c",ms/"mfx_dispatch_os2.c",
                           ms/"TwcMSDKApi.def","-Wl,--kill-at","-ladvapi32"],
    }
    if opts.passthrough:
        commands["TwcNielsenApi.dll"]=[cxx,*flags,"-static-libstdc++","-DTWC_NIELSEN_NOOP_ENGINE",
            nielsen/"TwcNielsenApi.cpp",w/"vendor_stubs"/"TwcNielsen_stub.cpp",nielsen/"TwcNielsenApi.def"]
    if opts.libav:
        lib=opts.libav.resolve()
        for component,short in [("Encoder","enc"),("Decoder","dec")]:
            name="TwcDolby"+component+"Api"
            path=w/name
            commands[name+".dll"]=[cc,*flags,"-I"+str(lib),path/(name+".c"),path/("dolby_"+short+"_libav.c"),
                path/(name+".def"),lib/"libavcodec"/"libavcodec.a",lib/"libavutil"/"libavutil.a","-lws2_32","-lm"]
    failures=0
    for name,cmd in commands.items():
        failures+=bool(run([*cmd,"-o",dest/name],env,out/"diagnostics"/(name+".log")))
    return int(bool(failures))


def native(opts,out,env):
    if not opts.mingw:
        raise ValueError("Set --mingw to the prefix containing bin/gcc.exe and bin/g++.exe.")
    prefix=opts.mingw.resolve()
    env["PATH"]=str(prefix/"bin")+os.pathsep+env["PATH"]
    if opts.group=="pipeline-helpers":
        return pipeline_helpers(opts,out,env,prefix)
    config=["-G","Ninja","-DCMAKE_BUILD_TYPE=Release","-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG",
            "-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG",f"-DCMAKE_PREFIX_PATH={prefix.as_posix()}",
            f"-DCMAKE_C_COMPILER={(prefix/'bin'/'gcc.exe').as_posix()}",
            f"-DCMAKE_CXX_COMPILER={(prefix/'bin'/'g++.exe').as_posix()}","-DBUILD_TESTING=ON"]
    if opts.group=="renderer":
        source=ROOT/"Videlicet"
        targets=["viz_front","videlicet_narration"]
    elif opts.group=="artist":
        source=ROOT/"VidelicetArtist"
        if not opts.tcl:
            raise ValueError("Set --tcl to the Tcl/Tk install prefix.")
        config+=["-DVIDELICET_ARTIST_HOST=ON",f"-DVIDELICET_TCL_PREFIX={opts.tcl.resolve().as_posix()}"]
        targets=["videlicet-artist"]
    else:
        source=ROOT/"I2jPipeline"
        if not opts.sdk:
            raise ValueError("Set --sdk to the GStreamer 1.0.7 development SDK for I2JPipeline.")
        config.extend([f"-DI2J_SDK={opts.sdk.resolve().as_posix()}",f"-DI2J_BUILD={opts.group}"])
        targets=["I2JPipeline"]
    directory=out/opts.group
    if run(["cmake","-S",source,"-B",directory,*config],env,out/"diagnostics"/(opts.group+"-configure.log")):
        return 1
    if opts.configure: return 0
    return run(["cmake","--build",directory,"--parallel",str(opts.jobs),"--target",*targets],
               env,out/"diagnostics"/(opts.group+"-build.log"))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("group",choices=["windows","managed","plugins","drivers","helpers","renderer","artist","hd","jr","jr615","pipeline-helpers"])
    parser.add_argument("--output",type=Path,default=ROOT.parent/"openstar-out")
    parser.add_argument("--jobs",type=int,default=2)
    parser.add_argument("--offline",action="store_true",help="Use only packages already in the NuGet cache.")
    parser.add_argument("--list",action="store_true",help="List MSBuild project paths.")
    parser.add_argument("--project",action="append",help="Limit MSBuild to a project name. May be repeated.")
    parser.add_argument("--configure",action="store_true",help="Configure the CMake project without starting compilation.")
    parser.add_argument("--passthrough",action="store_true",help="Also build the audio passthrough without watermarking.")
    for flag in ("msbuild","wdk","mingw","sdk","tcl","libav"):
        parser.add_argument("--"+flag,type=Path)
    a=parser.parse_args()
    if a.jobs<1: parser.error("--jobs must be positive")
    out=a.output.resolve()
    env=environment(out,a.jobs)
    if a.group in ("renderer","artist","hd","jr","jr615","pipeline-helpers"):
        return native(a,out,env)
    return windows(a,out,env)


if __name__=="__main__":
    try:
        sys.exit(main())
    except (ValueError,OSError,subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
