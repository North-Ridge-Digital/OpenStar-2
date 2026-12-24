import glob,re,os,pickle,collections,sys
docs=sorted(glob.glob(r"L:\Program Files (x86)\TWC\i2\Volatile\RenderControlDocs\presentation-*.xml"),key=os.path.getmtime)
idx={}   # (type,key) -> raw ref xml text (latest doc wins)
stamp={}
for f in docs:
    t=open(f,encoding="utf-8",errors="ignore").read()
    for m in re.finditer(r'<Ref name="([^"]*)" type="(\w+)"(?: resolvedKey="([^"]*)")?[^>]*>(.*?)</Ref>',t,re.S):
        nm,ty,key,body=m.groups()
        if key is None: continue
        idx[(ty,key)]=body.strip()
        stamp[(ty,key)]=os.path.basename(f)
out=os.path.join("build","recon","azul","record_index.pkl")
pickle.dump({"idx":idx,"stamp":stamp},open(out,"wb"))
c=collections.Counter(t for t,_ in idx)
print("records:",len(idx),dict(c))
for ty in ("LocalDailyFcst","LocalHourlyFcst","LocalObs","LocalDaypartCompositeFcstAudio"):
    ks=sorted(k for t,k in idx if t==ty)
    locs=collections.Counter(k.split("-")[0] for k in ks)
    print("\n",ty,len(ks),"keys; locations:",dict(locs.most_common(6)))
    print("   sample:",ks[:3],"...",ks[-3:])
