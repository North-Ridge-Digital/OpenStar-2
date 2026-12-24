import glob,re,collections,os
import xml.etree.ElementTree as ET
root=r"L:\Program Files (x86)\TWC\i2\Managed\Products\domesticSD\Azul"
tok=collections.Counter(); ex={}
lit=collections.Counter()
for f in glob.glob(root+r"\*\*_DfltCfg.xml"):
    r=ET.parse(f).getroot()
    for ci in r.iter("ConfigItem"):
        v=ci.get("value") or ""
        for t in re.findall(r"\{(\w+)\}",v):
            tok[t]+=1; ex.setdefault(t,(os.path.basename(f),v))
        if "{" not in v: lit[v]+=1
print("TOKENS:")
for t,c in tok.most_common(): print(f"  {t:26} {c:3}  e.g. {ex[t][1][:90]}  [{ex[t][0][:30]}]")
print("\nLITERAL values (top):"); 
for v,c in lit.most_common(14): print(f"  {c:3} {v[:100]}")
