#!/bin/bash
# usage: build_tix.sh <third_party_root>
# Tix 8.4.3 has no working MinGW/Tk 8.6 configure path (its configure treats the Windows Tk as unix/X11), so this
# is a direct MinGW translation of win/makefile.vc: same object list, same defines, same include path.
# -O2 miscompiles (or exposes undefined behaviour in) the XPM image code: ImgXpmConfigureInstance loops forever when a tixHList item with an
# XPM image is added. -O0 and -O1 are fine, -O1 is the default. TIX_CFLAGS overrides (diagnostic build: "-O0 -g -Wall -Wpointer-to-int-cast").
R="$(cygpath -m "$1")"
S="$R/src-tix/Tix8.4.3"
TCLSRC="$R/src-tcl/tcl8.6.18"; TKSRC="$R/src-tk/tk8.6.18"
B="$R/build-tix-win"
# Vizrt's Tix 8.0.3 / tix4180.dll draws the Artist UI's HList / Scene Tree differently from stock Tix 8.4.3
# (tixHList.vizrt.patch: raised boxes for the elements, branch position clamped to half the indent, the item geometry inside
# the box). Applied to the extracted stock source (idempotent; the marker is the first added comment). docs/ARTIST_TCL_HOST.md.
HERE="$(cd "$(dirname "$0")" && pwd)"
if ! grep -q "Vizrt's Tix 4.1.8" "$S/generic/tixHList.c"; then
    patch -p1 -d "$S" < "$HERE/tixHList.vizrt.patch" || { echo "FAILED to apply tixHList.vizrt.patch"; exit 1; }
    echo "applied tixHList.vizrt.patch"
fi
mkdir -p "$B/obj"
cd "$B" || exit 1
GEN="tixClass tixCmds tixCompat tixDiImg tixDiITxt tixDiStyle tixDItem tixDiText tixDiWin tixError tixForm tixFormMisc tixGeometry tixGrid tixGrData tixGrRC tixGrFmt tixGrSel tixGrUtl tixHLCol tixHLHdr tixHLInd tixHList tixImgCmp tixImgXpm tixInit tixList tixMethod tixNBFrame tixOption tixSmpLs tixScroll tixTList tixUtils tixWidget"
WIN="tixWCmpt tixWinDraw tixWinXpm tixWinWm"
# -std=gnu89: Tix 8.4.3 is K&R C (implicit int); GCC 14+ defaults to gnu23, which refuses it
CF="${TIX_CFLAGS:--O1 -std=gnu89 -w} -pipe -D__WIN32__ -DUSE_TCL_STUBS=1 -DUSE_TK_STUBS=1 -DBUILD_tix -DTCL_THREADS=1 -DSTDC_HEADERS=1 -DPACKAGE_NAME=\"Tix\" -DPACKAGE_VERSION=\"8.4.3\" -I$S/win -I$S/generic -I$TKSRC/generic -I$TKSRC/win -I$TKSRC/xlib -I$TCLSRC/generic -I$TCLSRC/win"
OBJS=""
for f in $GEN; do gcc $CF -c "$S/generic/$f.c" -o "obj/$f.o" || { echo "FAILED $f"; exit 1; }; OBJS="$OBJS obj/$f.o"; done
for f in $WIN; do gcc $CF -c "$S/win/$f.c" -o "obj/$f.o" || { echo "FAILED $f"; exit 1; }; OBJS="$OBJS obj/$f.o"; done
gcc -shared -o tix843.dll $OBJS "$R/build-tk/libtkstub86.a" "$R/build-tcl/libtclstub86.a" -lgdi32 -lcomdlg32 -luser32 -ladvapi32 -static-libgcc || { echo LINK FAILED; exit 1; }
echo built tix843.dll
# install: dll + pkgIndex + library into <prefix>/lib/Tix8.4.3
D="$R/prefix/lib/Tix8.4.3"
mkdir -p "$D"
cp tix843.dll "$D/"
cp "$S"/library/*.tcl "$D/"
cp -r "$S/library/bitmaps" "$S/library/pref" "$D/"
"$R/prefix/bin/tclsh86.exe" "$S/win/make_pkgIndex.tcl" "$D/pkgIndex.tcl" tix843.dll 8.4.3
echo installed "$D"
