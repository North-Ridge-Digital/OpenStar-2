#!/bin/sh
# make_sdk.sh -- assemble the 2013/2015-vintage build SDK for I2JPipeline.exe
#
# The original was compiled against C:/MinGW/include/{glib-2.0,gstreamer-1.0}
# (DWARF decl_file paths, include_raw/hd/) and linked against TwcGstSdk\bin:
#   libglib-2.0-0.dll   FileVersion 2.32.0.0
#   libgstreamer-1.0-0.dll  "GStreamer 1.0.7" (gst-launch-1.0 --version)
# so the headers come from the upstream release tarballs of exactly those
# versions, and the import libraries are generated from the .def files that
# ship next to the DLLs in TwcGstSdk\bin (same export set as the original).
#
# usage: make_sdk.sh <tarball dir> <TwcGstSdk\bin dir> <out sdk dir>
#   tarballs: glib-2.32.0.tar.xz gstreamer-1.0.7.tar.xz gst-plugins-base-1.0.7.tar.xz
# Needs: tar/xz, i686-w64-mingw32-dlltool.  Run in WSL/Linux.
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
TB=$1; SDKBIN=$2; OUT=$3
DLLTOOL=${DLLTOOL:-i686-w64-mingw32-dlltool}
[ -n "$OUT" ] || { echo "usage: $0 <tarballs> <TwcGstSdk/bin> <out>"; exit 2; }
W=$OUT/_work; rm -rf "$OUT"; mkdir -p "$W" "$OUT/include" "$OUT/lib"
for t in glib-2.32.0 gstreamer-1.0.7 gst-plugins-base-1.0.7; do tar -C "$W" -xf "$TB/$t.tar.xz"; done

# --- GLib 2.32.0 (installed layout: include/glib-2.0, lib/glib-2.0/include)
G=$W/glib-2.32.0; GI=$OUT/include/glib-2.0
mkdir -p "$GI/glib/deprecated" "$GI/gobject" "$OUT/lib/glib-2.0/include"
cp "$G/glib/glib.h" "$G/glib/glib-unix.h" "$GI/"
cp "$G/glib/glib-object.h" "$GI/"
for h in "$G"/glib/*.h; do case $(basename $h) in glib.h|glib-unix.h|*private*|gconstructor.h|glibintl.h|gwakeup.h|gthreadprivate.h|gtestutils*.h.in) ;; glib-object.h) ;; *) cp "$h" "$GI/glib/";; esac; done
cp "$G"/glib/deprecated/*.h "$GI/glib/deprecated/"
for h in "$G"/gobject/*.h; do case $(basename $h) in glib-object.h|*private*|gobject_trace.h|gatomicarray.h) ;; *) cp "$h" "$GI/gobject/";; esac; done
# glibconfig.h: the release ships the Win32 one pre-generated (MinGW branches
# are the "#ifndef _MSC_VER" ones; 32-bit branch selected by the compiler).
cp "$G/glib/glibconfig.h.win32" "$OUT/lib/glib-2.0/include/glibconfig.h"
# The original calls g_atomic_pointer_get / g_atomic_int_inc /
# g_atomic_int_add / g_atomic_int_compare_and_exchange in libglib (its import
# table), so in its glibconfig.h G_ATOMIC_LOCK_FREE was not defined and
# gatomic.h used the function forms, not the __sync builtins.
sed -i 's|^#define G_ATOMIC_LOCK_FREE$|/* #undef G_ATOMIC_LOCK_FREE  (see make_sdk.sh) */|' "$OUT/lib/glib-2.0/include/glibconfig.h"

# --- GStreamer 1.0.7 core + base/controller/net libs
S=$W/gstreamer-1.0.7; SI=$OUT/include/gstreamer-1.0/gst
mkdir -p "$SI/base" "$SI/controller" "$SI/net"
for h in "$S"/gst/*.h; do case $(basename $h) in *private*|gst_private.h|glib-compat-private.h|gstconfig.h|gstversion.h|gstenumtypes.h|gettext.h|gst-i18n-*.h|gstregistrychunks.h|gstpluginloader.h|gstquark.h|gstpoll.h|gstdatetime.h.in) ;; *) cp "$h" "$SI/";; esac; done
cp "$S"/gst/gstdatetime.h "$S"/gst/gstpoll.h "$SI/" 2>/dev/null || true
# generated headers: the release ships them pre-generated in win32/common
cp "$S"/win32/common/gstversion.h "$S"/win32/common/gstenumtypes.h "$SI/"
# win32/common/gstconfig.h is a stale 0.10 copy (pulls libxml): configure
# gst/gstconfig.h.in the way ./configure does for i686 MinGW with defaults
# (debug system on -- the exe imports _gst_debug_min --, parse/trace/registry/
# plugin on, no printf extension, unaligned access allowed on x86).
sed -e 's|@GST_DISABLE_GST_DEBUG_DEFINE@|#undef GST_DISABLE_GST_DEBUG|' \
    -e 's|@GST_DISABLE_PARSE_DEFINE@|#undef GST_DISABLE_PARSE|' \
    -e 's|@GST_DISABLE_TRACE_DEFINE@|#undef GST_DISABLE_TRACE|' \
    -e 's|@GST_DISABLE_ALLOC_TRACE_DEFINE@|#undef GST_DISABLE_ALLOC_TRACE|' \
    -e 's|@GST_DISABLE_REGISTRY_DEFINE@|#undef GST_DISABLE_REGISTRY|' \
    -e 's|@GST_DISABLE_PLUGIN_DEFINE@|#undef GST_DISABLE_PLUGIN|' \
    -e 's|@GST_PRINTF_EXTENSION_POINTER_FORMAT_DEFINE@|#define GST_PTR_FORMAT "p"|' \
    -e 's|@GST_PRINTF_EXTENSION_SEGMENT_FORMAT_DEFINE@|#define GST_SEGMENT_FORMAT "p"|' \
    -e 's|@GST_USING_PRINTF_EXTENSION_DEFINE@|#undef GST_USING_PRINTF_EXTENSION|' \
    -e 's|@GST_HAVE_UNALIGNED_ACCESS_DEFINE@|#define GST_HAVE_UNALIGNED_ACCESS 1|' \
    "$S"/gst/gstconfig.h.in > "$SI/gstconfig.h"
if grep -n "@[A-Z_]*@" "$SI/gstconfig.h"; then exit 1; fi
cp "$S"/libs/gst/base/*.h "$SI/base/"
cp "$S"/libs/gst/controller/*.h "$SI/controller/"
cp "$S"/libs/gst/net/*.h "$SI/net/"

# --- gst-plugins-base 1.0.7: video, audio (+tag/pbutils used by audio/video headers)
B=$W/gst-plugins-base-1.0.7
for d in video audio tag pbutils app; do mkdir -p "$SI/$d"; cp "$B"/gst-libs/gst/$d/*.h "$SI/$d/"; done
cp "$B"/win32/common/video-enumtypes.h "$SI/video/"
cp "$B"/win32/common/audio-enumtypes.h "$SI/audio/"
cp "$B"/win32/common/pbutils-enumtypes.h "$SI/pbutils/"
# tag-enumtypes etc are not used by the TWC sources

# --- import libraries from the shipped .def files (exact export sets)
# (dlltool writes its temporaries to the cwd: keep that on the native fs)
cd "$W"
for d in libglib-2.0-0 libgobject-2.0-0 libgstreamer-1.0-0 libgstbase-1.0-0 libgstvideo-1.0-0 libgstaudio-1.0-0; do
  n=$(echo $d | sed -e 's/^lib//' -e 's/-0$//')
  cp "$SDKBIN/$d.def" "$W/"
  $DLLTOOL -d "$W/$d.def" -D $d.dll -l "$OUT/lib/lib$n.dll.a"
done
# vendor wrapper DLLs: export lists reconstructed in wrappers/*/*.def
for v in TwcDolbyDecoderApi TwcDolbyEncoderApi TwcNielsenApi TwcMSDKApi; do
  $DLLTOOL -d "$REPO/wrappers/$v/$v.def" -D $v.dll -l "$OUT/lib/lib$v.dll.a"
done
rm -rf "$W"
echo "SDK in $OUT"
