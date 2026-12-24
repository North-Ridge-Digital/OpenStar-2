#!/bin/sh
# Builds cardsim.so with the Sourcery 2009q1 toolchain and runs the original and the rebuilt
# dispatcher.arm against it under qemu-arm-static, then compares the deterministic logs.
#   usage (WSL): sh tests/sim/run.sh [pcrs]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
TC=${TC:-$HOME/arm-2009q1}
ROOTFS=${ROOTFS:-/mnt/g/i2cards/extracted/cirrus}
ORIG=${ORIG:-/mnt/g/OS2-stage/ida/cirrus/bin/dispatcher.arm}
REB=${REB:-/mnt/g/OS2-stage/cirrus/build/dispatcher/dispatcher.arm}
W=${W:-/tmp/cardsim}
PCRS=${1:-4000}
rm -rf "$W"; mkdir -p "$W/src"
cp "$REPO"/tests/sim/cardsim.c "$REPO"/src/common/messages/*.h "$W/src/"
"$TC"/bin/arm-none-linux-gnueabi-gcc -std=gnu99 -O2 -Wall -shared -fPIC -I"$W/src" \
    -o "$W/cardsim.so" "$W/src/cardsim.c" -ldl -lpthread
for which in orig reb; do
    if [ $which = orig ]; then b=$ORIG; else b=$REB; fi
    cp "$b" "$W/$which.arm"
    (cd "$W" && SIM_LOG="$W/$which.log" SIM_PCRS=$PCRS timeout 900 qemu-arm-static -L "$ROOTFS" \
        -E LD_PRELOAD="$W/cardsim.so" -E SIM_LOG="$W/$which.log" -E SIM_PCRS=$PCRS \
        "$W/$which.arm" > "$W/$which.out" 2>&1) || true
done
for which in orig reb; do
    # stdout without the timing-dependent lines; Composite-thread lines (contact closure)
    # are compared separately because their interleaving with Main's is timing-dependent
    # (two threads write to std::cout unsynchronised, so a Composite fragment can land
    # inside a Main line: cut those fragments out before comparing)
    sed -E 's/Contact closure o(n|ff)//g; s/Relay off//g; s/Frame underrun//g' "$W/$which.out" |
        grep -v -E "^$|pid [0-9]+|bypassed|underrun|^ =  page|audwr_cnt|Overrun|Dropping|Done dropping|xrun|queue depths" \
        | tr -d '\n' | fold -w 100 > "$W/$which.main" || true   # line breaks of spliced lines are lost too
    grep -o -E "Contact closure o(n|ff)" "$W/$which.out" > "$W/$which.gpi" || true
    for c in D R K H; do grep "^$c " "$W/$which.log" > "$W/$which.$c" || true; done
    # displayed frames: id + CC register (the last GPIO clear value depends on underrun timing)
    grep "^V " "$W/$which.log" | cut -d" " -f1-3 > "$W/$which.V" || true
    grep "^A " "$W/$which.log" > "$W/$which.A" || true
    grep "^S " "$W/$which.log" > "$W/$which.S" || true
done
status=0
# exact: duty values, releases, stats keys, host lines, Main-thread stdout
for c in D R K H main; do
    if cmp -s "$W/orig.$c" "$W/reb.$c"; then echo "same  $c ($(wc -l < "$W/orig.$c") lines)"
    else echo "DIFF  $c"; status=1; fi
done
# prefix: streams whose length depends on how far playout got before the host exits
for c in V gpi A S; do
    n=$(wc -l < "$W/orig.$c"); m=$(wc -l < "$W/reb.$c"); k=$(( n < m ? n : m ))
    head -n $k "$W/orig.$c" > "$W/p1"; head -n $k "$W/reb.$c" > "$W/p2"
    if cmp -s "$W/p1" "$W/p2"; then echo "same  $c: first $k lines (orig $n, rebuilt $m)"
    else echo "DIFF  $c"; status=1; fi
done
exit $status
