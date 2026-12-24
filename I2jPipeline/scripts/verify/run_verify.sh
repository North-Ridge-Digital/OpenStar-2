#!/bin/sh
# run_verify.sh -- build both configurations in WSL, link, disassemble, and
# write the objdump listings next to the original's for compare_build.py.
# usage (Git Bash):
#   MSYS_NO_PATHCONV=1 wsl.exe -d trivalent -- sh /mnt/g/OS2/I2jPipeline/scripts/verify/run_verify.sh <tag> [build...]
# builds: hd jr (default) and/or jr615 (6.15.1; needs orig-jr615.exe in the verify dir)
# Output: /mnt/g/OS2-stage/scratch/i2j/verify/{new,orig}-{hd,jr}.{exe,dis}, link-<b>.log
set -e
TAG=${1:-V}; [ $# -gt 0 ] && shift; BUILDS=${*:-hd jr}
SRC=$(cd "$(dirname "$0")/../.." && pwd)
SDK=${I2J_SDK:-$HOME/i2j/sdk}
V=/mnt/g/OS2-stage/scratch/i2j/verify
mkdir -p "$V"
for B in $BUILDS; do
  sh "$SRC/scripts/build/wsl_gate.sh" "$TAG" "$B"
  O=$HOME/i2j/obj-$TAG-$B
  sh "$SRC/scripts/build/link.sh" "$O" "$SDK" "$B" "$O/I2JPipeline.exe" > "$V/link-$B.log" 2>&1 || {
    echo "link $B failed: $(grep -c 'undefined reference' "$V/link-$B.log") undefined references"; continue; }
  cp "$O/I2JPipeline.exe" "$V/new-$B.exe"
  i686-w64-mingw32-objdump -d --no-show-raw-insn "$V/new-$B.exe" > "$V/new-$B.dis"
  echo "linked $B: $(stat -c %s "$V/new-$B.exe") bytes"
done
[ -s "$V/orig-hd.dis" ] || i686-w64-mingw32-objdump -d --no-show-raw-insn \
  "/mnt/g/i2cards/intellistar2hd/Program Files/TWC/I2JrPipeline/I2JPipeline.exe" > "$V/orig-hd.dis"
[ -s "$V/orig-jr.dis" ] || i686-w64-mingw32-objdump -d --no-show-raw-insn "$V/orig-jr.exe" > "$V/orig-jr.dis"
[ -s "$V/orig-jr615.exe" ] && { [ -s "$V/orig-jr615.dis" ] || i686-w64-mingw32-objdump -d --no-show-raw-insn "$V/orig-jr615.exe" > "$V/orig-jr615.dis"; }
exit 0
