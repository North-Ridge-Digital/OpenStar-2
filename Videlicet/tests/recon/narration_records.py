"""Give saved i2 data records their narration clips (docs/NARRATION_EVIDENCE.md).

The i2's DAL derives, for every daypart / observation / headline record, up to three phrase WAVs
(vocalClip0..2, one per slot of 12 / 8 / 6 s) from the record's vocal code, and the data views push
`vocalClipN` / `vocalClipNLength` to the scene's I2Audio plugin. The saved RenderControl documents hold
those fields but the phrase files they name (`C:\\Program Files\\TWC\\i2\\Volatile\\VocalClips\\...`) are
not on the unit disks. This module rebuilds them with `videlicet narration plan --out` (the C++ port of
VocalClipManager) from the unit's AudioConfig and phrase clips, and rewrites the record's fields:

  LocalDaypartCompositeFcstAudio / LocalDaypartFcstAudio : the record's own <audioCode>
  LocalObsAudio                                          : OT<temp>:OX<iconCodeVar>, the observation
      vocal_key format (verified on the saved documents: narration_verify.py reproduces every saved length)

Nothing is invented: a slot the VocalSequence table cannot fill keeps the empty value the data view gives
for a missing derived clip, and a record whose clips cannot be found is reported and left silent.
"""
import json
import os
import re
import subprocess

KINDS = {"LocalDaypartCompositeFcstAudio": "composite", "LocalDaypartFcstAudio": "daypart", "LocalObsAudio": "observation"}


class Narrator:
    def __init__(self, cli, managed, audio_root, out_dir):
        self.cli, self.managed, self.audio_root = cli, managed, audio_root
        self.out_dir = os.path.abspath(out_dir)
        os.makedirs(self.out_dir, exist_ok=True)
        self.cache = {}
        self.records = []   # report: one entry per distinct (kind, code)

    def vocal_code(self, dtype, body):
        if dtype == "LocalObsAudio":
            t = re.search(r"<temp>([^<]*)</temp>", body)
            ic = re.search(r"<iconCodeVar>([^<]*)</iconCodeVar>", body)
            if t and ic and re.fullmatch(r"-?\d+", t.group(1).strip()) and ic.group(1).strip():
                return "OT%s:OX%s" % (t.group(1).strip(), ic.group(1).strip())
            return None
        m = re.search(r"<audioCode>([^<]*)</audioCode>", body)
        return m.group(1) if m and m.group(1) else None

    def build(self, kind, code):
        key = (kind, code)
        if key not in self.cache:
            p = subprocess.run([self.cli, "narration", "plan", "--managed", self.managed, "--audio-root", self.audio_root,
                                "--kind", kind, "--code", code, "--out", self.out_dir], capture_output=True)
            try:
                res = json.loads(p.stdout.decode() or "{}")
            except ValueError:
                res = {"error": "narration tool failed: " + p.stderr.decode(errors="replace")[:200], "clips": []}
            self.cache[key] = res
            self.records.append({"kind": kind, "code": code, "error": res.get("error", ""), "missing": res.get("missing", []),
                                 "log": res.get("log", []),
                                 "clips": [{"index": c["index"], "slot_seconds": c["maxDuration"], "length": c["length"],
                                            "shared": c["shared"], "file": c.get("file"), "codes": c["codes"],
                                            "parts": [{"code": x["code"], "file": os.path.basename(x["file"]),
                                                       "start": x["start"], "end": x["end"]} for x in c["parts"]]}
                                           for c in res.get("clips", [])]})
        return self.cache[key]

    def apply(self, dtype, body):
        """Return the record body with vocalClipN / vocalClipNLength rebuilt (or unchanged when no code)."""
        kind = KINDS.get(dtype)
        if not kind:
            return body
        code = self.vocal_code(dtype, body)
        if not code:
            return body
        res = self.build(kind, code)
        clips = {c["index"]: c for c in res.get("clips", [])}
        fields = ""
        for i in range(3):
            c = clips.get(i)
            path = c["file"] if c and c.get("file") else ""
            length = c["length"] if c and c.get("file") else ""
            fields += "<vocalClip%d>%s</vocalClip%d><vocalClip%dLength>%s</vocalClip%dLength>" % (i, path, i, i, length, i)
        body = re.sub(r"<vocalClip\d(Length)?>[^<]*</vocalClip\d(Length)?>|<vocalClip\d(Length)?\s*/>", "", body)
        close = body.rfind("</")
        if close < 0:
            return body
        return body[:close] + fields + body[close:]
