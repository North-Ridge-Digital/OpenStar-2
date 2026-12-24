"""Dump one window of a saved RenderControl document: Scene ids/paths and the sequence's sceneIds (read-only).

usage: python doc_window_dump.py <presentation xml> <window id>
"""
import sys
import xml.etree.ElementTree as ET

r = ET.parse(sys.argv[1]).getroot()
for w in r.find("LoadPlaylist").findall("Window"):
    if w.get("id") != sys.argv[2]:
        continue
    print("window", w.attrib)
    for s in w.find("Scenes"):
        print("  Scene", s.get("id"), s.get("path").split("\\")[-1], s.get("name"))
    seq = w.find("SceneSequence")
    print("  SceneSequence attrs", seq.attrib)
    for x in seq:
        print("   ", x.tag, x.attrib)
