import zipfile,glob,re,os,sys,time,struct   # old2.py [Documents/Anno 1800]
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'desync.py')).read().split("for s in ('h','c'):")[0])
for z in sorted(glob.glob((sys.argv[1] if len(sys.argv)>1 else os.path.expanduser('~/Documents/Anno 1800'))+'/desync/*/*.zip'),key=os.path.getmtime):
    x=zipfile.ZipFile(z).read('report.bin'); open('old.tmp','wb').write(x); rec,tail,o,n,_=load('old.tmp')
    base=0
    for q in rec:
        if any(d.lower().startswith(b'anno1800') and d.endswith(b'.exe') for i,d in q[2]):
            c=[struct.unpack('<Q',d)[0] for i,d in q[2] if len(d)==8]; base=next((v for v in c if v>>40==0x7f),0)
    print('##',time.strftime('%Y-%m-%d',time.localtime(os.path.getmtime(z))),hex(base),'zuletzt',[ (hex(i),struct.unpack('<q',d)[0]) for i,d in tail if len(d)==8])
    s='';cnt=0
    for k,q in enumerate(rec):
        d=dict(q[2]); v=list(d.values())
        if not v or b'.cpp(' not in v[0]: continue
        a=txt(v[0]); t=txt(v[1]) if len(v)>1 else ''
        if 'NextStep' in a: s=t
        if 'AddTrack:' in a or 'BuildGameObject' in a:
            st=next((y for y in dict(rec[k+1][2]).values() if len(y)==256),b'\0'*256)
            w=['%X'%(y-base) for y in struct.unpack('<32Q',st) if 0<y-base<0x1a057000]; cnt+=1
            if cnt<25: print('  ',s,a[-40:].strip(),t[:75],'NAECHSTER SCHRITT' if '333FAC' in w else 'ABSCHLUSSJOB' if '1F6E6D9' in w else w[:7])
os.remove('old.tmp')
