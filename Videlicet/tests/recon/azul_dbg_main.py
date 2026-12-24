import sys, os
sys.path.insert(0, r"tests\recon")
import azul_playlist_video as A

# Debug: run one Azul Main scene alone through the program host and snapshot the program frame.
# usage: azul_dbg_main.py <Scene> <t1,t2,...> [extra command with $S = scene path] ...
scene = sys.argv[1] if len(sys.argv) > 1 else "NowWeatherAnimation"
times = [float(x) for x in (sys.argv[2].split(",") if len(sys.argv) > 2 else "1,2,2.5,3,4,5".split(","))]
extra = sys.argv[3:]
out = os.path.join("build", "recon", "azul", "dbg")
os.makedirs(out, exist_ok=True)
h = A.Host(r"build\videlicet.exe", A.POOL, out, A.scenario_epoch_ms(),
           ["--samples", "1", "--maps", r"M:\TWC\I2\Maps"])


def cmd(*c):
    h.send(("".join("-1 " + x + "\0" for x in c)).encode())
    for _ in range(3):
        h.advance(A.FIELD_US)


cmd("MAIN SWITCH_EXTERNAL", "MAIN CLEANUP", "MAIN ON_AIR ON")
cmd("PLAY INIT")
S = "SCENE*domesticSD/Azul/Main/" + scene
cmd("BACKGROUND LOAD " + S)
h.advance(2e6)
for e in extra:
    cmd(e.replace("$S", S))
cmd(S + "*STAGE SHOW 0.0", "REND*6 SET_OBJECT_ONCE " + S, S + "*STAGE START")
t0 = 0.0
for t in times:
    h.advance((t - t0) * 1e6)
    t0 = t
    h._roundtrip(("P " + os.path.abspath(out) + os.sep + "main-%s-%s.png\n" % (scene, t)).encode())
h.quit()
print("ok")
