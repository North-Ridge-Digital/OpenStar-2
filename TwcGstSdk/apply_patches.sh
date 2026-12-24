#!/bin/sh
# apply_patches.sh -- apply the reconstructed 3D Crew patches to extracted upstream trees.
# usage: apply_patches.sh <gst-plugins-bad-1.0.7 tree> [<gst-libav-1.0.7 tree>]
#   gst-plugins-bad: patches/0001 (mpegtsdemux DPI), 0002 (h264 CC header), 0003 (videoparsersbad hook)
#   gst-libav (optional): patches/0004 (mpeg12enc CC placeholder, MPV_encode_picture print/throttle)
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
BAD=${1:?usage: apply_patches.sh <gst-plugins-bad-1.0.7 tree> [<gst-libav-1.0.7 tree>]}
for p in 0001-mpegtsdemux-3dcrew.patch 0002-codecparsers-h264-cc-header.patch 0003-videoparsersbad-3dcrew.patch; do
  patch -p1 -d "$BAD" < "$HERE/patches/$p"
done
if [ -n "${2:-}" ]; then
  patch -p1 -d "$2" < "$HERE/patches/0004-libgstlibav-3dcrew.patch"
fi
