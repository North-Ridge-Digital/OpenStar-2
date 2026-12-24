# OpenStar2

IntelliStar 2, Opened for the rest of us.
Note: Although it is possible to build this for linux, there is no work done to make that happen here. Videlicet does not require an NVidia GPU however.
And another thing- yes this was made possible through AI assistance, and I won't deny that. We won't deny that.

So.. either way, enjoy this, experiment, grow from our work. Who knows, maybe somebody will make an AI-Free version, we would swap to it personally too.
Also, bug reports will be ignored 95% of the time, we leave it to the community to fork and fix. 

Merry Christmas from the folks at North Ridge Digital,
Queerious, TWCNyx & OSXSierra

The following build instructions are the work of Generative AI in order to get the docs out as fast as possible, they will be rewritten at a later date.


## Build inputs

1. Extract the matching release's **OpenStar2-build-references.zip** at the root of this checkout. That places .NET references and Viz import libraries in ThirdParty and F# metadata in Tools/fsharp.
2. Use Python 3.11 or newer. For Windows projects, use Visual Studio 2022 Build Tools with the C++, C++/CLI, ATL, .NET desktop and F# components, v143, a Windows 10 SDK and MSBuild. NuGet supplies framework reference assemblies, including Microsoft.NETFramework.ReferenceAssemblies 1.0.3.
3. For drivers, point the build at extracted Windows SDK and WDK packages. See Tools/build/fetch-wdk.sh for package layout. The settings target 10.0.26100.0.
4. For CMake builds, put CMake and Ninja on PATH. Use MinGW-w64 GCC with zlib and libtiff 4.5 or newer. The appliance renderer and pipelines use an i686 toolchain. The desktop Artist host uses a separate 64-bit UCRT toolchain and Tcl/Tk 8.6.
5. For the pipelines, use an i686 SDK containing the headers and import libraries for GLib 2.32 and GStreamer 1.0.7. I2jPipeline/scripts/build/make_sdk.sh documents its construction. Appliance content, vendor runtimes and local configuration are separate inputs.

## Windows projects

Run these commands in PowerShell at the checkout root. Adjust the example installation paths to match the machine.

```powershell
$build = '.\Tools\build\openstar.py'
python $build windows --list
python $build windows --wdk D:\tools\wdk --jobs 2
```

Choose **managed**, **plugins**, **drivers** or **helpers** in place of **windows** for a subset. Pass **--project TWC.I2Service** to select one entry and its dependencies. The Viz plug-ins use the managed remoting contract, so build the managed group first. Use **--offline** when the NuGet cache is populated. Set **--msbuild** to MSBuild.exe if automatic discovery fails.

MSBuild writes to the component projects' Release directories. Drivers go under the respective out directories. The two bus drivers have the same filename and different CPU architectures. Keep them separate. Building a driver does not install it.

## Renderer and editor

```powershell
$win32 = 'D:\tools\mingw32'
$win64 = 'D:\tools\ucrt64'
python $build renderer --mingw $win32
python $build artist --mingw $win64 --tcl D:\tools\tcltk86
```

The default output directory is **openstar-out** beside the checkout. Change it with **--output**. **renderer/viz-front** contains the 32-bit GUI launcher. **renderer/videlicet.exe** is the console program. The desktop editor host in **artist** expects the matching Tcl/Tk scripts and installed UI resources.

## Pipeline variants

```powershell
$gst = 'D:\tools\i2j-sdk'
python $build hd --mingw $win32 --sdk $gst
python $build jr --mingw $win32 --sdk $gst
python $build jr615 --mingw $win32 --sdk $gst
python $build pipeline-helpers --mingw $win32
```

The **hd** and **jr** targets build version 6.14.1. **jr615** builds the 6.15.1 Junior variant. Each directory contains its own I2JPipeline.exe.

The helpers build includes the performance counter utility and the Media SDK dispatcher. The dispatcher requires a compatible Intel runtime. Add **--libav** with the directory containing the configured 32-bit Libav 0.8.6 sources and static libraries for the AC-3 compatibility libraries. Add **--passthrough** to build the optional Nielsen interface with no watermark insertion. These compatibility paths are described by the implementation in I2jPipeline/tests/wrappers. Verification-only stub projects are excluded from the release build.

## Scope

The Windows binaries are intended for integration testing. A running appliance also needs its media pools, service configuration, data and compatible hardware. This repository includes executable scripts, transforms and schemas from I2Content. It excludes appliance-specific installations and data dumps. Board firmware and the GStreamer patch sets retain separate toolchains in CirrusCard, TsiiHdCards and TwcGstSdk.

TLDR on this part: swap out compiled binaries in an i2 with our alternatives and it should:tm: just work but you'll need to fiddle with a few other things, our working environment is literally one folder with everything an i2 needs, it renders out perfectly fine.

