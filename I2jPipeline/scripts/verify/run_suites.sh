#!/bin/bash
# run_suites.sh -- run the card-free runtime comparison for both builds, one
# after the other (never in parallel: the live cases share telnet port 6789).
# usage (Git Bash): run_suites.sh <verify dir> <out dir> [hd] [jr] [jr615]
#   verify dir: orig-jr.exe, orig-jr615.exe, new-hd.exe, new-jr.exe,
#               new-jr615.exe, hiddesk.exe, udp/in-sd.ts
#   out dir:    rt-<b>/ work dirs and rt-<b>.txt results
# Default: all three builds (jr615 only if orig-jr615.exe is there).
# The HD original is read in place (read-only); PATH gets each install's DLLs
# (jr615: the 6.15.1 install on I:, whose wrapper DLLs differ).
V=$1; O=$2; shift 2
[ $# -gt 0 ] || { set -- hd jr; [ -s "$V/orig-jr615.exe" ] && set -- hd jr jr615; }
HERE=$(cd "$(dirname "$0")" && pwd)
export HIDDESK=${HIDDESK:-$V/hiddesk.exe}
export VDIR=$V   # udpin input files (udp/in-sd.ts)
HD_DIR="/g/i2cards/intellistar2hd/Program Files/TWC"
JR_DIR="/e/Program Files (x86)/TWC"
JR615_DIR="/i/Program Files (x86)/TWC"
mkdir -p "$O"
for b in "$@"; do
  rm -rf "$O/rt-$b"
  if [ "$b" = hd ]; then
    ( export PATH="$HD_DIR/I2JrPipeline:$HD_DIR/TwcGstSdk/bin:$PATH"
      bash "$HERE/run_cli_tests.sh" "$HD_DIR/I2JrPipeline/I2JPipeline.exe" "$V/new-hd.exe" "$O/rt-hd" ) > "$O/rt-hd.txt" 2>/dev/null
  elif [ "$b" = jr615 ]; then
    ( export PATH="$JR615_DIR/I2JrPipeline:$JR615_DIR/TwcGstSdk/bin:$PATH"
      bash "$HERE/run_cli_tests.sh" "$V/orig-jr615.exe" "$V/new-jr615.exe" "$O/rt-jr615" ) > "$O/rt-jr615.txt" 2>/dev/null
  else
    ( export PATH="$JR_DIR/I2JrPipeline:$JR_DIR/TwcGstSdk/bin:$PATH"
      bash "$HERE/run_cli_tests.sh" "$V/orig-jr.exe" "$V/new-jr.exe" "$O/rt-jr" ) > "$O/rt-jr.txt" 2>/dev/null
  fi
  tail -1 "$O/rt-$b.txt"
done
# leave nothing running: stop only the test copies under the out dir (never
# an I2JPipeline.exe the user started elsewhere)
OW=$(cd "$O" && pwd -W | tr '/' '\\')
powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name='I2JPipeline.exe'\" | Where-Object { \$_.ExecutablePath -like '$OW\\*' } | ForEach-Object { Stop-Process -Id \$_.ProcessId -Force }" >/dev/null 2>&1
exit 0
