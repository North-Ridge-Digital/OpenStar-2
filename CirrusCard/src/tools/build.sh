#!/bin/sh
# Build the /twc utility programs (src/tools) in WSL with the Sourcery 2009q1 toolchain.
# The 32-bit cc1plus/ld cannot stat files on /mnt/g (drvfs inode numbers overflow), so the
# sources, the ALSA headers and the card's libasound are staged in a native scratch directory;
# the binaries are copied to $OUT (default <repo>/out/tools).
#   usage: sh src/tools/build.sh [make target]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
TC=${TC:-$HOME/arm-2009q1}
OUT=${OUT:-$REPO/out/tools}
ROOTFS=${ROOTFS:-/mnt/g/i2cards/extracted/cirrus}
W=${W:-/tmp/cirrus-tools}
rm -rf "$W"
mkdir -p "$W/src" "$W/src/asound" "$W/build" "$OUT"
cp -r "$REPO"/src/tools/. "$W/src/"
cp -r /mnt/g/OS2-stage/cirrus/alsa-include "$W/src/alsa-include"
cp "$ROOTFS"/lib/libasound.so.2.0.0 "$W/src/asound/"
ln -sf libasound.so.2.0.0 "$W/src/asound/libasound.so"
make -C "$W/src" TC="$TC" OUT="$W/build" ${1:-all}
cp "$W"/build/*.arm "$OUT/"
echo "built -> $OUT"
