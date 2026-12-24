#!/bin/bash
# Build the reconstructed card kernel modules against the prepared 2.6.23 tree and
# compare them with the originals.
#
#   usage (inside WSL): tools/build_modules.sh [module ...]     default: all
#
# Output: out/modules/<name>.ko, out/verify/<name>.md/.json (tools/elfcmp.py)
set -e
REPO="$(cd "$(dirname "$0")/.." && pwd)"
KDIR="${KDIR:-$HOME/os2-stage/hdcards/linux-2.6.23}"
WORK="${WORK:-$HOME/os2-stage/hdcards/modbuild}"
ORIG="${ORIG:-/mnt/g/i2cards/extracted/decoder/twc/modules}"
source "$REPO/tools/toolchain/env.sh"

# gcc 14 building for a gcc 4.2.2 kernel:
#   -fno-pie/-fno-pic      Debian gcc defaults to PIE
#   -fgnu89-inline         2.6.23 relies on gnu89 "extern inline"
#   -fno-inline-small-functions -fno-ipa-*  keep gcc 4.2's inlining decisions (only static
#                          functions DWARF marks as inlined get inlined)
#   -fsection-anchors      gcc 4.2 addressed file-local data relative to one section anchor
#   -fno-crossjumping -fno-tree-tail-merge
#                          gcc 14 merges/duplicates the two __copy_tofrom_user calls of an
#                          inlined copy_from_user differently from gcc 4.2
#   __DATE__/__TIME__      the original build stamp printed by ts2_linux_init
COMPAT="${COMPAT_EXTRA:-} -fno-pie -fno-pic -fgnu89-inline -std=gnu89 -fno-inline-small-functions \
 -fno-ipa-cp-clone -fno-ipa-sra -fno-ipa-icf -fno-partial-inlining -fno-ipa-cp -fno-early-inlining -fno-inline-functions -fsection-anchors \
 -fno-crossjumping -fno-tree-tail-merge \
 -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-delete-null-pointer-checks \
 -Wno-builtin-macro-redefined -D__DATE__=\"\\\"Aug 27 2015\\\"\" -D__TIME__=\"\\\"17:12:53\\\"\" \
 -Wno-error -Wno-pointer-sign -Wno-address-of-packed-member -Wno-int-conversion \
 -Wno-incompatible-pointer-types -Wno-implicit-function-declaration"

mods="${*:-ts2_pcie}"
mkdir -p "$REPO/out/modules" "$REPO/out/verify"
for m in $mods; do
    case $m in
        ts2_pcie)    sub=src/ppc/modules/ts2_pcie/src ;;
        ts2_fpga)    sub=src/ppc/modules/ts2_fpga/src ;;
        ts2_davinci) sub=src/ppc/modules/davinci ;;
        *) echo "unknown module $m"; exit 1 ;;
    esac
    # build in a copy on the WSL disk (kbuild writes next to the sources)
    rm -rf "$WORK/$m"; mkdir -p "$WORK/$m"
    (cd "$REPO" && tar cf - src) | tar xf - -C "$WORK/$m"
    make -C "$KDIR" ARCH=ppc CROSS_COMPILE=powerpc-linux-gnu- \
        TS2_COMPAT_CFLAGS="$COMPAT" M="$WORK/$m/$sub" modules
    cp "$WORK/$m/$sub/$m.ko" "$REPO/out/modules/$m.ko"
done
