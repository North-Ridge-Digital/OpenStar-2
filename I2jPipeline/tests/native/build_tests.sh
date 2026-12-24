#!/bin/sh
# Build the card-free test harnesses with i686-w64-mingw32 (WSL/Linux).
# usage: build_tests.sh [outdir]      (default <repo>/build/tests)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${1:-$REPO/build/tests}
CC=${CC:-i686-w64-mingw32-gcc}
mkdir -p "$OUT"
# reconstructed TwcVitc.c is compiled from a copy so that "TwcVitc.h" resolves
# to the shim (the real header pulls in the GStreamer type universe)
cp "$REPO/src/TwcVitc.c" "$OUT/TwcVitc_rebuilt.c"
$CC -O1 -Wall -Wno-parentheses -I "$REPO/tests/native/shim" -I "$REPO/tests/native" \
    -Wl,--image-base=0x20000000 -Wl,--disable-dynamicbase \
    -o "$OUT/vitc_harness.exe" "$REPO/tests/native/vitc_harness.c" "$OUT/TwcVitc_rebuilt.c"
$CC -O1 -Wall -fms-extensions -malign-double -o "$OUT/api_harness.exe" "$REPO/tests/wrappers/api_harness.c"
ls -l "$OUT"
