"""Before/after matrix for the FocusOnMap camera follow: push the same CWM map views into several
HD map scenes through two running `videlicet serve` instances and save one PNG per scene/place.

usage: python focus_camera_matrix.py <out-dir> <label> <port> [--cmr i2_US_Enhanced_EC.cmr]
           [--scenes domestic/Azul/Main/NowMetroMap,...] [--places pecos:-103.5:31.4:160,...]
Start the serve instance first (it needs --maps pointing at the CWM map folder), e.g.
  videlicet serve "<unit>\\Program Files\\vizrt\\viz\\data" --port 6246 --video 1920 1080 1.7777778 0 --maps <maps>
Run once per binary with a different <label> (before/after) and compare the PNGs.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SCENES = ["domestic/Azul/Main/NowMetroMap", "domestic/Azul/Main/ForecastMetroMap", "domestic/Azul/Main/LocalDoppler",
          "domestic/Azul/Main/RadSat", "domestic/Azul/Main/RegionalDoppler", "domestic/Azul/Main/SatelliteLoop",
          "domestic/Azul/SideBar/SideBar", "domestic/Azul/SideBar/SideBar_alt", "domestic/Azul/SideBar_radar/SideBar_radar"]
# name:lon:lat:width (nm). Atlanta is the view the scenes were saved with.
PLACES = ["atlanta:-84.338:33.8:150", "pecos:-103.5:31.4:160", "denver:-104.99:39.74:200", "nyc:-74.0:40.71:120"]


def main():
    args = sys.argv[1:]
    out, label, port = args[0], args[1], args[2]
    opt = lambda name, default: args[args.index(name) + 1] if name in args else default
    cmr = opt("--cmr", "i2_US_Enhanced_EC.cmr")
    scenes = opt("--scenes", ",".join(SCENES)).split(",")
    places = opt("--places", ",".join(PLACES)).split(",")
    os.makedirs(out, exist_ok=True)
    for scene in scenes:
        for place in places:
            name, lon, lat, width = place.split(":")
            png = os.path.join(out, f"{label}-{scene.split('/')[-1]}-{name}.png")
            result = subprocess.run([sys.executable, os.path.join(HERE, "viz_map_view_probe.py"), png, scene, cmr, lon, lat, width, port],
                                    capture_output=True, text=True, timeout=600)
            tail = (result.stdout.strip().splitlines() or ["(no output)"])[-1]
            print(f"{label} {scene} {name}: {'ok' if os.path.exists(png) else 'MISSING'} {tail} {result.stderr.strip()[-200:]}", flush=True)


if __name__ == "__main__":
    main()
