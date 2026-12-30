import sys,struct,re
from capstone import *
import numpy as np
import os,json  # STEAM=1 reads the Steam build. Both paths come from Documentation/local.json
from pathlib import Path
D=Path(__file__).resolve().parents[3]/'Documentation'; cfg=json.loads((D/'local.json').read_text(encoding='utf-8-sig'))
x=open(D/cfg['nativeReferences']['steamExe'] if os.environ.get('STEAM') else Path(cfg['gamePath'])/'Bin/Win64/Anno1800.exe','rb').read()
pe=struct.unpack_from('<I',x,60)[0]; ns=struct.unpack_from('<H',x,pe+6)[0]; os_=struct.unpack_from('<H',x,pe+20)[0]; S=[struct.unpack_from('<4I',x,pe+24+os_+40*i+8) for i in range(ns)]
def off(r):
    for vs,va,rs,ro in S:
        if va<=r<va+min(vs,rs): return r-va+ro
ex=struct.unpack_from('<2I',x,pe+24+112+3*8); P=np.frombuffer(x[off(ex[0]):off(ex[0])+ex[1]//12*12],dtype='<u4').reshape(-1,3)
def fn(r):
    i=int(np.searchsorted(P[:,0],r,'right'))-1
    return (int(P[i,0]),int(P[i,1])) if i>=0 and r<P[i,1] else None
def root(r):   # follow chained unwind info to the start of the function
    f=fn(r)
    if not f: return None
    i=int(np.searchsorted(P[:,0],r,'right'))-1; u=int(P[i,2])
    while (o:=off(u)) and x[o]>>3&4:
        k=o+4+(x[o+2]+1)//2*4; a,b,u=struct.unpack_from('<3I',x,k); f=(a,b)
    return f
md=Cs(CS_ARCH_X86,CS_MODE_64)
def name(t):
    o=off(t)
    if not o: return ''
    d=x[o:o+90].split(b'\0')[0]
    if len(d)>4 and all(31<c<127 for c in d): return d.decode()
    q=struct.unpack_from('<Q',x,o)[0]-0x140000000; return '->%X'%q if 0<q<0x1a057000 else ''
def rtti(vt):  # class name behind a vtable address
    o=off(vt-8)
    if not o: return ''
    c=struct.unpack_from('<Q',x,o)[0]-0x140000000; o=off(c) if 0<c<0x1a057000 else None
    if not o: return ''
    t=struct.unpack_from('<I',x,o+12)[0]; o=off(t); return x[o+16:o+200].split(b'\0')[0].decode('latin1') if o else ''
def dis(r,full=True,ctx=22):
    f=fn(r); out=['== %X in %s root %s'%(r,f and '%X-%X'%f,root(r) and '%X'%root(r)[0])]
    if not f: return out
    ins=list(md.disasm(x[off(f[0]):off(f[0])+f[1]-f[0]],f[0])); k=next((i for i,q in enumerate(ins) if q.address>=r),len(ins))
    for q in ins if full else ins[max(0,k-ctx):k+10]:
        s=''; m=re.search(r'rip ([+-]) 0x([0-9a-f]+)',q.op_str)
        if m: t=q.address+q.size+int(m[1]+m[2],16); s='  ; %X %s %s'%(t,name(t),rtti(t) if q.mnemonic=='lea' else '')
        out.append('%s%X %s %s%s'%('>' if q.address==r else ' ',q.address,q.mnemonic,q.op_str,s))
    return out
_t=None
def refs(g):
    global _t
    va,rs,ro=S[0][1],S[0][2],S[0][3]
    if _t is None:
        t=np.frombuffer(x[ro:ro+rs],dtype=np.uint8); d=t[:-3].astype(np.uint32)|t[1:-2].astype(np.uint32)<<8|t[2:-1].astype(np.uint32)<<16|t[3:].astype(np.uint32)<<24
        _t=(t,np.arange(len(d),dtype=np.int64)+va+4+d.astype(np.int32))
    code=[(va+int(i)-1,int(_t[0][i-1]),root(va+int(i))) for i in np.nonzero(_t[1]==g)[0]]
    q=struct.pack('<Q',0x140000000+g); o=-1; l=[]
    while (o:=x.find(q,o+1))>=0 and len(l)<12: l.append(next((o-r+v for vs,v,r_,r in S if r<=o<r+r_),0))
    return code,l
if __name__=='__main__':
    for a in sys.argv[1:]:
        m,_,v=a.partition(':'); g=int(v,16)
        if m=='r':
            c,l=refs(g); print('refs %X:'%g,[ '%X(%02x) in %s'%(p,b,f and '%X'%f[0]) for p,b,f in c][:30],'data',['%X'%q for q in l])
        elif m=='v': print('vtable %X'%g,rtti(g),[name(g+8*i) for i in range(12)])
        else: print('\n'.join(dis(g,m=='f')))
