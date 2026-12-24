#!/bin/sh
# Build the driver and regenerate VERIFY.md (function-level comparison with the original).
# Needs: VS 2022 Build Tools (MSBuild), the WDK packages from Tools/build/fetch-wdk.sh,
# IDA Pro 9.4, python 3, and the annotated original database
#   $STAGE/named/tsii_bus_named.i64   (tools/ida_annotate_wdf.py on the base IDA database)
# Scratch goes to $STAGE/verify (default G:/OS2-stage/ida/tsii_bus).
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd -W 2>/dev/null || pwd)
STAGE=${STAGE:-G:/OS2-stage/ida/tsii_bus}
IDA=${IDA:-"G:/Program Files/IDA Professional 9.4/idat.exe"}
MSBUILD=${MSBUILD:-$(ls -d /g/VisualStudio/2022/*/MSBuild/Current/Bin/MSBuild.exe 2>/dev/null | head -1)}
"$MSBUILD" "$HERE/tsii_bus.vcxproj" -p:Configuration=Release -p:Platform=x64 -v:m -nologo
V="$STAGE/verify"
mkdir -p "$V"
rm -f "$V"/orig.i64 "$V"/rebuilt.i64
cp "$STAGE/named/tsii_bus_named.i64" "$V/orig.i64"
cp "$HERE/out/x64/Release/tsii_bus.sys" "$HERE/out/x64/Release/tsii_bus.pdb" "$V/"
"$IDA" -A -L"$V/orig.log" -S"$HERE/tools/ida_callseq.py $V/orig_calls.json" "$V/orig.i64"
"$IDA" -A -L"$V/rebuilt.log" -T"Portable executable" -o"$V/rebuilt.i64" \
    -S"$HERE/tools/ida_callseq.py $V/rebuilt_calls.json $V/tsii_bus.pdb" "$V/tsii_bus.sys"
python "$HERE/tools/verify_wdf.py" "$V/orig_calls.json" "$V/rebuilt_calls.json" "$HERE/VERIFY.md"
python "$HERE/tools/verify_imports.py" "$HERE/out/x64/Release/tsii_bus.sys" >> "$HERE/VERIFY.md"
echo "verify.sh: wrote $HERE/VERIFY.md"
