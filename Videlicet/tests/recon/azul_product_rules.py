import sys,re,glob,os
import xml.etree.ElementTree as ET
root=r"L:\Program Files (x86)\TWC\i2\Managed\Products\domesticSD\Azul"
def expr(e):
    t=e.tag
    if t=="Function":
        return e.get("name")+"("+", ".join(expr(c) for c in e)+")"
    if t=="Field": return "$"+e.get("name")+"@"+(e.get("source") or "")[-12:]
    if t=="Literal":
        v=e.find("Value"); return repr(v.text if v is not None else "")
    if t=="Code": return " ".join(expr(c) for c in e)
    return t
for grp in ("Main","Back","AdCrawl"):
    for f in sorted(glob.glob(os.path.join(root,grp,"*.xml"))):
        if f.endswith("_DfltCfg.xml"): continue
        tr=ET.parse(f).getroot()
        sp=tr.findtext("ScenePath")
        print(f"## {grp}\\{os.path.basename(f)[:-4]}  scene={sp}")
        for i,r in enumerate(tr.iter("Rule")):
            code=r.find("Code"); pp=r.find("PlaylistProps")
            c=expr(code) if code is not None else "-"
            c=re.sub(r"\s+"," ",c)
            a=pp.attrib if pp is not None else {}
            print(f"  rule{i+1}: {c[:230]}")
            if a: print(f"      active={a.get('active')} prio={a.get('priority')} order={a.get('displayOrder')} dur={a.get('duration')} min={a.get('min')} max={a.get('max')} excl={a.get('exclusiveProducts')}")
