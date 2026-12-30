import sys,re,uuid,json
sys.path.insert(0,'src'); sys.stdout.reconfigure(encoding='utf-8')
from pathlib import Path
from annotoolbox.formats import rda,phoenix,phoenixread,phoenixwrite,phoenixedit as pe
S18=phoenix.load_schema(Path('docs/formats/phoenix-schema-1800.json')); S117=phoenix.load_schema(Path('docs/formats/phoenix-schema.json'))
# this file must stay in ModDrafts/UiMerge/tools, the game folder comes from Documentation/local.json
G18=Path(json.loads((Path(__file__).resolve().parents[3]/'Documentation/local.json').read_text(encoding='utf-8-sig'))['gamePath'])/'maindata'
def num(p): 
    m=re.search(r'data(\d+)',p.name); return int(m[1]) if m else -1
def latest(names):
    out={}
    for a in sorted(G18.glob('data*.rda'),key=num,reverse=True):
        if num(a)<0: continue
        try:r=rda.CRdaArchive(a)
        except Exception: continue
        for n in names:
            k='data/ui/studio/generated/'+n
            if n not in out and k in r.entries: out[n]=(a.name,r.read(k))
        if len(out)==len(names): break
    return out
