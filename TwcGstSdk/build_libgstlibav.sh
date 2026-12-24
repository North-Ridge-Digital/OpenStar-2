#!/bin/bash
# build_libgstlibav.sh -- build libgstlibav.dll (GStreamer 1.0.7 libav plugin) with the
# reconstructed 3D Crew patch (patches/0004-libgstlibav-3dcrew.patch) for Win32 i686.
#
# usage (WSL trivalent, after apply_patches.sh <gst-plugins-bad tree> <gst-libav tree>):
#   build_libgstlibav.sh <gst-libav-1.0.7 tree> <out-dir> [sdk-dir] [stock-TwcGstSdk-bin]
# Defaults: sdk-dir=$HOME/i2j/sdk (glib 2.32.0 + GStreamer 1.0.7 headers and import libs),
# stock bin = the sandbox stock stage's TwcGstSdk/bin.
#
# The gst-libav-1.0.7 tarball carries its own Libav snapshot (gst-libs/ext/libav,
# libavcodec 53.35 / version 0.8.6); no external FFmpeg is fetched.  The patch adds the
# 68-byte TWC closed-caption user-data placeholder in the MPEG-1/2 encoder and the
# TWC_ENC_PRINT / TWC_ENC_THROTTLE encoder diagnostics.
#
# Cross-build notes (new GCC 14 + binutils vs the original MinGW GCC 4.7):
#  * libavcodec/x86/mathops.h used the "ic" immediate-or-%cl asm constraint for a
#    negative shift count; current GAS rejects `shrl $-2`, so the two NEG_SSR32/NEG_USR32
#    constraints are changed to "c" (same result for every shift count).
#  * GCC 14 turns incompatible-pointer-types, return-mismatch etc. into errors; the
#    libav config.mak CFLAGS get -Wno-error=... for those (the original GCC 4.7 only
#    warned).  -Werror= flags emitted by libav's configure are dropped.
#  * gst-libav's configure selects the bundled ("local snapshot") libav and passes
#    --enable-static --enable-pic --disable-protocols --disable-network ...; we add
#    --arch=x86 --disable-yasm (no yasm in WSL) and --disable-orc (no liborc).
#  * the plugin is linked directly with -static-libgcc (libtool dropped it and kept
#    libgcc_s_dw2-1.dll; the stock plugin has no libgcc_s import).  The stock DLL's
#    other imports (zlib, bz2) are optional here: the cross SDK has no zlib/bz2
#    headers, so the build configures libav without them (not used by the TWC codecs).
#  * pkg-config files for the 1.0.7 SDK are generated in $OUT/pc (no host .pc needed);
#    import libs for libgstpbutils/libgsttag/libz/libbz2 come from the stock .def files.
set -e
SRC=${1:?usage: build_libgstlibav.sh <gst-libav-1.0.7 tree> <out-dir> [sdk-dir] [stock-bin]}
OUT=${2:?usage: build_libgstlibav.sh <gst-libav-1.0.7 tree> <out-dir> [sdk-dir] [stock-bin]}
SDK=${3:-$HOME/i2j/sdk}
STOCKBIN=${4:-"/mnt/g/OS2-stage/integ/stock/C/Program Files (x86)/TWC/TwcGstSdk/bin"}
CC=${CC:-i686-w64-mingw32-gcc}
DLLTOOL=${DLLTOOL:-i686-w64-mingw32-dlltool}
mkdir -p "$OUT/lib" "$OUT/pc"
PC="$OUT/pc"

# import libs from the stock DLL definitions (same DLL names the unit imports)
for pair in "libgstpbutils-1.0-0:gstpbutils-1.0" "libgsttag-1.0-0:gsttag-1.0" "libz-1:z-1" "libbz2-2:bz2-2"; do
  dll=${pair%%:*}; lib=${pair##*:}
  $DLLTOOL -d "$STOCKBIN/$dll.def" -D "$dll.dll" -l "$OUT/lib/lib$lib.dll.a"
done
cp -f "$OUT/lib/libz-1.dll.a" "$OUT/lib/libz.dll.a"
cp -f "$OUT/lib/libbz2-2.dll.a" "$OUT/lib/libbz2.dll.a"

# pkg-config files for the cross SDK (generated, not installed)
cat > "$PC/glib-2.0.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
glib_genmarshal=/bin/true
glib_mkenums=/bin/true
Name: GLib
Description: GLib
Version: 2.32.4
Libs: -L\${libdir} -lglib-2.0
Cflags: -I\${includedir}/glib-2.0 -I$SDK/lib/glib-2.0/include
EOF
for n in gobject-2.0 gthread-2.0 gmodule-no-export-2.0 gio-2.0; do
  libs=""
  [ "$n" = gobject-2.0 ] && libs=" -lglib-2.0 -lgobject-2.0"
  cat > "$PC/$n.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
Name: $n
Description: $n
Version: 2.32.4
Requires: glib-2.0
Libs:$libs
Cflags:
EOF
done
cat > "$PC/gstreamer-1.0.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
toolsdir=$OUT/bin
pluginsdir=$OUT/lib/gstreamer-1.0
Name: GStreamer
Description: GStreamer
Version: 1.0.7
Requires: glib-2.0 gobject-2.0
Libs: -L\${libdir} -lgstreamer-1.0
Cflags: -I\${includedir}/gstreamer-1.0
EOF
cat > "$PC/gstreamer-base-1.0.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
Name: GStreamer base
Description: GStreamer base
Version: 1.0.7
Requires: gstreamer-1.0
Libs: -L\${libdir} -lgstbase-1.0
Cflags: -I\${includedir}/gstreamer-1.0
EOF
cat > "$PC/gstreamer-plugins-base-1.0.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
pluginsdir=$OUT/lib/gstreamer-1.0
Name: GStreamer plugins base
Description: base
Version: 1.0.7
Requires: gstreamer-1.0 gstreamer-base-1.0
Libs: -L\${libdir} -L$OUT/lib -lgstaudio-1.0 -lgstvideo-1.0 -lgstpbutils-1.0 -lgsttag-1.0
Cflags: -I\${includedir}/gstreamer-1.0
EOF
for n in video audio pbutils tag; do
  cat > "$PC/gstreamer-$n-1.0.pc" <<EOF
prefix=$SDK
includedir=$SDK/include
libdir=$SDK/lib
Name: gst $n
Description: gst $n
Version: 1.0.7
Requires: gstreamer-1.0
Libs: -L\${libdir} -L$OUT/lib -lgst$n-1.0
Cflags: -I\${includedir}/gstreamer-1.0
EOF
done

# GCC 14 / current GAS compatibility in the 2013 libav snapshot
sed -i 's/: "ic" ((uint8_t)(-s))/: "c" ((uint8_t)(-s))/' \
  "$SRC/gst-libs/ext/libav/libavcodec/x86/mathops.h"

cd "$SRC"
PKG_CONFIG_LIBDIR="$PC" PKG_CONFIG_PATH= ./configure \
  --host=i686-w64-mingw32 --build=x86_64-linux-gnu --prefix="$OUT" \
  --disable-static --enable-shared --disable-orc --disable-gtk-doc --disable-docbook \
  --disable-valgrind --disable-fatal-warnings \
  --with-libav-extra-configure="--arch=x86 --disable-yasm" > "$OUT/configure.log" 2>&1

# relax new-GCC diagnostics in the bundled libav config.mak
MAK="$SRC/gst-libs/ext/libav/config.mak"
sed -i -E 's/ -Werror=[a-z-]+//g; s/^(CFLAGS=.*)$/\1 -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=declaration-after-statement -Wno-error=missing-prototypes -Wno-error=return-mismatch -Wno-error=implicit-int -Wno-error=enum-int-mismatch -Wno-error=array-bounds -Wno-error=stringop-overflow -Wno-error=maybe-uninitialized -Wno-error=discarded-qualifiers -Wno-error=pointer-to-int-cast -Wno-error=int-to-pointer-cast/' "$MAK"
make -C gst-libs/ext/libav -j"${JOBS:-2}" libavutil/libavutil.a libavcodec/libavcodec.a libavformat/libavformat.a libswscale/libswscale.a > "$OUT/libav-build.log" 2>&1

# compile plugin objects (the automake link step is bypassed; link directly below)
make -C ext/libav -j"${JOBS:-2}" libgstlibav_la-gstav.lo libgstlibav_la-gstavprotocol.lo \
  libgstlibav_la-gstavcodecmap.lo libgstlibav_la-gstavutils.lo libgstlibav_la-gstavenc.lo \
  libgstlibav_la-gstavvidenc.lo libgstlibav_la-gstavdec.lo libgstlibav_la-gstavviddec.lo \
  libgstlibav_la-gstavcfg.lo libgstlibav_la-gstavdemux.lo libgstlibav_la-gstavmux.lo \
  libgstlibav_la-gstavdeinterlace.lo > "$OUT/plugin-build.log" 2>&1

L="$SRC/ext/libav/.libs"
OBJS="libgstlibav_la-gstav.o libgstlibav_la-gstavprotocol.o libgstlibav_la-gstavcodecmap.o libgstlibav_la-gstavutils.o libgstlibav_la-gstavenc.o libgstlibav_la-gstavvidenc.o libgstlibav_la-gstavdec.o libgstlibav_la-gstavviddec.o libgstlibav_la-gstavcfg.o libgstlibav_la-gstavdemux.o libgstlibav_la-gstavmux.o libgstlibav_la-gstavdeinterlace.o"
# exports: only gst_plugin_desc (as the stock DLL)
cat > "$OUT/libgstlibav.def" <<'EOF'
LIBRARY "libgstlibav.dll"
EXPORTS
gst_plugin_desc DATA
EOF
$CC -shared "$OUT/libgstlibav.def" \
  $(for o in $OBJS; do printf '%s ' "$L/$o"; done) \
  "$SRC/gst-libs/ext/libav/libavformat/libavformat.a" \
  "$SRC/gst-libs/ext/libav/libavcodec/libavcodec.a" \
  "$SRC/gst-libs/ext/libav/libavutil/libavutil.a" \
  -L"$SDK/lib" -L"$OUT/lib" \
  -lgsttag-1.0 -lgstaudio-1.0 -lgstvideo-1.0 -lgstpbutils-1.0 -lgstbase-1.0 \
  -lgstreamer-1.0 -lgobject-2.0 -lglib-2.0 -lws2_32 -lz \
  -static-libgcc -Wl,--enable-auto-image-base \
  -Wl,--out-implib,"$OUT/libgstlibav.dll.a" -o "$OUT/libgstlibav.dll"
ls -l "$OUT/libgstlibav.dll"
