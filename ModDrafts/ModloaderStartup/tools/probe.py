# probe.py SECONDS [dump]   read-only sampling of the mod manager in the started game
# Prints one JSON line. Ends at state 4/5 (+pass flag) or after SECONDS.
import ctypes as C,sys,time,json,re,os
from ctypes import wintypes as W
k=C.WinDLL('kernel32',use_last_error=True); ps=C.WinDLL('psapi'); k.OpenProcess.restype=W.HANDLE; k.CreateToolhelp32Snapshot.restype=W.HANDLE
class E(C.Structure): _fields_=[('s',W.DWORD),('u',W.DWORD),('pid',W.DWORD),('h',C.c_size_t),('m',W.DWORD),('t',W.DWORD),('pp',W.DWORD),('p',C.c_long),('f',W.DWORD),('n',C.c_wchar*260)]
MGR=0x62d1520; GATE=0x62d1ce8; SDK=0x64086a8+0x94
def pids():
    s=W.HANDLE(k.CreateToolhelp32Snapshot(2,0)); e=E(); e.s=C.sizeof(e); o=[]; ok=k.Process32FirstW(s,C.byref(e))
    while ok:
        if e.n=='Anno1800.exe': o.append(e.pid)
        ok=k.Process32NextW(s,C.byref(e))
    k.CloseHandle(s); return o
def raw(h,a,n):
    b=C.create_string_buffer(n); g=C.c_size_t(); return b.raw if k.ReadProcessMemory(h,C.c_void_p(a),b,C.c_size_t(n),C.byref(g)) else None
def q(h,a,n=8):
    b=raw(h,a,n); return int.from_bytes(b,'little') if b else None
def text(h,a):
    b=raw(h,a,32)
    if not b: return '?'
    n=int.from_bytes(b[16:24],'little'); c=int.from_bytes(b[24:32],'little')
    s=b[:n] if c<16 else raw(h,int.from_bytes(b[:8],'little'),min(n,300)) or b'?'
    s=s.decode('utf8','replace')
    return 'authToken line' if 'authToken' in s else s      # never store the token
def hist(h,m):
    a,b=q(h,m+0x88-8),q(h,m+0x88)
    return [text(h,x) for x in range(a,b,0x20)] if a and b and 0<=b-a<0x20*3000 else []
def main():
    end=time.time()+float(sys.argv[1]); H={}; rows=[]; last=None; t0=None; hs=[]; done=None
    while time.time()<end:
        for p in pids():
            if p not in H:
                h=k.OpenProcess(0x410,False,p)
                if not h: continue
                h=W.HANDLE(h); m=(C.c_void_p*1)(); n=W.DWORD()
                if ps.EnumProcessModulesEx(h,m,C.sizeof(m),C.byref(n),3) and m[0]: H[p]=(h,m[0],time.time())
        for p,(h,b,t) in list(H.items()):
            o=q(h,b+MGR)
            if not o: continue
            m=o-8; r=raw(h,m,0x1b0)
            if not r: continue
            f=lambda a,n=4:int.from_bytes(r[a:a+n],'little')
            v=dict(pid=p,state=f(0x30),prev=f(0x34),loader=f(0x38),modio=f(0x3c),b60=r[0x60:0x6a].hex(),run=r[0x78],gate=bool(q(h,b+GATE)),sdk=q(h,b+SDK,4),jobs=f(0x1a0,8))
            if v!=last:
                last=v; rows.append((round(time.time()-t,2),v))
            hs=hist(h,m)
            if r[0x62] or v['state']==1: done=done or time.time()
        if done and time.time()-done>.3: break
        time.sleep(.03)
    return dict(ok=bool(done),pids={p:round(time.time()-x[2],1) for p,x in H.items()},rows=rows,hist=hs)
if __name__=='__main__': print(json.dumps(main()))
