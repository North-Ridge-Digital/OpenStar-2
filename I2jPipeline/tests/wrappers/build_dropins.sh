#!/bin/sh
# build_dropins.sh -- functional drop-ins for the vendor wrapper DLLs (no vendor SDKs).
#
# TwcNielsenApi.dll: the 3D Crew wrapper code (wrappers/TwcNielsenApi/TwcNielsenApi.cpp)
# against the Nielsen boundary with TWC_NIELSEN_NOOP_ENGINE: Init/Get/Set answer as
# stock, Start/Stop succeed, and Push passes the PCM back unmodified through the data
# callback -- watermarking disabled, no vendor engine.
#
# TwcDolbyEncoderApi.dll / TwcDolbyDecoderApi.dll: the 3D Crew forwarders
# (wrappers/TwcDolby{Encoder,Decoder}Api/TwcDolby*Api.c) linked against the libav
# AC-3 encoder/decoder (dolby_{enc,dec}_libav.c) from the gst-libav 1.0.7 snapshot
# built for libgstlibav (G:\OS2\TwcGstSdk\build_libgstlibav.sh, libav 0.8.6 /
# libavcodec 53.35).  Functional replacements for the vendor SDKs, not
# bit-identical.  Set LIBAV_DIR to the snapshot's libav build tree (default
# $HOME/i2j/gst-libav-1.0.7-3d/gst-libs/ext/libav).
#
# usage: build_dropins.sh [outdir]   (WSL trivalent, i686-w64-mingw32-g++/gcc)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${1:-$REPO/build/dropins}
CXX=${CXX:-i686-w64-mingw32-g++}
CC=${CC:-i686-w64-mingw32-gcc}
LIBAV_DIR=${LIBAV_DIR:-$HOME/i2j/gst-libav-1.0.7-3d/gst-libs/ext/libav}
mkdir -p "$OUT"
W=$REPO/wrappers

$CXX -O2 -g -Wall -fms-extensions -malign-double -DTWC_NIELSEN_NOOP_ENGINE \
    -shared -static-libgcc -static-libstdc++ -o "$OUT/TwcNielsenApi.dll" \
    "$W/TwcNielsenApi/TwcNielsenApi.cpp" "$W/vendor_stubs/TwcNielsen_stub.cpp" \
    "$W/TwcNielsenApi/TwcNielsenApi.def"
ls -l "$OUT/TwcNielsenApi.dll"

if [ -f "$LIBAV_DIR/libavcodec/libavcodec.a" ] && [ -f "$LIBAV_DIR/libavutil/libavutil.a" ]; then
    AV_CFLAGS="-O2 -g -Wall -fms-extensions -malign-double -I$LIBAV_DIR"
    AV_LIBS="$LIBAV_DIR/libavcodec/libavcodec.a $LIBAV_DIR/libavutil/libavutil.a -lws2_32 -lm"

    $CC $AV_CFLAGS -shared -static-libgcc \
        -o "$OUT/TwcDolbyEncoderApi.dll" \
        "$W/TwcDolbyEncoderApi/TwcDolbyEncoderApi.c" \
        "$W/TwcDolbyEncoderApi/dolby_enc_libav.c" \
        "$W/TwcDolbyEncoderApi/TwcDolbyEncoderApi.def" \
        $AV_LIBS
    ls -l "$OUT/TwcDolbyEncoderApi.dll"

    $CC $AV_CFLAGS -shared -static-libgcc \
        -o "$OUT/TwcDolbyDecoderApi.dll" \
        "$W/TwcDolbyDecoderApi/TwcDolbyDecoderApi.c" \
        "$W/TwcDolbyDecoderApi/dolby_dec_libav.c" \
        "$W/TwcDolbyDecoderApi/TwcDolbyDecoderApi.def" \
        $AV_LIBS
    ls -l "$OUT/TwcDolbyDecoderApi.dll"
else
    echo "ERROR: libav static libraries not found under $LIBAV_DIR (set LIBAV_DIR)" >&2
    exit 1
fi

# Pipeline-style API gate harness (run on Windows: dolby_harness.exe <dir of the DLLs>)
if [ -f "$REPO/tests/wrappers/dolby_harness.c" ]; then
    $CC -O2 -Wall -malign-double -I"$REPO/wrappers/boundary" \
        -o "$OUT/dolby_harness.exe" "$REPO/tests/wrappers/dolby_harness.c" -lm
    ls -l "$OUT/dolby_harness.exe"
fi
