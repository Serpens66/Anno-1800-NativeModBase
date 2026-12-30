"""Private diagnostic copy only. Run at workspace root, never ship this host."""
from pathlib import Path
import runpy
src=Path("Native/Documentation/out/fleet200-measure/src")
runpy.run_path("Native/ModDrafts/AnnoLos/tools/paired.py")
def patch(name,*pairs):
    p=src/name
    s=p.read_text()
    for a,b in pairs:
        if s.count(a)!=1: raise ValueError((name,a))
        s=s.replace(a,b)
    p.write_bytes(s.replace('\n','\r\n').encode())

# Only local telemetry. No decisions use a count, clock or test input.
decl='void LabHit(unsigned) noexcept;\n'
code=r"""
#include <Windows.h>
#include <cstring>
static LONG* labCounts;
void LabHit(unsigned slot) noexcept {
    if(labCounts && slot<32) InterlockedIncrement(labCounts+slot);
}
static void StartLab(const wchar_t* path) {
    HANDLE f=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return;
    HANDLE m=CreateFileMappingW(f,nullptr,PAGE_READWRITE,0,128,nullptr);
    CloseHandle(f);
    if(!m)return;
    labCounts=(LONG*)MapViewOfFile(m,FILE_MAP_WRITE,0,0,128);
    CloseHandle(m);
    if(labCounts){labCounts[31]=GetCurrentProcessId();labCounts[30]=0x3742414c;}
}
"""
patch('host.cpp',('void OpenPairedTrace(const wchar_t*);',code+'void OpenPairedTrace(const wchar_t*);'),
('    hostInfo.profile_id = profile->id;', '''    StartLab((directory / (L"lab-" + std::to_wstring(GetCurrentProcessId()) + L".bin")).c_str());
    hostInfo.profile_id = profile->id;'''),
('    const auto votes = policies.dispatch(event);','''    const auto votes = policies.dispatch(event);
    const char* names[]={NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
        NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_RESERVATION,NMB_CAP_IDLE_WINNER,NMB_CAP_AREA_ONLY_FIRE,NMB_CAP_MOVING_NOTIFICATION_TARGET};
    for(unsigned i=0;i<8;i++)if(std::strcmp(id,names[i])==0){
        LabHit(2*i+unsigned((votes & NMB_VOTE_DENY)!=0));
        break;
    }'''))
patch('combat_hooks.cpp',('struct PairRow {',decl+'struct PairRow {'),('&current.end, sizeof current.end);','&current.end, sizeof current.end); LabHit(16);'))
patch('module_parent_hooks.cpp',('namespace nmb',decl+'namespace nmb'),('if (candidate) out->identity = candidate;', 'LabHit(candidate ? 17 : 18); if (candidate) out->identity = candidate;'))
patch('blueprint_hooks.cpp',('namespace nmb {',decl+'namespace nmb {'),
('    originalDanger(attacker, vote & NMB_VOTE_DENY', '''    if(event.state_known) {
        const unsigned bucket = (event.state_flags & NMB_OBJECT_STATE_BLUEPRINT) ? 19u :
            event.state_flags==1 ? 21u : 23u;
        LabHit(bucket + unsigned(active!=0));
    }
    originalDanger(attacker, vote & NMB_VOTE_DENY'''))
