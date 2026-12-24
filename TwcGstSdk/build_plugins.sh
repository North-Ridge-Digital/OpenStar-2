#!/bin/sh
# build_plugins.sh -- build the reconstructed libgstmpegtsdemux.dll and
# libgstvideoparsersbad.dll from a patched gst-plugins-bad-1.0.7 tree.
#
# usage (WSL, after apply_patches.sh):
#   build_plugins.sh <gst-plugins-bad-1.0.7 tree> <out-dir> [sdk-dir] [stock-TwcGstSdk-bin]
# Defaults: sdk-dir=$HOME/i2j/sdk (headers from glib 2.32.0 / GStreamer 1.0.7 +
# import libs from the unit's TwcGstSdk DLL .def files), stock bin = the sandbox stock
# stage's TwcGstSdk/bin.  The unit's stock libgstcodecparsers-1.0-0.dll, libgstpbutils-1.0-0.dll
# and libgsttag-1.0-0.dll are linked through import libs from their shipped .def files;
# the codecparsers header patch (0002) matches that DLL's closed-captioning SEI ABI.
set -e
SRC=${1:?usage: build_plugins.sh <gst-plugins-bad-1.0.7 tree> <out-dir> [sdk-dir] [stock-bin]}
OUT=${2:?usage: build_plugins.sh <gst-plugins-bad-1.0.7 tree> <out-dir> [sdk-dir] [stock-bin]}
SDK=${3:-$HOME/i2j/sdk}
STOCKBIN=${4:-"/mnt/g/OS2-stage/integ/stock/C/Program Files (x86)/TWC/TwcGstSdk/bin"}
CC=${CC:-i686-w64-mingw32-gcc}
DLLTOOL=${DLLTOOL:-i686-w64-mingw32-dlltool}
mkdir -p "$OUT/lib" "$OUT/obj/mpegtsdemux" "$OUT/obj/videoparsersbad"
for pair in "libgstcodecparsers-1.0-0:libgstcodecparsers-1.0" "libgstpbutils-1.0-0:libgstpbutils-1.0" "libgsttag-1.0-0:libgsttag-1.0" "libintl-8:libintl-8"; do
  dll=${pair%%:*}; lib=${pair##*:}
  [ -f "$OUT/lib/$lib.dll.a" ] || (cd "$OUT/lib" && $DLLTOOL -d "$STOCKBIN/$dll.def" -D "$dll.dll" -l "$lib.dll.a")
done
INC="-I$SRC/gst/mpegtsdemux -I$SRC/gst-libs -I$SRC/gst/videoparsers -I$SDK/include/gstreamer-1.0 -I$SDK/include/glib-2.0 -I$SDK/lib/glib-2.0/include"
DEFS='-DVERSION="1.0.7" -DPACKAGE="gst-plugins-bad-1.0.7" -DGST_PACKAGE_NAME="GStreamer-bad" -DGST_PACKAGE_ORIGIN="TWC" -DGETTEXT_PACKAGE="gst-plugins-bad-1.0"'
CFLAGS="-O2 -g -fms-extensions -fno-strict-aliasing -Wno-unused -Wno-pointer-sign"
rm -f "$OUT/obj/mpegtsdemux"/*.o
for f in gsttsdemux gstmpegdesc mpegtsbase mpegtspacketizer mpegtsparse tsdemux pesparse; do
  $CC $CFLAGS $DEFS $INC -c "$SRC/gst/mpegtsdemux/$f.c" -o "$OUT/obj/mpegtsdemux/$f.o"
done
$CC -shared -o "$OUT/libgstmpegtsdemux.dll" "$OUT/obj/mpegtsdemux"/*.o \
  -L"$OUT/lib" -L"$SDK/lib" -lgstbase-1.0 -lgstreamer-1.0 -lgobject-2.0 -lglib-2.0 -lintl-8 -lgsttag-1.0 \
  -Wl,--enable-stdcall-fixup -static-libgcc
VFLAGS="$CFLAGS $DEFS -DGST_USE_UNSTABLE_API"
for m in video_format frame_rate aspect_ratio signal_range colour_spec; do
  case $m in
    video_format) VFLAGS="$VFLAGS -Dschro_video_format_set_std_video_format=gst_videoparsers_schro_video_format_set_std_video_format";;
    frame_rate) VFLAGS="$VFLAGS -Dschro_video_format_set_std_frame_rate=gst_videoparsers_schro_video_format_set_std_frame_rate";;
    aspect_ratio) VFLAGS="$VFLAGS -Dschro_video_format_set_std_aspect_ratio=gst_videoparsers_schro_video_format_set_std_aspect_ratio";;
    signal_range) VFLAGS="$VFLAGS -Dschro_video_format_set_std_signal_range=gst_videoparsers_schro_video_format_set_std_signal_range";;
    colour_spec) VFLAGS="$VFLAGS -Dschro_video_format_set_std_colour_spec=gst_videoparsers_schro_video_format_set_std_colour_spec";;
  esac
done
rm -f "$OUT/obj/videoparsersbad"/*.o
for f in plugin h263parse gsth263parse gstdiracparse dirac_parse gsth264parse gstmpegvideoparse gstmpeg4videoparse; do
  $CC $VFLAGS $INC -c "$SRC/gst/videoparsers/$f.c" -o "$OUT/obj/videoparsersbad/$f.o"
done
$CC -shared -o "$OUT/libgstvideoparsersbad.dll" "$OUT/obj/videoparsersbad"/*.o \
  -L"$OUT/lib" -L"$SDK/lib" -lgstcodecparsers-1.0 -lgstpbutils-1.0 -lgstvideo-1.0 -lgstbase-1.0 -lgstreamer-1.0 -lgobject-2.0 -lglib-2.0 \
  -Wl,--enable-stdcall-fixup -static-libgcc
ls -l "$OUT/libgstmpegtsdemux.dll" "$OUT/libgstvideoparsersbad.dll"
