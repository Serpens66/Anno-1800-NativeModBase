from pathlib import Path
import struct,json,collections as c,statistics as st,sys
out=Path(__file__).resolve().parents[1]/'out'
def report(name,base,prior=None):
 x=json.loads((out/(base+'.json')).read_text())
 towers=set(o['ID'] for o in x if o.get('id')==17)
 ships=set(o['ID'] for o in x if not o.get('id'))
 def load(n):
  b=(out/(n+'.trace')).read_bytes()
  hz,count=struct.unpack_from('<QI',b)
  assert hz==10000000 and count<=262144 and len(b)==16+40*count
  return list(struct.iter_unpack('<QQQQII',b[16:]))
 r=load(name)
 if prior:
  prev=load(prior);assert prev==r[:len(prev)];r=r[len(prev):]
 print(name,len(r))
 print('events',c.Counter(k for a,d,o,t,k,v in r))
 print('idle outcomes',c.Counter((k,v) for a,d,o,t,k,v in r if k in (2,3,5,6,9)).most_common(22))
 # Count consecutive alternative probes, without assuming these are simulation ticks.
 hist=c.Counter()
 for i,(_,_,owner,target,k,v) in enumerate(r):
  if k==2 and not v:
   j=i+1
   while j<len(r) and r[j][4]==3 and r[j][2]==owner:j+=1
   hist[j-i-1]+=1
  if k in (5,6):
   print('returned',owner,target,'probes',v,'next primary',[(t,value) for _,_,o,t,kind,value in r[i+1:] if o==owner and kind==1][:2])
 print('alternatives after blocked winner',hist,'accounted',sum(n*f for n,f in hist.items()),'direct ms',sum(d for _,d,_,_,k,_ in r if k<=3)/1e4)
 for g,ids in [('gun',towers),('ship',ships)]:
  q=[(a,d,o,t,v) for a,d,o,t,k,v in r if k==7 and o in ids]
  z=[(a,d,o,t,v) for a,d,o,t,k,v in r if k<=3 and o in ids]
  print(g,'direct',len(z),sum(d for a,d,o,t,v in z)/1e4,'releases',sum(k==4 and o in ids for a,d,o,t,k,v in r))
  if not q:continue
  by=c.defaultdict(list)
  for a,d,o,t,v in q:by[o,t].append(v)
  print('secondary',len(q),sum(v for a,d,o,t,v in q),'owners',len(set(o for a,d,o,t,v in q)),len(by),'pairs',sum(len(set(v))>1 for v in by.values()),'flips',sum(bool(v[0]==0 and 1 in v) for v in by.values()),'recovered',sum(d for a,d,o,t,v in q)/1e4,'ms')
  print('top',c.Counter(o for a,d,o,t,v in q).most_common(2))
  print('heavy >=10us',sum(d>=100 for a,d,o,t,v in q),sum(d for a,d,o,t,v in q if d>=100)/1e4)
  repeated=[b[1] for a,b in zip(r,r[1:]) if a[4]==4 and a[2] in ids and b[4]==7 and a[2:4]==b[2:4]]
  print('same primary rechecked',len(repeated),sum(repeated)/1e4,'ms')
 print('other',sum(o not in towers|ships for a,d,o,t,k,v in r))
 for w in [10,50]:
  q=c.deque();best=total=count=0
  for a,d,o,t,k,v in sorted(r):
   if k!=7:continue
   while q and a-q[0][0]>=w*10000:total-=q.popleft()[1]
   q.append((a,d)); total+=d
   if total>best:best=total;count=len(q)
  print('window',w,best/10000,count)
report(*sys.argv[1:])
