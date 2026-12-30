"""Private paired trial only. Generate a separate host using the pinned offline build inputs."""
from pathlib import Path
import hashlib,shutil,zipfile
build=Path("Native/Documentation/out/fleet200-measure")
src=build/"src"
source=Path("Native/NativeModBase")
assert not build.exists()
assert hashlib.sha256((source/'combat_hooks.cpp').read_bytes()).hexdigest()=='b986a9e2f56d0db28d83be1bc7b2635160b669ac98af4fc81a6617da51ad9b9d'
zipPath=build.parent/'nmb-ffi-input/libffi.zip'
assert hashlib.sha256(zipPath.read_bytes()).hexdigest()=='b3476d9f53efaa0ae5fbf0c55faa7281d0d902d984389255a4aa97591b9a6904'
shutil.copytree(source,src,ignore=shutil.ignore_patterns('tests','.git','out'))
zipfile.ZipFile(zipPath).extractall(build)
def change(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
def put(p,t):p.write_bytes(t.replace('\n','\r\n').encode())
p=src/'host.cpp'
s=p.read_text()
change('#include "api.h"','''#include "api.h"
void OpenPairedTrace(const wchar_t*);''')
change('    hostInfo.profile_id = profile->id;', '''    OpenPairedTrace((directory / (L"paired-" + std::to_wstring(GetCurrentProcessId()) + L".bin")).c_str());
    hostInfo.profile_id = profile->id;''')
put(p,s)
p=src/'combat_hooks.cpp'
s=p.read_text()
change('namespace nmb {','''// Single run, process lifetime. No file writes in the decision path.
struct PairRow { LONG ready; unsigned step; uint64_t owner,target; unsigned kind,value; };
struct PairTrace { unsigned magic,version; LONG count; unsigned pid; PairRow rows[262144]; };
static_assert(sizeof(PairRow)==32 && offsetof(PairTrace,rows)==16);
static PairTrace* paired{};
void OpenPairedTrace(const wchar_t* path) {
    auto f=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return;
    auto map=CreateFileMappingW(f,nullptr,PAGE_READWRITE,0,sizeof(PairTrace),nullptr);
    CloseHandle(f);
    if(!map) return;
    paired=static_cast<PairTrace*>(MapViewOfFile(map,FILE_MAP_WRITE,0,0,sizeof(PairTrace)));
    CloseHandle(map);
    if(paired) { paired->pid=GetCurrentProcessId(); paired->version=1; paired->magic=0x32534f4c; }
}
namespace nmb {''')
change('unsigned char* clockSlot{};', '''unsigned char* clockSlot{};
void Note(unsigned step,void* a,void* b,unsigned kind,unsigned value) noexcept {
    if(!paired || !a || !b) return;
    const auto index=static_cast<unsigned>(InterlockedIncrement(&paired->count)-1);
    if(index>=262144) return;
    auto& r=paired->rows[index];
    r.step=step;
    r.owner=fire::Read<uint64_t>(a,anno1800::game::GameObject::identity.offset);
    r.target=fire::Read<uint64_t>(b,anno1800::game::GameObject::identity.offset);
    r.kind=kind; r.value=value;
    InterlockedExchange(&r.ready,static_cast<LONG>(index+1));
}''')
change('if ((13u*id + nextIndex(clock))%12u)', 'const auto step=nextIndex(clock);\n    if ((13u*id + step)%12u)')
change('if (sight(victim,position,0,owner)) return false;', '''const bool visible=sight(victim,position,0,owner);
    Note(step,owner,target,1,visible);
    if (visible) return false;''')
change('return Vote(NMB_CAP_FIRE_RESERVATION,&event,sizeof event)!=0;', '''const bool release=Vote(NMB_CAP_FIRE_RESERVATION,&event,sizeof event)!=0;
    Note(step,owner,target,4,release);
    return release;''')
change('    const float distanceToWinner=distance(winner);', '''    // Same audited read-only native scheduling index as reservation. Zero is not synthetic.
    auto* observedClock=reservation::clockSlot ? Read<void*>(reservation::clockSlot,0) : nullptr;
    auto note=[&](void* obj,unsigned kind,unsigned value) {
        if(observedClock && reservation::nextIndex)
            reservation::Note(reservation::nextIndex(observedClock),owner,obj,kind,value);
    };
    const float distanceToWinner=distance(winner);''')
change('if (!victim || sight(victim,pos,0,owner)) return winner;', '''if (!victim) return winner;
        const bool visible=sight(victim,pos,0,owner);
        note(winner,2,visible);
        if(visible) return winner;''')
change('if (!sight(victim,pos,0,owner)) continue;', '''const bool visible=sight(victim,pos,0,owner);
        note(best[i].object,3,visible);
        if(!visible) continue;''')
change('return Vote(NMB_CAP_IDLE_WINNER,&event,sizeof event) ? best[i].object : winner;', '''const bool accept=Vote(NMB_CAP_IDLE_WINNER,&event,sizeof event)!=0;
        note(best[i].object,remote?6:5,accept);
        return accept ? best[i].object : winner;''')
put(p,s)
