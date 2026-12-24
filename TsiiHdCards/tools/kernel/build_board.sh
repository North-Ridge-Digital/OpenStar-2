#!/bin/bash
# Build the reconstructed Dash31 board objects in a tree prepared by prepare.sh and
# copy them to out/kernel/ for tools/kernel/objcmp.py.
#
#   usage (inside WSL): tools/kernel/build_board.sh [KDIR]
#
# The cards' vmlinux cannot be linked from this tree: the 4xx PCIe layer, the ADMA
# driver and the DENX EMAC/OCP changes are not reconstructed, and vanilla 2.6.23
# does not build completely with gcc 14 (assembler syntax in arch/ppc/kernel/misc.S).
# The board objects are compiled on their own instead.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
KDIR="${1:-$HOME/os2-stage/hdcards/linux-2.6.23}"
source "$HERE/../toolchain/env.sh"
# gcc 14 building gcc 4.2.2 code (2.6.23 has no KCFLAGS; CFLAGS_KERNEL applies to built-in
# objects): same reasoning as tools/build_modules.sh, except that
# static functions called once are inlined (gcc 4.2 did so in dash31_setup_arch).
KC="-fno-pie -fno-pic -fgnu89-inline -std=gnu89 -fcommon -fno-stack-protector \
 -fno-delete-null-pointer-checks -fno-ipa-cp-clone -fno-ipa-sra -fno-ipa-icf -fno-ipa-cp \
 -fno-partial-inlining -fno-tree-loop-distribute-patterns -fno-crossjumping -fno-tree-tail-merge \
 -fno-printf-return-value -fno-store-merging \
 -Wno-error -Wno-pointer-sign -Wno-int-conversion -Wno-incompatible-pointer-types \
 -Wno-implicit-function-declaration -Wno-address-of-packed-member"
OBJS="arch/ppc/platforms/4xx/dash31.o arch/ppc/platforms/4xx/ppc440spe.o
      drivers/mtd/maps/dash31.o drivers/spi/spi_thunderstorm.o drivers/spi/spi_nielsen.o
      arch/ppc/kernel/setup.o"
cd "$KDIR"
# refresh the reconstructed files from the repo (the patch put them there once)
(cd "$REPO/src/linux" && find . -type f) | while read -r f; do
    cmp -s "$REPO/src/linux/$f" "$f" || cp "$REPO/src/linux/$f" "$f"
done
make ARCH=ppc CROSS_COMPILE=powerpc-linux-gnu- HOSTCFLAGS="-fcommon -std=gnu89 -Wno-error" \
    CFLAGS_KERNEL="$KC" $OBJS
mkdir -p "$REPO/out/kernel"
for o in $OBJS; do
    n=$(echo "$o" | tr / _)
    cp "$o" "$REPO/out/kernel/$n"
    echo "out/kernel/$n"
done
