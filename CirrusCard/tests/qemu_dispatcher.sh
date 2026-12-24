#!/bin/sh
# Runs the original and the rebuilt dispatcher.arm under qemu-arm-static with the card
# rootfs as the library root (read-only). Without /dev/twc_dma both must stop the same way:
# setup fails to open the device, clears the run flag, main deletes the Main thread.
# usage (WSL): sh tests/qemu_dispatcher.sh [orig] [rebuilt]
ROOTFS=${ROOTFS:-/mnt/g/i2cards/extracted/cirrus}
ORIG=${1:-/mnt/g/OS2-stage/ida/cirrus/bin/dispatcher.arm}
REB=${2:-/mnt/g/OS2-stage/cirrus/build/dispatcher/dispatcher.arm}
OUT=${OUT:-/tmp/cirrus-qemu}
mkdir -p "$OUT"
for which in orig reb; do
    if [ $which = orig ]; then b=$ORIG; else b=$REB; fi
    cd /tmp && timeout 30 qemu-arm-static -L "$ROOTFS" "$b" > "$OUT/$which.txt" 2>&1
    echo "exit=$?" >> "$OUT/$which.txt"
    sed -i 's/pid [0-9]*/pid N/; s/Thread [0-9]* /Thread N /' "$OUT/$which.txt"
done
if diff "$OUT/orig.txt" "$OUT/reb.txt"; then echo "qemu: outputs identical"; cat "$OUT/orig.txt"; else echo "qemu: outputs differ"; fi
