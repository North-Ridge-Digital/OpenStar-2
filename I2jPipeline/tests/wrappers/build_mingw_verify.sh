#!/bin/sh
# Cross-build the four wrapper DLLs and the two helper programs with
# i686-w64-mingw32 (Debian: gcc-mingw-w64-i686 g++-mingw-w64-i686) in the
# VerifyStub configuration (vendor SDKs replaced by wrappers/vendor_stubs).
# This is a substitute for the MSVC v143 projects when MSVC is unavailable;
# it checks that the sources compile as 32-bit code, that the DWARF layout
# assertions hold, and that the export tables can be compared (compare_exports.py).
# usage: build_mingw_verify.sh [outdir]   (run from anywhere; WSL or Linux)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${1:-$REPO/build/mingw-verify}
CC=${CC:-i686-w64-mingw32-gcc}
CXX=${CXX:-i686-w64-mingw32-g++}
W=$REPO/wrappers
mkdir -p "$OUT"
CFLAGS="-O0 -g -Wall -fms-extensions -malign-double"
# -malign-double: MSVC aligns 64-bit members to 8 inside structs; the DWARF
# sizes in wrappers/boundary/*.h (asserted at compile time) assume that.
$CC $CFLAGS -shared -o "$OUT/TwcMSDKApi.dll" "$W/TwcMSDKApi/TwcMSDKApi.c" \
    "$W/vendor_stubs/TwcMSDK_stub.c" "$W/TwcMSDKApi/TwcMSDKApi.def" -Wl,--kill-at
$CC $CFLAGS -shared -o "$OUT/TwcDolbyDecoderApi.dll" "$W/TwcDolbyDecoderApi/TwcDolbyDecoderApi.c" \
    "$W/vendor_stubs/TwcDolbyDecoder_stub.c" "$W/TwcDolbyDecoderApi/TwcDolbyDecoderApi.def"
$CC $CFLAGS -shared -o "$OUT/TwcDolbyEncoderApi.dll" "$W/TwcDolbyEncoderApi/TwcDolbyEncoderApi.c" \
    "$W/vendor_stubs/TwcDolbyEncoder_stub.c" "$W/TwcDolbyEncoderApi/TwcDolbyEncoderApi.def"
$CXX -O0 -g -Wall -shared -static-libgcc -static-libstdc++ -o "$OUT/TwcNielsenApi.dll" \
    "$W/TwcNielsenApi/TwcNielsenApi.cpp" "$W/vendor_stubs/TwcNielsen_stub.cpp" \
    "$W/TwcNielsenApi/TwcNielsenApi.def"
H=$REPO/helpers
$CC -O1 -Wall -o "$OUT/UdpMcTester.exe" "$H/UdpMcTester/UdpMcTester.c" -lws2_32 -lwinmm -liphlpapi
$CC -O1 -Wall -o "$OUT/I2jPipelineUtil.exe" "$H/I2jPipelineUtil/I2jPipelineUtil.c"
ls -l "$OUT"
