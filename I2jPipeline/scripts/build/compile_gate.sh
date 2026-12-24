#!/bin/sh
# compile_gate.sh -- compile every CU of one configuration separately with the
# fidelity toolchain (i686-w64-mingw32-gcc, GLib 2.32.0 / GStreamer 1.0.7 SDK
# from make_sdk.sh) and summarise errors per file.  Real compile (-c), not
# -fsyntax-only.  No stub directory is on the include path.
# usage: compile_gate.sh <repo copy> <sdk> <hd|jr> <objdir> [file.c ...]
REPO=$1; SDK=$2; B=$3; OBJ=$4; shift 4
export CC=${CC:-i686-w64-mingw32-gcc} REPO SDK B OBJ
. "$REPO/scripts/build/flags.sh"
export CFLAGS_ALL="$(i2j_cflags "$REPO" "$SDK" "$B")"
mkdir -p "$OBJ"
if [ $# -gt 0 ]; then LIST="$*"; else LIST=$(i2j_sources "$REPO" "$B"); fi
printf '%s\n' $LIST | xargs -P "$(nproc)" -I{} sh -c '
  f={}; n=$(basename "$f" .c)
  $CC $CFLAGS_ALL -c "$f" -o "$OBJ/$n.o" > "$OBJ/$n.log" 2>&1
  rc=$?
  e=$(grep -c "error:" "$OBJ/$n.log"); w=$(grep -c "warning:" "$OBJ/$n.log")
  printf "%s\t%s\t%s\t%s\t%s\n" "$n" "$rc" "$e" "$w" "$(grep -m1 "error:" "$OBJ/$n.log" | cut -c1-200)" > "$OBJ/$n.sum"'
cat "$OBJ"/*.sum | sort > "$OBJ/summary.tsv"
awk -F'\t' '{t++; if($2==0)ok++; e+=$3; w+=$4} END{printf "files %d ok %d errors %d warnings %d\n",t,ok,e,w}' "$OBJ/summary.tsv"
