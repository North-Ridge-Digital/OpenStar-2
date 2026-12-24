import sys,subprocess,os
sys.path.insert(0,r"tests\recon")
import azul_playlist_video as A
out=r"build\recon\azul\dbg"; os.makedirs(out,exist_ok=True)
h=A.Host(r"build\videlicet.exe",A.POOL,out,A.scenario_epoch_ms(),["--samples","1","--maps","M:\\TWC\\I2\\Maps"])
def cmd(*c):
    h.send(("".join("-1 "+x+"\0" for x in c)).encode()); 
    for _ in range(3): h.advance(A.FIELD_US)
cmd("MAIN SWITCH_EXTERNAL","MAIN CLEANUP","MAIN ON_AIR ON")
cmd("PLAY INIT")
cmd("SCENE*I2SDRequiredScene LOAD","REND*1 SET_OBJECT SCENE*I2SDRequiredScene","SCENE*I2SDRequiredScene*STAGE START")
cmd("BACKGROUND LOAD SCENE*domesticSD/Azul/Back/Back")
h.advance(3e6)
cmd("SCENE*domesticSD/Azul/Back/Back*STAGE SHOW 0.0","REND*5 SET_OBJECT SCENE*domesticSD/Azul/Back/Back","SCENE*domesticSD/Azul/Back/Back*STAGE START")
for sec in (2,12,25):
    h.advance((sec- (0 if sec==2 else 0))*1e6 if sec==2 else 10e6)
    h._roundtrip(("P "+os.path.abspath(out)+f"\\back-{sec}.png\n").encode())
h.quit()
print("ok")

