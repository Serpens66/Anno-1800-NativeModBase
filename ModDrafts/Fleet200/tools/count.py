from pathlib import Path
import sys,json
sys.path.insert(0,str(Path('../Tools/anno-toolbox/src').resolve()))
from annotoolbox.saveedit.container import open_file
from collections import Counter
p=Path(sys.argv[1])
save=open_file(p)
from annotoolbox.formats import filedb as f
import struct
b=save.part('data.a7s').m_doc
end,tags,attrs=f._tables(b)
def scan(b):
 end,tags,attrs=f._tables(b);assert f.version(b)==3
 i=0;stack=[]
 while i<end:
  n,k=struct.unpack_from('<iI',b,i);i+=8
  if not k:
   if not stack:break
   stack.pop()
  elif k<32768:stack.append(tags.get(k,'?'))
  else:
   if n>100000 or stack and 'GameSessions' in stack:yield '/'.join(stack),attrs.get(k,'?'),i,n
   i+=f._pad(n)
i,n=next((i,n) for path,key,i,n in scan(b) if key=='BinaryData')
d=b[i:i+n]
def scan(b):
 end,tags,attrs=f._tables(b);assert f.version(b)==3
 i=0;stack=[]
 while i<end:
  n,k=struct.unpack_from('<iI',b,i);i+=8
  if not k:
   if not stack:break
   stack.pop()
  elif k<32768:stack.append(tags.get(k,'?'))
  else:
   if 'GameObject' in stack and (attrs.get(k) in ('guid','id','ID','Position','TargetObjectID','AutoAttackID','InvokedByHuman','LastAttackerID','LastDamageTime','IsDead','HitPoints','FirePerSide')):yield '/'.join(stack),attrs.get(k,'?'),i,n
   i+=f._pad(n)

def objects():
 obj=None
 for path,key,i,n in scan(d):
  if path.endswith('/GameObject/objects/?') and key=='guid':
   if obj:yield obj
   obj={'area':path.split('/AreaObjectManager')[0].split('/')[-1]}
  if obj is None:continue
  if path.endswith('/GameObject/objects/?') or path.endswith('/GameObject/objects/?/ParticipantID') or (path.endswith('/CommandQueue/Commands/?') and key in ('TargetObjectID','InvokedByHuman')) or (path.endswith('/Attacker') and key in ('AutoAttackID','FirePerSide')) or (path.endswith('/Attackable') and key in ('LastAttackerID','LastDamageTime','IsDead','HitPoints')):
   obj[key]=[round(v,2) for v in struct.unpack_from('<3f',d,i)] if key=='Position' and n==12 else int.from_bytes(d[i:i+n],'little')
 if obj:yield obj
objs=list(objects())
import math,hashlib
fleet=[o for o in objs if o['guid'] in (101121,100437,100439) and not o.get('id')]
towers=[o for o in objs if o['guid'] in (102448,102449,102450) and o.get('id')==17]
print(p.name,hashlib.sha256(p.read_bytes()).hexdigest())
print('fleet',len(set(o['ID'] for o in fleet)),Counter(o['guid'] for o in fleet),'guns',Counter(o['guid'] for o in towers))
for key in ('InvokedByHuman','TargetObjectID','AutoAttackID'):
 print(key,Counter(o.get(key) for o in fleet).most_common(5))
print('hit ships/guns',sum(bool(o.get('LastAttackerID')) for o in fleet),sum(bool(o.get('LastAttackerID')) for o in towers))
if fleet and towers:
 ds=sorted(min(math.dist(o['Position'],t['Position']) for t in towers) for o in fleet)
 print('distance',*[round(ds[i],1) for i in (0,len(ds)//2,-1)])
Path(sys.argv[2]).write_text(json.dumps(fleet+towers),encoding='utf8')
print('dead ships/guns',sum(bool(o.get('IsDead')) for o in fleet),sum(bool(o.get('IsDead')) for o in towers))
print('target',[(o.get('HitPoints'),o.get('IsDead')) for o in towers if o['ID']==9224538352403873935])
