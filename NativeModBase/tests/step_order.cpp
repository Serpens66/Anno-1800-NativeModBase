/* Runs the original group job and the original closing check of both executables
   on synthetic sessions. The queue is replaced: it finishes a session at once,
   as a fast worker thread does. No game startup and no game thread runs. */
#include "offline_image.h"
#include "../profiles.h"
#include "../step_order.h"
#include <cstdio>

namespace so=nmb::step_order;
namespace {
unsigned checks=0, failures=0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n",__LINE__,#x); } } while(false)
alignas(16) unsigned char group[0x80], sessions[3][0x80], closing[0x40], worker[0x80];
void* list[4];
void(*check)(unsigned char*);
unsigned started, closed, early, updates, votes;
uint32_t vote;
NmbStepOrder seen;

void put(unsigned char* object,size_t offset,const void* value) { std::memcpy(object+offset,&value,sizeof value); }
void finish(unsigned char* session) { ++started; session[8]=1; check(group); }
void* queue(void*,unsigned,unsigned char* job,void*,uint64_t) {
    if (job!=closing) { finish(job); return nullptr; }
    ++closed;
    if (started<3) ++early;
    return nullptr;
}
void nothing(void*) {}
void update(unsigned char*) { ++updates; }
uint32_t decide(const char* id,const void* data,uint32_t size) noexcept {
    ++votes;
    CHECK(!std::strcmp(id,NMB_CAP_STEP_ORDER) && size==sizeof seen);
    std::memcpy(&seen,data,sizeof seen);
    SetLastError(1);
    return vote;
}
void redirect(unsigned char* target,void* to) {
    DWORD old=0;
    VirtualProtect(target,12,PAGE_EXECUTE_READWRITE,&old);
    target[0]=0x48; target[1]=0xb8;               // mov rax, to
    std::memcpy(target+2,&to,8);
    target[10]=0xff; target[11]=0xe0;             // jmp rax
    VirtualProtect(target,12,old,&old);
    FlushInstructionCache(GetCurrentProcess(),target,12);
}
unsigned char* callee(unsigned char* call) {
    int32_t distance=0;
    std::memcpy(&distance,call+1,4);
    return *call==0xe8 ? call+5+distance : nullptr;
}
}
int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 2;
    const bool steam=!std::wcscmp(argv[2],L"steam");
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam].hash)) return 2;
    CHECK(so::hooks(nullptr).empty() && !so::prepare(nullptr,!steam,image.base) && !so::prepare(nullptr,steam,nullptr));
    CHECK(so::prepare(nullptr,steam,image.base) && so::hooks(nullptr).size()==1);
    nmb::HookRegistry reserved;
    so::reserve(reserved,image.base,steam);
    CHECK(reserved.reservations().size()==1);

    const auto& at=so::addresses(steam);
    auto* const before=callee(image.base+at.group+0x12);
    auto* const submit=callee(image.base+at.group+0x53);
    if (!before || !submit || submit!=callee(image.base+at.check+0xa7)) { std::printf("calls differ\n"); return 1; }
    redirect(before,reinterpret_cast<void*>(&nothing));
    redirect(submit,reinterpret_cast<void*>(&queue));
    check=reinterpret_cast<void(*)(unsigned char*)>(image.base+at.check);
    const auto run=reinterpret_cast<void(*)(unsigned char*)>(image.base+at.group);
    so::updateOriginal=&update;
    so::dispatch=decide;

    put(group,0x10,list); put(group,0x18,list+4);
    put(group,0x40,closing); put(group,0x48,worker);
    list[0]=sessions[0]; list[1]=nullptr; list[2]=sessions[1]; list[3]=sessions[2];
    // One step as in the dispatcher. The displayed session starts last.
    const auto step=[&](unsigned shown) {
        started=closed=early=updates=votes=0;
        put(group,0x30,sessions[shown]);
        group[0x38]=0;                            // the group job arms it, replaced above
        so::updateHook(group);
        group[0x38]=1;
        run(group);
        sessions[shown][8]=0;
        finish(sessions[shown]);
    };
    const auto reset=[] { for (auto& session:sessions) session[8]=1; };

    // Vanilla: the first session closes the step, two others have not computed yet.
    vote=NMB_VOTE_NONE; nmb::deliveryEnabled=true;
    for (unsigned shown=0;shown<3;++shown) {
        reset(); step(shown);
        CHECK(started==3 && closed==1 && early==1 && updates==1 && votes==1);
        CHECK(seen.sessions==3 && seen.finished==3);
    }
    vote=NMB_VOTE_DENY;
    for (unsigned shown=0;shown<3;++shown) {
        reset(); SetLastError(77); step(shown);
        CHECK(GetLastError()==77);
        CHECK(started==3 && closed==1 && !early && updates==1 && votes==1);
    }
    // The marks themselves: all sessions, empty places are skipped, nothing else changes.
    reset(); sessions[1][8]=0; sessions[0][7]=sessions[0][9]=5;
    so::updateHook(group);
    CHECK(seen.sessions==3 && seen.finished==2 && !sessions[0][8] && !sessions[1][8] && !sessions[2][8]);
    CHECK(sessions[0][7]==5 && sessions[0][9]==5);
    // Hooks that are not active yet, and no session at all.
    nmb::deliveryEnabled=false; reset(); step(2);
    CHECK(early==1 && updates==1 && !votes);
    nmb::deliveryEnabled=true; votes=updates=0;
    put(group,0x18,list);
    so::updateHook(group);
    CHECK(updates==1 && !votes);

    std::printf("Step order (%s): %u passed, %u failed\n",steam?"steam":"ubisoft",checks-failures,failures);
    return failures?1:0;
}
