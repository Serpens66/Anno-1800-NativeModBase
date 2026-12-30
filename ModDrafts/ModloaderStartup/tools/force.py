# force.py SECONDS MS   provokes the lost state 4 entry in the started test game without changing its code or data
# 1. Holds the mod.io worker for 200 ms once InitModio runs: InitModio then needs more than one manager update.
# 2. Suspends the main thread for MS as soon as the account check is sent: its answer arrives before the next update.
import sys,time,json,ctypes as C,probe as P
from ctypes import wintypes as W
k=P.k; k.OpenThread.restype=W.HANDLE
class T(C.Structure): _fields_=[('s',W.DWORD),('u',W.DWORD),('tid',W.DWORD),('pid',W.DWORD),('b',C.c_long),('d',C.c_long),('f',W.DWORD)]
def main_thread(pid):
    s=W.HANDLE(k.CreateToolhelp32Snapshot(4,0)); e=T(); e.s=C.sizeof(e); ok=k.Thread32First(s,C.byref(e)); best=None
    while ok:
        if e.pid==pid:
            h=k.OpenThread(0x42,False,e.tid)
            if h:
                f=[W.FILETIME() for _ in range(4)]; k.GetThreadTimes(W.HANDLE(h),*map(C.byref,f)); t=f[0].dwHighDateTime<<32|f[0].dwLowDateTime
                if best is None or t<best[0]: best=(t,h)
        ok=k.Thread32Next(s,C.byref(e))
    k.CloseHandle(s); return W.HANDLE(best[1])
def head(h,m,r):
    # first queued job of the FIFO (block map +188, map size +190, offset +198, count +1a0; two jobs per block)
    f=lambda a:int.from_bytes(r[a:a+8],'little')
    if not f(0x1a0): return 0
    b=P.q(h,f(0x188)+(f(0x198)>>1&f(0x190)-1)*8); return b and P.q(h,b+(f(0x198)&1)*8)
end=time.time()+float(sys.argv[1]); ms=int(sys.argv[2]); H={}; out={'forced':False}; th=None; nextscan=0
while time.time()<end and not out['forced'] and 'late' not in out:
    if time.time()>nextscan:
        nextscan=time.time()+.5
        for p in P.pids():
            if p in H: continue
            h=k.OpenProcess(0x410,False,p)
            if not h: continue
            h=W.HANDLE(h); m=(C.c_void_p*1)(); n=W.DWORD()
            if P.ps.EnumProcessModulesEx(h,m,C.sizeof(m),C.byref(n),3) and m[0]: H[p]=(h,m[0])
    fast=False
    for p,(h,b) in H.items():
        o=P.q(h,b+P.MGR)
        if not o: continue
        r=P.raw(h,o-8,0x1b0)
        if not r: continue
        st,pv=r[0x30],r[0x34]
        if st in(2,3): fast=True; th=th or main_thread(p); nextscan=end
        if st==3 and 'worker' not in out:
            t=P.q(h,int.from_bytes(r[0x70:0x78],'little')+8,4); w=t and k.OpenThread(2,False,t)
            if w:
                k.SuspendThread(W.HANDLE(w)); time.sleep(.2); z=P.raw(h,o-8,0x40); k.ResumeThread(W.HANDLE(w)); out['worker']=[z[0x30],z[0x34]]; continue
        if st>=4 and (pv==st or r[0x62]): out['late']=[st,pv,r[0x62]]; break
        if st==4:
            fast=True; j=head(h,o-8,r)
            f=j and P.raw(h,j+0x1f0,2)
            if f==b'\1\0':   # sent, not answered (InitModio itself is already 01 01)
                k.SuspendThread(th); r=P.raw(h,o-8,0x1b0); a=[r[0x30],r[0x34],r[0x62],P.raw(h,j+0x1f0,3).hex()]
                time.sleep(ms/1000); d=P.raw(h,j+0x1f0,3).hex(); k.ResumeThread(th)
                out.update(forced=True,before=a,job_after=d); break
    if not fast: time.sleep(.02)
print(json.dumps(out))
