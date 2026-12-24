#!/bin/bash
# fetch_upstream.sh <dest dir> -- download the upstream GStreamer 1.0.7 sources the three 3D Crew-patched
# plugins are built from, verify each tarball against the checksum file published next to it, unpack.
# The upstream trees are NOT kept in this repo (see fetched.tsv for URL + hash of what was used).
# One-off toolkit download; never run during a sandboxed stack run.
set -euo pipefail
D=${1:?dest dir}; mkdir -p "$D"; cd "$D"
BASE=https://gstreamer.freedesktop.org/src
for spec in gst-plugins-bad/gst-plugins-bad-1.0.7 gst-libav/gst-libav-1.0.7; do
  n=$(basename $spec)
  tb=""
  for ext in tar.xz tar.bz2; do
    if curl -fsS -o "$n.$ext" "$BASE/$spec.$ext"; then tb="$n.$ext"; break; fi
  done
  [ -n "$tb" ] || { echo "no tarball for $n" >&2; exit 1; }
  ok=""
  for sumext in sha256sum md5sum md5; do
    if curl -fsS -o "$tb.$sumext" "$BASE/$(dirname $spec)/$tb.$sumext"; then
      want=$(awk '{print $1}' "$tb.$sumext")
      case $sumext in sha256sum) have=$(sha256sum "$tb" | awk '{print $1}');; *) have=$(md5sum "$tb" | awk '{print $1}');; esac
      [ "$want" = "$have" ] || { echo "CHECKSUM MISMATCH $tb ($sumext) want $want have $have" >&2; exit 1; }
      ok="$sumext $have"; break
    fi
  done
  [ -n "$ok" ] || { echo "no published checksum for $tb" >&2; exit 1; }
  printf '%s\t%s\t%s\t%s\n' "$n" "$BASE/$(dirname $spec)/$tb" "$ok" "$(sha256sum "$tb" | awk '{print $1}')" >> fetched.tsv
  rm -rf "$n"; tar -xf "$tb"
  echo "ok $tb ($ok)"
done
