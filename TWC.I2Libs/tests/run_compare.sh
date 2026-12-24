#!/bin/sh
# Behavioural comparison of the original and the rebuilt TWC.I2Libs.dll (see VERIFY.md).
#   sh tests/run_compare.sh [I2LibsCompare options, e.g. --filter moon,dal]
# Builds TWC.I2Libs (x86 Release) and the harness, makes the DAL snapshot once
# (G:\OS2-stage\TWC.I2Libs-tests-745\dal-snapshot, from the unit's Data\DAL, read-only), then runs
# tests/I2LibsCompare. Scratch: G:\OS2-stage\TWC.I2Libs-tests-745 (orig.txt, rebuilt.txt, staged sides).
set -e
cd "$(dirname "$0")/.."
MSB=../Tools/build/msbuild.sh
bash $MSB src/TWC.I2Libs/TWC.I2Libs.csproj -p:Platform=x86
bash $MSB tests/I2LibsCompare/I2LibsCompare.csproj
# rebuilt siblings that the unit ships next to TWC.I2Libs but the TWC.I2Libs build does not produce
bash $MSB ../TWC.Msg/src/TWC.Msg/TWC.Msg.csproj
bash $MSB ../TWC.SE/src/TWC.SE.Build/TWC.SE.Build.csproj
bash $MSB ../TWC.SE/src/TWC.SE.StarBundle/TWC.SE.StarBundle.csproj
[ -f ../TWC.I2FSharpLib/src/TWC.I2FSharpLib/bin/Release/net40/TWC.I2FSharpLib.dll ] || bash $MSB ../TWC.I2FSharpLib/src/TWC.I2FSharpLib/TWC.I2FSharpLib.fsproj
[ -d /g/OS2-stage/TWC.I2Libs-tests-745/dal-snapshot ] || python -I tests/I2LibsCompare/stage_dal.py
tests/I2LibsCompare/bin/Release/net40/I2LibsCompare.exe compare "$@"
