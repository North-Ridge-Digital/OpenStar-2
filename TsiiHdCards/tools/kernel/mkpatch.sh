#!/bin/bash
# Regenerate tools/kernel/patches/dash31-board.patch from src/linux.
#
#   usage (inside WSL): tools/kernel/mkpatch.sh
#
# src/linux holds the reconstructed board files of the cards' kernel at their kernel
# tree paths: new files (dash31.c/.h, the MTD map, the two GPIO SPI masters, two
# headers) and complete copies of the vanilla 2.6.23 files they change (Kconfig,
# Makefile, ppc440spe.c, ibm4xx.h). The patch is the difference between vanilla
# linux-2.6.23 (G:\OS2-stage\toolchain\src\linux-2.6.23.tar.xz) and vanilla with
# src/linux laid over it.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
TARBALL=/mnt/g/OS2-stage/toolchain/src/linux-2.6.23.tar.xz
W=$(mktemp -d "$HOME/os2-stage/hdcards/mkpatch.XXXXXX")
trap 'rm -rf "$W"' EXIT
cd "$REPO/src/linux"
files=$(find . -type f | sed 's|^\./||' | LC_ALL=C sort)
mkdir -p "$W/a" "$W/b"
# vanilla copies of the files that exist upstream
tar xJf "$TARBALL" -C "$W" $(for f in $files; do echo "linux-2.6.23/$f"; done) 2>/dev/null || true
for f in $files; do
    if [ -f "$W/linux-2.6.23/$f" ]; then
        mkdir -p "$W/a/$(dirname "$f")"; cp "$W/linux-2.6.23/$f" "$W/a/$f"
    fi
    mkdir -p "$W/b/$(dirname "$f")"; cp "$f" "$W/b/$f"
done
OUT="$HERE/patches/dash31-board.patch"
{
cat <<'HDR'
Dash31 board support of the IntelliStar 2 HD cards' kernel (2.6.23-rc9-g4f85bb5e,
arch/ppc, CONFIG_DASH31), reconstructed from the binary; generated from src/linux by
tools/kernel/mkpatch.sh. See docs/kernel-dash31.md.

  arch/ppc/platforms/4xx/dash31.c, dash31.h   board setup, PCI-X/PCIe hoses, IRQ map
  arch/ppc/platforms/4xx/ppc440spe.c          UIC external IRQs, ADMA/I2O RAID devices
  drivers/mtd/maps/dash31.c                   "TSII Flash" map and partitions
  drivers/spi/spi_thunderstorm.c, spi_nielsen.c  GPIO bit-banged SPI masters
  arch/ppc/syslib/ppc4xx_pcie.h, include/asm-ppc/ppc440spe_adma.h  declarations only
  Kconfig/Makefile hunks, include/asm-ppc/ibm4xx.h

Not included (vendor code, identified only): the 4xx PCIe layer (ppc4xx_pcie),
the AMCC ADMA driver, the DENX EMAC/PHY and OCP changes.
HDR
cd "$W" && diff -urN a b | sed -e 's|^--- a/\([^\t]*\)\t.*|--- a/\1|' -e 's|^+++ b/\([^\t]*\)\t.*|+++ b/\1|' -e '/^diff -urN/d'
} > "$OUT" || true
echo "wrote $OUT ($(grep -c '^+++ ' "$OUT") files)"
