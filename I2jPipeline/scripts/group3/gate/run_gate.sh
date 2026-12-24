#!/bin/sh
# GROUP 3 syntax gate (gcc -fsyntax-only, Strawberry MinGW-W64 gcc 13.2.0).
#   Pass A: src/<f>.c  -- -DTWCG3_SHARED_TYPES (full DWARF type dump).
#   Pass B: <f>.h      -- standalone header self-check (narrow dump).
# GROUP 3's headers are staged into gate/hdrs/ so their quoted includes are
# resolved in isolation (include/ is shared with other refinement groups).
GCC=/c/Strawberry/c/bin/gcc.exe
HERE="$(cd "$(dirname "$0")" && pwd)"
SHIM="$HERE/shim"
HDRS="$HERE/hdrs"
ROOT=/g/I2jPipeline
FILES="I2jRpcSvr TwcA52b TwcAudioMixer TwcCirrusMon TwcEmAudioMgr TwcFrameMux TwcGstUtil TwcLog TwcNullOutMgr TwcPrcPlayer TwcTsCcChecker TwcTsSrc TwcVideoMixerBlend pesparse tsmuxstream"
mkdir -p "$HDRS"
for m in $FILES; do cp -f "$ROOT/include/$m.h" "$HDRS/$m.h" 2>/dev/null; done
fail=0
for m in $FILES; do
  out=$($GCC -fsyntax-only -w -DTWCG3_SHARED_TYPES -I "$SHIM" -I "$HDRS" "$ROOT/src/$m.c" 2>&1)
  n=$(echo "$out" | grep -c 'error:')
  if [ -z "$out" ] || [ "$n" = "0" ]; then echo "PASS-A $m: CLEAN"; else echo "PASS-A $m: $n errors"; echo "$out" | grep 'error:' | sort -u | head -6; fail=1; fi
done
for m in $FILES; do
  out=$($GCC -fsyntax-only -w -x c -I "$SHIM" -I "$HDRS" "$HDRS/$m.h" 2>&1)
  n=$(echo "$out" | grep -c 'error:')
  if [ -z "$out" ] || [ "$n" = "0" ]; then echo "PASS-B $m.h: CLEAN"; else echo "PASS-B $m.h: $n errors"; echo "$out" | grep 'error:' | sort -u | head -6; fail=1; fi
done
exit $fail
