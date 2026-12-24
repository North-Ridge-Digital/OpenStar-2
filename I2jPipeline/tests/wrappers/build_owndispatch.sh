#!/bin/sh
# TwcMSDKApi.dll with our own Media SDK dispatcher (wrappers/TwcMSDKApi/mfx_dispatch_os2.c) instead
# of Intel's libmfx.lib: the 3D Crew forwarders + a dispatcher that loads the unit's libmfxsw32.dll /
# libmfxhw32.dll.  This is the build that is swapped into the stack (OS2 integration).
# usage: build_owndispatch.sh [outdir]   (WSL trivalent, i686-w64-mingw32)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${1:-$REPO/build/mingw-owndispatch}
CC=${CC:-i686-w64-mingw32-gcc}
W=$REPO/wrappers
mkdir -p "$OUT"
$CC -O2 -Wall -fms-extensions -malign-double -shared -static-libgcc \
    -o "$OUT/TwcMSDKApi.dll" "$W/TwcMSDKApi/TwcMSDKApi.c" "$W/TwcMSDKApi/mfx_dispatch_os2.c" \
    "$W/TwcMSDKApi/TwcMSDKApi.def" -Wl,--kill-at -ladvapi32
i686-w64-mingw32-objdump -p "$OUT/TwcMSDKApi.dll" | grep 'DLL Name'
ls -l "$OUT/TwcMSDKApi.dll"
