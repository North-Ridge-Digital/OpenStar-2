#!/bin/sh
# wsl_gate.sh -- copy the repo to the WSL filesystem (builds over /mnt/g are
# slow) and run compile_gate.sh there.
# usage (from Windows Git Bash):
#   MSYS_NO_PATHCONV=1 wsl.exe -d trivalent -- sh /mnt/g/OS2/I2jPipeline/scripts/build/wsl_gate.sh <tag> <hd|jr> [CU ...]
# CU = basename without .c (default: all CUs of the configuration).
# SDK: $I2J_SDK or ~/i2j/sdk (scripts/build/make_sdk.sh).
# Logs: /mnt/g/OS2-stage/scratch/i2j/gate-<tag>-<build>/{<CU>.log,summary.tsv}
TAG=$1; B=$2; shift 2
SRC=$(cd "$(dirname "$0")/../.." && pwd)
SDK=${I2J_SDK:-$HOME/i2j/sdk}
T=$HOME/i2j/tree-$TAG; O=$HOME/i2j/obj-$TAG-$B
OUT=/mnt/g/OS2-stage/scratch/i2j/gate-$TAG-$B
rsync -a --delete --exclude /.git --exclude /.ida --exclude /decomp_raw --exclude /build \
  --exclude /decomp_native --exclude /include_raw "$SRC/" "$T/"
F=""; for x in "$@"; do F="$F $T/src/$x.c"; done
[ -z "$F" ] && rm -rf "$O"
sh "$T/scripts/build/compile_gate.sh" "$T" "$SDK" "$B" "$O" $F
mkdir -p "$OUT"; rm -f "$OUT"/*
cp "$O"/*.log "$O/summary.tsv" "$OUT/" 2>/dev/null
for x in "$@"; do printf '%s: ' "$x"; grep -c 'error:' "$O/$x.log"; done
