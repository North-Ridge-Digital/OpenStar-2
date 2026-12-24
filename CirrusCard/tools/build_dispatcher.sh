#!/bin/sh
# Build dispatcher.arm in WSL. The 32-bit Sourcery 2009q1 cc1plus cannot stat files on
# /mnt/g (drvfs inode numbers overflow: "Value too large for defined data type"), so the
# sources and headers are copied to a native scratch directory, built there, and the
# result is copied to $OUT (default G:\OS2-stage\cirrus\build\dispatcher).
#   usage: sh tools/build_dispatcher.sh [make target]
set -e
REPO=$(cd "$(dirname "$0")/.." && pwd)
TC=${TC:-$HOME/arm-2009q1}
OUT=${OUT:-/mnt/g/OS2-stage/cirrus/build/dispatcher}
ROOTFS=${ROOTFS:-/mnt/g/i2cards/extracted/cirrus}
W=${W:-/tmp/cirrus-build}
rm -rf "$W"
mkdir -p "$W/src/dispatcher" "$W/src/common" "$W/src/modules/twc_dma" "$W/alsa-include" "$OUT"
cp "$REPO"/src/dispatcher/*.cpp "$REPO"/src/dispatcher/*.h "$REPO"/src/dispatcher/Makefile "$W/src/dispatcher/"
cp -r "$REPO"/src/common/messages "$W/src/common/"
cp "$REPO"/src/modules/twc_dma/twc_dma.h "$W/src/modules/twc_dma/"
cp -r /mnt/g/OS2-stage/cirrus/alsa-include/alsa "$W/alsa-include/"
cp "$ROOTFS"/lib/libasound.so.2.0.0 "$W/"
make -C "$W/src/dispatcher" TC="$TC" ROOTFS="$W/rootfs-unused" ALSAINC="$W/alsa-include" \
     OUT="$W/build" LIBASOUND="$W/libasound.so.2.0.0" ${1:-all}
[ -f "$W/build/dispatcher.arm" ] && cp "$W"/build/dispatcher.arm "$W"/build/dispatcher.sym.arm "$W"/build/*.o "$OUT/"
echo "built -> $OUT"
