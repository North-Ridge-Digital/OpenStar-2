"""Writes a command fixture (same format as fixtures/lot8_playlist_*.jsonl, for transcript_replay.py) that plays an HD (i2HD pool) Azul-style set of
layers straight from the read-only pool, with no `_runtime` copies: Back (REND*4), SideBar (REND*6), AdCrawl (REND*8) stay on air while the Main layer
(REND*5) takes a new scene every --every seconds. A first approximation of an HD live run (the controller's own playlist for the HD unit was never recorded:
its RenderControlDocs are empty).

usage: hd_live_playlist.py out.jsonl [--every 10] [--mains NowMetroMap,ForecastMetroMap,...]
"""
import argparse
import json

parser = argparse.ArgumentParser()
parser.add_argument("out")
parser.add_argument("--every", type=float, default=10.0)
parser.add_argument("--mains", default="NowMetroMap,ForecastMetroMap,RadSat,7DayForecastHigh,LocalDoppler,SatelliteLoop")
args = parser.parse_args()

BASE = "domestic/Azul/"
rows = [{"t0_epoch": 1791314192.3}]
n = [10]


def send(t, *commands):
    text = ""
    for c in commands:
        text += f"{n[0]} {c}\x00"
        n[0] += 1
    rows.append({"t": round(t, 3), "x": text})


def scene(path):
    return "SCENE*" + BASE + path


send(0.06, "MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON")
send(0.5, "BACKGROUND LOAD " + scene("Back/Back"))
send(1.5, "BACKGROUND LOAD " + scene("SideBar/SideBar"))
send(2.5, "BACKGROUND LOAD " + scene("AdCrawl/AdCrawl"))
mains = [m for m in args.mains.split(",") if m]
t = 3.5
send(t, "BACKGROUND LOAD " + scene("Main/" + mains[0]))
t = 6.0
for layer, path in ((4, "Back/Back"), (6, "SideBar/SideBar"), (8, "AdCrawl/AdCrawl"), (5, "Main/" + mains[0])):
    send(t, f"REND*{layer} SET_OBJECT {scene(path)}", f"{scene(path)}*STAGE START")
    t += 0.05
for i, name in enumerate(mains[1:], start=1):
    t = 6.0 + args.every * i - 3.0
    send(t, "BACKGROUND LOAD " + scene("Main/" + name))
    t = 6.0 + args.every * i
    send(t, f"REND*5 SET_OBJECT {scene('Main/' + name)}", f"{scene('Main/' + name)}*STAGE START")
with open(args.out, "w", encoding="utf-8") as f:
    for r in rows:
        f.write(json.dumps(r) + "\n")
print(len(rows) - 1, "messages, last at", rows[-1]["t"], "s")
