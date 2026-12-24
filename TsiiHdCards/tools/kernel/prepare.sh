#!/bin/bash
# Prepare a Linux 2.6.23 tree configured like the cards' kernel (2.6.23-rc9-g4f85bb5e,
# arch/ppc, CONFIG_DASH31, 440SPe) for building the 3D Crew's modules out of tree.
#
#   usage: tools/kernel/prepare.sh [KDIR]      (run inside WSL; default KDIR below)
#
# The tarball is linux-2.6.23.tar.xz from kernel.org (G:\OS2-stage\toolchain\src). The tree
# is unpacked on the WSL ext4 disk because kbuild over /mnt/g is unusably slow.
#
# Differences from the original build tree, all recorded in docs/BUILD.md:
#   - vanilla 2.6.23 instead of the 3D Crew's 2.6.23-rc9-g4f85bb5e git tree (not available);
#   - CONFIG_DASH31 (the cards' board) does not exist upstream: patches/dash31-board.patch
#     adds the board as reconstructed from the binary (src/linux, docs/kernel-dash31.md):
#     dash31.c/.h, the ppc440spe.c changes, the MTD map, the two GPIO SPI masters and
#     their Kconfig/Makefile entries. It replaces the earlier INFERRED stub
#     (patches/dash31-kconfig-stub.patch), which is reverted first from a tree prepared
#     with it;
#   - AMCC_PPC440SPE_ADMA (and its ASYNC_CORE), IBM_EMAC_NR_START and PPC_PAGE_4K belong to
#     vendor code that is identified, not reconstructed, and drop out of the config; they
#     do not affect the modules' headers.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
KDIR="${1:-$HOME/os2-stage/hdcards/linux-2.6.23}"
TARBALL=/mnt/g/OS2-stage/toolchain/src/linux-2.6.23.tar.xz
source "$HERE/../toolchain/env.sh"

if [ ! -f "$KDIR/Makefile" ]; then
    mkdir -p "$(dirname "$KDIR")"
    T=$(mktemp -d "$(dirname "$KDIR")/unpack.XXXXXX")
    tar xJf "$TARBALL" -C "$T"
    mv "$T/linux-2.6.23" "$KDIR"; rmdir "$T"
fi
cd "$KDIR"
# a tree prepared with the old INFERRED stub: take the stub out again
if [ ! -f arch/ppc/platforms/4xx/dash31.c ] \
        && grep -q 'CONFIG_YUCCA) || defined(CONFIG_DASH31)' include/asm-ppc/ibm4xx.h; then
    patch -p1 -R -s < "$HERE/patches/dash31-kconfig-stub.patch"
fi
# apply each patch once (-N skips hunks that are already in place)
for p in dash31-board make4; do
    patch -p1 -N -r - -s < "$HERE/patches/$p.patch" || true
done
# release string of the cards' kernel (uname -r / module vermagic): 2.6.23-rc9-g4f85bb5e
sed -i 's/^EXTRAVERSION =.*/EXTRAVERSION = -rc9-g4f85bb5e/' Makefile
# host tools of 2.6.23 with gcc 14: gnu89, COMMON globals, no -Werror
HOSTCFLAGS="-fcommon -std=gnu89 -Wno-error"
cp "$HERE/dash31.config" .config
yes "" | make ARCH=ppc CROSS_COMPILE=powerpc-linux-gnu- HOSTCFLAGS="$HOSTCFLAGS" silentoldconfig >/dev/null
make ARCH=ppc CROSS_COMPILE=powerpc-linux-gnu- HOSTCFLAGS="$HOSTCFLAGS" modules_prepare
echo "prepared $KDIR"
