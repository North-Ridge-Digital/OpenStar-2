"""Extracts the command stream a controller replay sent (transcript.jsonl written
by i2_rendercontrol_replay.py) into a fixture for transcript_replay.py.

Drops RENDERER SNAPSHOT and the final layer queries (they name run-specific files).

usage: extract_command_stream.py transcript.jsonl out.jsonl
"""
import json
import sys

rows = [json.loads(line) for line in open(sys.argv[1], encoding="utf-8")]
t0 = rows[0]["t"]
out = []
for row in rows:
    if row["k"] != ">":
        continue
    text = row["x"]
    if "RENDERER SNAPSHOT" in text or "REND*1 GET_OBJECT" in text:
        continue
    out.append({"t": round(row["t"] - t0, 3), "x": text})
with open(sys.argv[2], "w", encoding="utf-8", newline="\n") as handle:
    # The recorded UTC clock at t=0 anchors the timecode rebase in transcript_replay.py.
    handle.write(json.dumps({"t0_epoch": round(t0, 3)}) + "\n")
    for item in out:
        handle.write(json.dumps(item) + "\n")
print(f"{len(out)} messages, last at {out[-1]['t']} s")
