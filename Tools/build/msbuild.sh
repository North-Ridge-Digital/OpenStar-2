#!/bin/sh
# Run the Visual Studio 2022 Build Tools MSBuild (needed for .vcxproj / C++/CLI and for
# .NET Framework resource generation). Usage: msbuild.sh <project> [msbuild args...]
# The install is located with vswhere (it lives on G:, not C:). Defaults: restore, Release.
VSWHERE="/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe"
VS=$("$VSWHERE" -latest -all -products '*' -property installationPath | tr -d '\r')
[ -n "$VS" ] || { echo "msbuild.sh: no Visual Studio found by vswhere" >&2; exit 2; }
exec "$VS/MSBuild/Current/Bin/MSBuild.exe" "$@" -restore -p:Configuration=Release -m -v:m -nologo
