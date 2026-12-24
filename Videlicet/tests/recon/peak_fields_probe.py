"""Search the zlib-compressed body of .peak scenes for byte strings (read-only).

usage: python peak_fields_probe.py <term> <scene.peak> [<scene.peak> ...]
"""
import re
import sys
import zlib

term = sys.argv[1].encode()
for path in sys.argv[2:]:
    data = open(path, "rb").read()
    body = None
    for m in re.finditer(b"\x78[\x01\x5e\x9c\xda]", data[:256]):
        try:
            body = zlib.decompressobj().decompress(data[m.start():])
            break
        except zlib.error:
            continue
    if body is None:
        print(path, "no zlib stream")
        continue
    hits = [m.start() for m in re.finditer(re.escape(term), body)]
    print(path.split("\\")[-1], "inflated", len(body), "hits", len(hits))
    for h in hits[:3]:
        print("   ", body[max(0, h - 160):h + 160].replace(b"\r", b" ").replace(b"\n", b" ").decode("latin1"))
