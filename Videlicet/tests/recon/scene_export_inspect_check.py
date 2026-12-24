"""Spot check of an exported scene XML against `videlicet inspect-scene` (the render loader scene::read path, independent of the A1 SceneDoc parser used by the exporter).

usage: python -I scene_export_inspect_check.py <videlicet.exe> <scene.peak> <scene.xml>
Compares, container by container in tree order: name, parent index, font, text colour, window mask, geometry plugin name and every numeric plugin parameter, and that every
(time:value) key printed by inspect-scene is among the keys the XML holds for that container. Prints one line per comparison family and a final PASS / FAIL.
"""
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

exe, peak, xml = sys.argv[1:4]
text = subprocess.run([exe, "inspect-scene", peak], capture_output=True, text=True, encoding="utf-8", errors="replace").stdout
lines = text.splitlines()
insp = []
for ln in lines:
    m = re.match(r"container=(\d+) name=(.*?) parent=(\S+) ", ln)
    if m:
        insp.append({"index": int(m.group(1)), "name": m.group(2), "parent": None if m.group(3) == "none" else int(m.group(3)), "line": ln, "keys": []})
    elif ln.startswith("  channel=") and insp:
        insp[-1]["keys"] += re.findall(r"key=([0-9.eE+-]+):([0-9.eE+-]+)", ln)

root = ET.parse(xml).getroot()
flat = []


def walk(c, parent):
    idx = len(flat)
    flat.append((c, parent))
    ch = c.find("children")
    if ch is not None:
        for k in ch.findall("container"):
            walk(k, idx)


for c in root.find("sceneDoc/tree/containers").findall("container"):
    walk(c, None)

fails = []
def check(ok, msg):
    if not ok:
        fails.append(msg)


def close(a, b):
    a, b = float(a), float(b)
    return abs(a - b) <= 1e-4 * max(1.0, abs(a), abs(b))


check(len(flat) == len(insp), "container count xml %d inspect %d" % (len(flat), len(insp)))
n_names = n_font = n_rgba = n_mask = n_param = n_keys = 0
for (c, parent), i in zip(flat, insp):
    check(c.get("name") == i["name"], "name %r vs %r" % (c.get("name"), i["name"]))
    check(parent == i["parent"], "parent of %s: xml %s inspect %s" % (i["name"], parent, i["parent"]))
    n_names += 1
    ln = i["line"]
    m = re.search(r" font=(\S+)", ln)
    if m:
        t = c.find("geometrySlot/geometry/text")
        check(t is not None and t.get("font") == m.group(1), "font of %s" % i["name"])
        n_font += 1
    m = re.search(r" rgba=([0-9.,-]+) ", ln)
    if m:
        mat = c.find("material")
        vals = [float(x) for x in m.group(1).strip(",").split(",")]
        found = False
        if mat is not None:
            for attr in ("diffuse", "color", "ambient"):
                v = [float(x) for x in mat.get(attr).split()]
                if all(close(a, b) for a, b in zip(v, vals[:3])) and close(mat.get("alpha"), vals[3]):
                    found = True
        t = c.find("geometrySlot/geometry/text")
        if not found and t is not None:
            tm = t.find("material")
            if tm is not None:
                for attr in ("diffuse", "color", "ambient"):
                    v = [float(x) for x in tm.get(attr).split()]
                    if all(close(a, b) for a, b in zip(v, vals[:3])):
                        found = True
        check(found, "rgba %s of %s not in the XML material" % (m.group(1), i["name"]))
        n_rgba += 1
    m = re.search(r" window_mask=(\d):([0-9.,-]+) ", ln)
    if m:
        wm = c.find("windowMask")
        v = [float(x) for x in m.group(2).split(",")]
        check(wm is not None and all(close(wm.get(k), x) for k, x in zip(("x", "y", "width", "height"), v)), "window mask of %s" % i["name"])
        n_mask += 1
    m = re.search(r" geometry_plugin=(.*?) (\w+=.*)$", ln)
    if m:
        rec = c.find("geometrySlot/geometry/plugin/pluginRecord")
        check(rec is not None and rec.get("name") == m.group(1).split(" ")[0] or (rec is not None and m.group(1).startswith(rec.get("name"))), "plugin name of %s" % i["name"])
        params = {p.get("name"): p for p in rec.iter("parameter")} if rec is not None else {}
        for k, v in re.findall(r'(\w+)=("[^"]*"|[0-9.eE+-]+)', m.group(2)):
            p = params.get(k)
            if p is None:
                continue
            if v.startswith('"'):
                check(p.get("text", "") == v.strip('"'), "plugin string %s of %s" % (k, i["name"]))
            else:
                t = int(p.get("type"))
                sc = int(p.get("scalar", "0"))
                import struct
                num = struct.unpack("<f", struct.pack("<I", sc))[0] if t == 1 else (sc if sc < 2 ** 31 else sc - 2 ** 32)
                check(close(num, v), "plugin value %s=%s vs %s of %s" % (k, v, num, i["name"]))
            n_param += 1
    if i["keys"]:
        own = []
        for k in c.iter("key"):
            own.append(k)
        have = [(float(k.get("time")), float(k.get("value").split()[0])) for k in own if k.get("value")]
        for t, v in i["keys"]:
            ok = any(close(t, a) and close(v, b) for a, b in have)
            check(ok, "key %s:%s of %s not in the XML" % (t, v, i["name"]))
            n_keys += 1
print("containers compared:", n_names, "fonts:", n_font, "colours:", n_rgba, "window masks:", n_mask, "plugin values:", n_param, "keys:", n_keys)
for f in fails[:20]:
    print("MISMATCH", f)
print("PASS" if not fails else "FAIL (%d mismatches)" % len(fails))
sys.exit(1 if fails else 0)
