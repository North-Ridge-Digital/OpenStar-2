"""Optional developer check. The native engine does not import this reference."""
import argparse
import math
from pathlib import Path
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument('--legacy', type=Path, required=True)
parser.add_argument('--native', type=Path, required=True)
parser.add_argument('corpus', type=Path)
parser.add_argument('--report-all', action='store_true', help='report all differences; still exits nonzero when different')
args = parser.parse_args()
sys.path[:0] = [str(args.legacy), str(args.legacy/'work')]
from peaklib.container import PeakFile
from peaklib.scene import Scene
from everest.vizrender.pluginhost import NoggiPlugin

defaults = dict(width=100, height=100, bevel_0=10, bevel_1=10, bevel_2=10,
                bevel_3=10, stretch=10, hAlignment=1, vAlignment=1, geomType=0,
                innerOutline=0, outlineWidth=1, noEdgePoints=10, doCrop=0,
                crop_left=-50, crop_right=50, crop_bottom=-50, crop_top=50)
class Data:
    def __init__(self, params):
        self.values = defaults | {p.name:p.value for p in params}
    def get_float(self, name): return float(self.values[name])
    def get_int(self, name): return int(self.values[name])
    def get_bool(self, name): return bool(self.values[name])

class Emit:
    def __init__(self): self.vertices=[]; self.uv=(0,0); self.collect=False; self.strip=False
    def ev_new_geom(self,*args): pass
    def ev_end_geom(self): pass
    def ev_new_mesh(self, kind): self.collect=True; self.strip=kind==1
    def ev_new_outline(self): self.collect=False
    def ev_normal(self,*args): pass
    def ev_tex_coord(self,u,v): self.uv=(u,v)
    def ev_vertex(self,x,y,z):
        if self.collect: self.vertices.append((x,y,*self.uv))

scenes=meshes=vertices=0
maximum=0.0
differences=0
paths=[args.corpus] if args.corpus.is_file() else sorted(args.corpus.rglob('*.peak'))
for path in paths:
    scene=Scene(PeakFile(path))
    expected={}
    for index,c in enumerate(scene.walk_containers()):
        if len(c.plugins)!=1 or c.plugins[0].name!='Noggi': continue
        emit=Emit(); NoggiPlugin().new_geom(Data(c.plugins[0].params),0,emit)
        expected[index]=emit
    lines=iter(subprocess.check_output([str(args.native),str(path)],text=True).splitlines())
    seen=set()
    for line in lines:
        word,index,strip,count=line.split(); index=int(index); strip=int(strip); count=int(count)
        check=expected[index]; seen.add(index)
        assert word=='mesh', (path,index,'record')
        native_vertices=[tuple(map(float,next(lines).split())) for _ in range(count)]
        if strip!=check.strip or count!=len(check.vertices):
            if not args.report_all: raise AssertionError((path,index,'topology'))
            differences+=1
            print(f'difference {path} node={index} native={count} reference={len(check.vertices)} topology')
            meshes+=1
            continue
        mesh_differs=False
        for native,value in zip(native_vertices,check.vertices):
            # Outline has no original UV emission; only its positions are checked.
            for a,b in zip(native[:2] if strip else native, value[:2] if strip else value):
                maximum=max(maximum,abs(a-b))
                if not math.isclose(a,b,rel_tol=1e-8,abs_tol=1e-7):
                    if not args.report_all: raise AssertionError((path,index,a,b))
                    mesh_differs=True
            vertices+=1
        if mesh_differs:
            differences+=1
            print(f'difference {path} node={index} values')
        meshes+=1
    assert seen==set(expected), (path,'missing meshes')
    scenes+=1
assert meshes and vertices, 'no geometry checked'
print(f'scenes={scenes} meshes={meshes} compared_vertices={vertices} differences={differences} max_difference={maximum:.9g}')
if differences: sys.exit(1)
