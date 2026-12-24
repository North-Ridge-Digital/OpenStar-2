#!/usr/bin/env bash
# gate_tree.sh -- whole-tree syntax gate over <repo>/src/*.c
# (repo root = parent of this script's directory; GCC/M64 overridable by env)
#
# Pass 1 "REAL" : gcc -fsyntax-only against the REAL headers found on this
#                machine (MSYS2 mingw64 GLib/GStreamer dev packages) plus the
#                tree's own include/.
# Compiler: Strawberry MinGW-W64 gcc 13.2.0 (x86_64-w64-mingw32-ucrt).  The
# MSYS2 mingw64 gcc 15.1.0 driver starts but its cc1.exe cannot exec in this
# environment (silent loader failure, exit 127 even on a one-line file), so the
# Strawberry driver is used with the MSYS2 dev HEADERS on the include path.
# Pass 2 "SHIM" : pass 1 + syntax_stubs/ (vendor-SDK shims) + include/stubs/
#                (tsmux/ subdir shims), both appended AFTER the real dirs so
#                they can never shadow a real header that exists.
#
# Output: $OUT/results.tsv  (file, p1 exit, p1 errcount, p1 first-error,
#                            p2 exit, p2 errcount, p2 first-error)
#         $OUT/<file>.p1.log / .p2.log   full compiler output per file.

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC="$REPO/src"
OUT="${OUT:-$REPO/.ida/gate_logs}"
GCC="${GCC:-C:/Strawberry/c/bin/gcc.exe}"
M64="${M64:-C:/msys64/mingw64}"

mkdir -p "$OUT"
echo -e "file\tp1_exit\tp1_errs\tp1_first\tp2_exit\tp2_errs\tp2_first" > "$OUT/results.tsv"

COMMON="-fsyntax-only -fdiagnostics-color=never -fmax-errors=10 -mssse3 -msse4.1 \
  -I $REPO/include \
  -I $M64/include/glib-2.0 \
  -I $M64/lib/glib-2.0/include \
  -I $M64/include/gstreamer-1.0"
SHIM="-I $REPO/syntax_stubs -I $REPO/include/stubs"

for f in "$SRC"/*.c; do
  base=$(basename "$f" .c)
  "$GCC" $COMMON "$f" > "$OUT/$base.p1.log" 2>&1
  p1=$?
  p1_errs=$(grep -c "error:" "$OUT/$base.p1.log")
  p1_first=$(grep -m1 -E "fatal error:|error:" "$OUT/$base.p1.log" | tr -d '\t' | cut -c1-160)

  "$GCC" $COMMON $SHIM "$f" > "$OUT/$base.p2.log" 2>&1
  p2=$?
  p2_errs=$(grep -c "error:" "$OUT/$base.p2.log")
  p2_first=$(grep -m1 -E "fatal error:|error:" "$OUT/$base.p2.log" | tr -d '\t' | cut -c1-160)

  echo -e "$base.c\t$p1\t$p1_errs\t$p1_first\t$p2\t$p2_errs\t$p2_first" >> "$OUT/results.tsv"
  echo "[$base] p1=$p1($p1_errs) p2=$p2($p2_errs)"
done
echo "DONE -> $OUT/results.tsv"
