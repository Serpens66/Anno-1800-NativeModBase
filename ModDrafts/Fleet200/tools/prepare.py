from pathlib import Path
import sys
root=Path('Native/ModDrafts/Fleet200')
out=root/'out'
def put(p,t):p.write_bytes(t.replace('\n','\r\n').encode())
import shutil,zipfile,hashlib
build=Path('Native/Documentation/out/fleet200-measure')
src=build/'src'
if not src.exists():shutil.copytree('Native/NativeModBase',src,ignore=shutil.ignore_patterns('tests','.git','out'))
zipPath=build.parent/'nmb-ffi-input/libffi.zip'
assert hashlib.sha256(zipPath.read_bytes()).hexdigest()=='b3476d9f53efaa0ae5fbf0c55faa7281d0d902d984389255a4aa97591b9a6904'
if not (build/'libffi-3.4.8').exists():zipfile.ZipFile(zipPath).extractall(build)
p=src/'combat_hooks.cpp'
s=Path('Native/NativeModBase/combat_hooks.cpp').read_text('utf8')
def change(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
change('namespace nmb {','''struct Sample { unsigned long long at,dt,owner,target; unsigned kind,value; };
struct Trace { LONG count; unsigned padding; Sample samples[262144]; };
extern "C" { __declspec(dllexport) Trace FleetTrace{}; }
namespace nmb {''')
change('namespace reservation {','''// Single-player measurement copy only. No added game queries or callbacks.
void Record(unsigned kind,unsigned value,void* owner,void* target,LONGLONG at=0,LONGLONG dt=0) {
    auto i=static_cast<unsigned>(InterlockedIncrement(&FleetTrace.count)-1);
    if(i>=262144) return;
    auto id=[](void* o){return fire::Read<uint64_t>(o,anno1800::game::GameObject::identity.offset);};
    FleetTrace.samples[i]={static_cast<uint64_t>(at),static_cast<uint64_t>(dt),id(owner),id(target),kind,value};
}
bool Measure(HasLos fn,unsigned kind,void* victim,const float* pos,void* owner,void* target) {
    LARGE_INTEGER a{},b{};
    QueryPerformanceCounter(&a);
    const bool clear=fn(victim,pos,0,owner);
    QueryPerformanceCounter(&b);
    Record(kind,clear,owner,target,a.QuadPart,b.QuadPart-a.QuadPart);
    return clear;
}
namespace reservation {''')
change('if (sight(victim,position,0,owner))','if (Measure(sight,1,victim,position,owner,target))')
change('return Vote(NMB_CAP_FIRE_RESERVATION,&event,sizeof event)!=0;', '''const bool allow=Vote(NMB_CAP_FIRE_RESERVATION,&event,sizeof event)!=0;
    if(allow) Record(4,1,owner,target);
    return allow;''')
change('!victim || sight(victim,pos,0,owner)','!victim || Measure(sight,2,victim,pos,owner,winner)')
change('if (!sight(victim,pos,0,owner))','if (!Measure(sight,3,victim,pos,owner,best[i].object))')
change('return Vote(NMB_CAP_IDLE_WINNER,&event,sizeof event) ? best[i].object : winner;', '''if(!Vote(NMB_CAP_IDLE_WINNER,&event,sizeof event)) return winner;
        Record(remote?6:5,queries,owner,best[i].object);
        return best[i].object;''')
put(p,s)
