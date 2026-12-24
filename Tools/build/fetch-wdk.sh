#!/bin/sh
# Download and extract the Windows Driver Kit + SDK headers/libs as NuGet packages, without
# installing anything (no WDK/VS extension on C:). Used by kernel-mode parts such as
# TsiiBusDriver, whose .vcxproj points at the extracted tree through the WdkPackages property.
#
# usage: fetch-wdk.sh [dest-dir] [version]
#   dest-dir  default: G:/OS2-stage/wdk   (about 2.5 GB extracted; keep it off C:)
#   version   default: 10.0.26100.6584
#
# Result: <dest>/microsoft.windows.wdk.x64/c/...        km headers, KMDF headers/libs, km libs
#         <dest>/microsoft.windows.sdk.cpp/c/...        shared headers (specstrings.h, ...)
#         <dest>/microsoft.windows.sdk.cpp.x64/c/...    x64 SDK libs
#         <dest>/nupkg/*.nupkg                          the downloaded packages
set -e
DEST=${1:-G:/OS2-stage/wdk}
VER=${2:-10.0.26100.6584}
mkdir -p "$DEST/nupkg"
for pkg in microsoft.windows.wdk.x64 microsoft.windows.sdk.cpp microsoft.windows.sdk.cpp.x64; do
    nupkg="$DEST/nupkg/$pkg.nupkg"
    if [ ! -s "$nupkg" ]; then
        echo "fetch-wdk.sh: downloading $pkg $VER"
        curl -fL --retry 3 -o "$nupkg" "https://api.nuget.org/v3-flatcontainer/$pkg/$VER/$pkg.$VER.nupkg"
    fi
    if [ ! -d "$DEST/$pkg/c" ]; then
        echo "fetch-wdk.sh: extracting $pkg"
        rm -rf "$DEST/$pkg"
        mkdir -p "$DEST/$pkg"
        # nupkg = zip; Git Bash has no unzip, python's zipfile is everywhere here
        python -I -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$nupkg" "$DEST/$pkg"
    fi
done
echo "fetch-wdk.sh: WDK packages ready in $DEST"
