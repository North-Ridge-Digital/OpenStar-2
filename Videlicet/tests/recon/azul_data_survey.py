import glob,os,re,collections
import xml.etree.ElementTree as ET
sr=r"L:\Program Files (x86)\vizrt\viz\data\scene\domesticSD\Azul"
need=collections.OrderedDict()
for f in sorted(glob.glob(sr+r"\*\*_SceneRefs.xml")):
    try: r=ET.parse(f).getroot()
    except Exception as e: print("ERR",f,e); continue
    name=os.path.basename(f)[:-len("_SceneRefs.xml")]
    refs=[(e.get("name"),e.get("type"),e.get("key")) for e in r.iter("Ref")]
    types=collections.Counter(t for _,t,_ in refs)
    print(f"{os.path.basename(os.path.dirname(f))}\\{name}: {dict(types)}")
    for t in types: need.setdefault(t,set()).add(name)
print("\nDATA TYPES NEEDED BY AZUL SCENES:",{k:len(v) for k,v in need.items()})
docs=glob.glob(r"L:\Program Files (x86)\TWC\i2\Volatile\RenderControlDocs\*.xml")
have=collections.Counter(); ex={}
for f in docs:
    try: t=open(f,encoding="utf-8",errors="ignore").read()
    except: continue
    for m in re.finditer(r'<Ref name="([^"]*)" type="([^"]*)"( resolvedKey="([^"]*)")?',t):
        have[m.group(2)]+=1; ex.setdefault(m.group(2),(os.path.basename(f),m.group(4)))
print("\nTYPES PRESENT IN L: RENDERCONTROLDOCS (refs):")
for k,v in have.most_common(): print(f"  {k:28} {v:6}  e.g. {ex[k][1]}")
