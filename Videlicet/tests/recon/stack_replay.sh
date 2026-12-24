#!/bin/bash
# stack_replay.sh <playlist> <outdir> [replay args]: one controller-port replay (i2_rendercontrol_replay.py) against serve on a scratch pool copy
# (docs/STACK_COMMANDS.md). POOL must be a plain copy of the unit's viz data folder (never the unit itself, never a junction overlay): the
# controller writes and deletes runtime scenes in it. Defaults are the i2xD (I:) unit of docs/STACK_COMMANDS.md.
export PATH=/s/msys64/ucrt64/bin:$PATH
P=$1; OUT=$2; shift 2
mkdir -p "$OUT"
B=${BUILD:-G:/OS2-stage/build/videlicet}
POOL=${POOL:-G:/OS2-stage/scratch/stackpool/data}
TWC=${TWC:-I:/Program Files (x86)/TWC/i2}
"$B/videlicet.exe" serve $POOL --port 6150 --bind-localhost --verbose --delete-runtime-scenes --video 1920 1080 1.777778 0 \
  --maps K:/TWC/I2/Maps \
  --path-alias "C:\\Program Files\\TWC\\i2=$TWC" --path-alias "D:\\TWC\\I2\\Maps=K:\\TWC\\I2\\Maps" --path-alias "C:\\Program Files (x86)\\TWC\\i2=$TWC" --path-alias "C:\\Program Files\\vizrt\\viz\\data=$POOL" \
  > "$OUT/serve.out" 2> "$OUT/serve.log" &
SP=$!
sleep 3
cd "$(dirname "$0")/../.."
py -3 -I tests/recon/i2_rendercontrol_replay.py --docs "$TWC/Volatile/RenderControlDocs" --pool $POOL --twc-root "$TWC" \
   --playlist $P --out "$OUT" --port 6150 --udp-port 7150 "$@" > "$OUT/replay.out" 2>&1
echo "replay rc=$?"
kill $SP 2>/dev/null; sleep 1; kill -9 $SP 2>/dev/null
