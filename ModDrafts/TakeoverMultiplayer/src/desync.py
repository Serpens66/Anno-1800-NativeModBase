# First difference between the two desync reports (FileDB V2/V3 records: size, id, data padded to 8)
import re,struct,difflib,sys
def load(p):
    x=open(p,'rb').read(); o=0; rec=[]; cur=None; depth=0; tail=[]
    while o+8<=len(x):
        n,i=struct.unpack_from('<iI',x,o); o+=8
        if n<0 or n>len(x): break
        if i>=0x8000:
            d=x[o:o+n]; o+=(n+7)//8*8
            if cur is not None and depth: cur.append((i,d))
            else: tail.append((i,d))
        elif i==0:
            depth-=1; cur=None if depth<0 else cur
            if depth<0: break
        else:
            depth+=1; cur=[]; rec.append((i,depth,cur))
    return rec,tail,o,len(x),x
def txt(d): return d.split(b'\0')[0].decode('latin1')
for s in ('h','c'):
    rec,tail,o,n,x=load('desync1/x%s/report.bin'%s)
    print(s,len(rec),o,n,[ (i,d[:40]) for i,d in tail][:8]); 
    for r in rec[:4]: print(r[0],r[1],[(hex(i),len(d),d[:70]) for i,d in r[2]])
    for r in rec[-3:]: print(r[0],r[1],[(hex(i),len(d),d[:70]) for i,d in r[2]])
print('=======')
def msgs(rec):
    out=[]
    for r in rec:
        d=dict(r[2])
        if r[0]==2 and 0x8000 in d and len(d)==1: out.append(('STEP',struct.unpack('<q',d[0x8000])[0]))
        if 0x8001 in d: out.append((txt(d[0x8001]).strip(), re.sub(r'[\x00-\x1f].*','',txt(d.get(0x8002,b'')))))
    return out
ra=load('desync1/xh/report.bin')[0]; rb=load('desync1/xc/report.bin')[0]
a=msgs(ra); b=msgs(rb); print(len(a),len(b),[ (i,x) for i,x in enumerate(a) if x[0]=='STEP'],[ (i,x) for i,x in enumerate(b) if x[0]=='STEP'])
n=0
for t,i,j,k,l in difflib.SequenceMatcher(None,a,b,autojunk=False).get_opcodes():
    if t=='equal': continue
    n+=1
    if n>14: continue
    print('---',t,'host',i,j,'client',k,l)
    for s,e,kk,c in((i,j,a,'H'),(k,l,b,'C')):
        for q in range(max(0,s-4) if n==1 else s,min(e+(3 if n==1 else 0),s+10)): print(c,q,str(kk[q][0])[:120],'=>',str(kk[q][1])[:200])
print('blocks',n)
from collections import Counter
print(Counter(r[0] for r in ra),Counter(r[0] for r in rb))
print('#######')
for r in ra:
    if r[0] in(4,5,6): print(r[0],[(hex(i),d[:80]) for i,d in r[2]])
    if r[0]==1 and r[1]==2 and r[2]: print('mod',[(hex(i),d[:60]) for i,d in r[2]])
def stack(rec,n):
    # record 3 with 0x8003 follows its message
    k=-1
    for q,r in enumerate(rec):
        d=dict(r[2])
        if r[0]==2 and len(d)==1 and 0x8000 in d: k+=1
        if 0x8001 in d:
            k+=1
            if k==n:
                s=dict(rec[q+1][2]); return struct.unpack('<32Q',s[0x8003]),s[0x8004].hex(' ')
for nm,rec,ns in(('H',ra,(767,1302,1303,1304,1306)),('C',rb,(766,767,768,770))):
    for n in ns:
        s,m=stack(rec,n); print(nm,n,(a if nm=='H' else b)[n][0][:60],m); print('   ',' '.join(hex(v) for v in s if v))
from collections import Counter
for nm,rec in(('H',ra),('C',rb)):
    c=Counter(); 
    for r in rec:
        d=dict(r[2])
        if 0x8003 in d: c[sum(1 for v in struct.unpack('<32Q',d[0x8003]) if v)]+=1
    print(nm,c)
