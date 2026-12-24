#!/bin/sh
# Build the three drivers and regenerate bus/VERIFY.md, encoder/VERIFY.md, ndis/VERIFY.md.
#
#   tools/verify.sh [bus|encoder|ndis ...]     (default: all three)
#
# Needs: VS 2022 Build Tools (MSBuild, MSVC x86), the WDK NuGet extraction
# (Tools/build/fetch-wdk.sh + microsoft.windows.wdk.x86, see README), IDA Pro 9.4, python 3 with
# pefile. Read-only inputs: the original .sys/.pdb under $ORIG. Scratch: $STAGE.
# Nothing is installed, loaded or started.
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd -W 2>/dev/null || pwd)
STAGE=${STAGE:-G:/OS2-stage/ida/tsii_hd_host}
ORIG=${ORIG:-"G:/i2cards/intellistar2hd/Program Files/TWC/tsiiDriverInstaller"}
IDA=${IDA:-"G:/Program Files/IDA Professional 9.4/idat.exe"}
MSBUILD=${MSBUILD:-$(ls -d /g/VisualStudio/2022/*/MSBuild/Current/Bin/MSBuild.exe 2>/dev/null | head -1)}
DRIVERS=${*:-"bus encoder ndis"}

[ -x "$HERE/out/tools/pdbinfo.exe" ] || cmd //c "$(cygpath -w "$HERE/tools/pdbinfo/build.cmd" 2>/dev/null || echo "$HERE/tools/pdbinfo/build.cmd")"
PDBINFO="$HERE/out/tools/pdbinfo.exe"

for d in $DRIVERS; do
    case $d in
        bus) disp=TsiiBusEvtIoDeviceControl ;;
        encoder) disp=TsiiEncoderEvtIoDeviceControl ;;
        ndis) disp=MPQueryInformation ;;
        *) echo "unknown driver $d"; exit 2 ;;
    esac
    "$MSBUILD" "$HERE/$d/tsii_$d.vcxproj" -p:Configuration=Release -p:Platform=Win32 -v:m -nologo
    S="$STAGE/$d"
    mkdir -p "$S"
    # originals (copied once; the evidence tree is never written)
    [ -f "$S/tsii_$d.sys" ] || cp "$ORIG/tsii_$d.sys" "$ORIG/tsii_$d.pdb" "$S/"
    [ -f "$S/pdb_funcs.tsv" ] || "$PDBINFO" "$S/tsii_$d.pdb" funcs > "$S/pdb_funcs.tsv"
    [ -f "$S/pdb_types.txt" ] || "$PDBINFO" "$S/tsii_$d.pdb" types > "$S/pdb_types.txt"
    if [ ! -f "$S/orig_facts.json" ]; then
        rm -f "$S/orig_facts.i64"
        "$IDA" -A -T"Portable executable" -L"$S/orig_facts.log" -o"$S/orig_facts.i64" \
            -S"$HERE/tools/ida_facts.py $S/orig_facts.json $S/tsii_$d.pdb $disp" "$S/tsii_$d.sys"
    fi
    # rebuilt
    R="$S/rebuilt"
    mkdir -p "$R"
    cp "$HERE/out/tsii_$d/tsii_$d.sys" "$HERE/out/tsii_$d/tsii_$d.pdb" "$R/"
    "$PDBINFO" "$R/tsii_$d.pdb" funcs > "$S/rebuilt_funcs.tsv"
    "$PDBINFO" "$R/tsii_$d.pdb" types > "$S/rebuilt_types.txt"
    rm -f "$R/rebuilt_facts.i64" "$S/rebuilt_facts.json"
    "$IDA" -A -T"Portable executable" -L"$S/rebuilt_facts.log" -o"$R/rebuilt_facts.i64" \
        -S"$HERE/tools/ida_facts.py $S/rebuilt_facts.json $R/tsii_$d.pdb $disp" "$R/tsii_$d.sys"
    python "$HERE/tools/verify.py" "$d" "$STAGE"
done
