#!/bin/sh
# Behavioral comparison of the original and the rebuilt tsii_driver_upgrader.exe, without touching
# the machine's drivers (devcon is never reached):
#   1. both run with no argument: identical stdout, both fail with "Error: Expected version argument";
#   2. check.ps1 loads each exe and calls getDriverInfo / doregex on a synthetic
#      `devcon drivernodes` output: identical results.
# Usage (Git Bash): tests/upgrader/compare.sh   (after dotnet build -c Release of src/tsii_driver_upgrader)
set -e
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
work=${WORK:-/g/OS2-stage/tsii-upgrader-run}
orig="/e/Program Files (x86)/TWC/tsiiDriverInstaller/tsii_driver_upgrader.exe"
new="$repo/src/tsii_driver_upgrader/bin/Release/net40/tsii_driver_upgrader.exe"
fscore="$repo/../ThirdParty/lib/FSharp.Core.dll"
for v in orig rebuilt; do
  mkdir -p "$work/$v"; cp "$fscore" "$work/$v/"
  if [ $v = orig ]; then cp "$orig" "$work/$v/"; else cp "$new" "$work/$v/"; fi
  (cd "$work/$v" && ./tsii_driver_upgrader.exe > out.txt 2> err.txt || true)
  head -2 "$work/$v/err.txt" | tail -1 > "$work/$v/err1.txt"
  powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(cygpath -w "$here/check.ps1")" "$(cygpath -w "$work/$v")" > "$work/$v/check.txt" 2>&1
done
cmp "$work/orig/out.txt" "$work/rebuilt/out.txt" && cmp "$work/orig/err1.txt" "$work/rebuilt/err1.txt" \
  && cmp "$work/orig/check.txt" "$work/rebuilt/check.txt" && echo "identical (no-arg run and getDriverInfo/doregex)"
