"""Does observation/vocal_key equal OT<temp>:OX<icon>? (read-only, DAL opened mode=ro&immutable=1)

  python narration_obs_code_check.py "<unit root>\\Program Files (x86)"

Compares every CurrentObservations record's vocal_key with "OT" + observation/imperial/temp + ":OX" +
observation/icon_extd, the derivation tests/recon/narration_records.py uses for saved LocalObsAudio records
(which carry temp and iconCodeVar but not vocal_key). Prints the agreement count and the exceptions by shape.
"""
import base64
import collections
import sqlite3
import sys
import xml.etree.ElementTree as ET
import zlib


def unpack(xml, comp):
    if not comp:
        return xml if isinstance(xml, str) else xml.decode("utf-8", "replace")
    return zlib.decompress(base64.b64decode(xml)[4:], -15).decode("utf-8", "replace")


base = sys.argv[1]
c = sqlite3.connect("file:%s/TWC/i2/Data/DAL/CurrentObservations?mode=ro&immutable=1" % base.replace("\\", "/"), uri=True)
total = same = 0
shapes = collections.Counter()
examples = {}
for key, comp, xml in c.execute("select key, compressed, xml from datarecords"):
    try:
        r = ET.fromstring(unpack(xml, comp))
    except ET.ParseError:
        continue
    vk = r.findtext("observation/vocal_key")
    if vk is None:
        continue
    total += 1
    temp = r.findtext("observation/imperial/temp")
    icon = r.findtext("observation/icon_extd")
    guess = "OT%s:OX%s" % (temp, icon)
    if guess == vk:
        same += 1
    else:
        shape = "empty" if not vk else ("parts=%d" % len(vk.split(":")))
        shapes[shape] += 1
        examples.setdefault(shape, (key, vk, guess))
print("records with vocal_key:", total, "equal to OT<temp>:OX<icon_extd>:", same)
for s, n in shapes.items():
    print("  other:", s, n, "e.g.", examples[s])
