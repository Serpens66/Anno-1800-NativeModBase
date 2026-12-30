"""Run from the workspace root, using the same read-only game-object scanner as Fleet200."""
from pathlib import Path
import sys
samples = {}
import hashlib
root=Path(__file__).resolve().parents[1]/'out/bug26'
reader=Path('Native/ModDrafts/Fleet200/tools/count.py').read_text().split('import math,hashlib')[0]
for name in ['Vanilla AI attacks','Plans','Off','On','Passive']:
    savefile=root/(name+'.a7s')
    print(name,hashlib.sha256(savefile.read_bytes()).hexdigest())
    sys.argv=['count',str(savefile)]
    ns={}
    exec(reader,ns)
    samples[name]={o.get('ID'):o for o in ns['objs']}
    for o in ns['objs']:
        if o.get('ID') in ((8589960033,8589962255,36567351560766) if name!='Passive' else (8589934626,8589934627,9227916052124403173)):
            print({k:o.get(k) for k in ('ID','guid','Position','HitPoints','TargetObjectID','AutoAttackID','LastDamageTime')})

target=36567351560766
for ship in [8589960033,8589962255]:
    assert samples['Plans'][ship]['TargetObjectID']==samples['On'][ship]['TargetObjectID']==target
    assert samples['Off'][ship]['TargetObjectID']==0
assert samples['On'][target]['HitPoints'] < samples['Off'][target]['HitPoints'] < samples['Plans'][target]['HitPoints']
assert samples['Passive'][8589934627]['TargetObjectID']==samples['Passive'][8589934626]['TargetObjectID']==9227916052124403173
print('OK two AI orders and damage comparison, mixed fleet order')
