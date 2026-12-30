/* Runs the two original call instructions of both executables into the hook.
   The senders are replaced, no message is built and no game thread runs. */
#include "offline_image.h"
#include "../profiles.h"
#include "../loading_pause.h"
#include <cstdio>

namespace lp=nmb::loading_pause;
namespace {
unsigned checks=0, failures=0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n",__LINE__,#x); } } while(false)
unsigned single, multi, events;
uint32_t vote, stage;
unsigned char manager[0x60], setup[0x80], *received;

void menu(unsigned char* object) { ++single; received=object; }
void paused(unsigned char* object) { ++multi; received=object; }
uint32_t decide(const char* id,const void* data,uint32_t size) noexcept {
    NmbLoadingPause seen{};
    ++events;
    CHECK(!std::strcmp(id,NMB_CAP_LOADING_PAUSE) && size==sizeof seen);
    std::memcpy(&seen,data,sizeof seen);
    CHECK(seen.size==sizeof seen);
    stage=seen.stage;
    SetLastError(1);
    return vote;
}
void write(unsigned char* target,const void* bytes,size_t size) {
    DWORD old=0;
    VirtualProtect(target,size,PAGE_EXECUTE_READWRITE,&old);
    std::memcpy(target,bytes,size);
    VirtualProtect(target,size,old,&old);
    FlushInstructionCache(GetCurrentProcess(),target,size);
}
// Turns the surroundings of one call into a function: reserve stack, call, return.
void(*isolate(unsigned char* call))(unsigned char*) {
    constexpr unsigned char before[]{0x48,0x83,0xec,0x28}, after[]{0x48,0x83,0xc4,0x28,0xc3};
    write(call-4,before,sizeof before);
    write(call+5,after,sizeof after);
    return reinterpret_cast<void(*)(unsigned char*)>(call-4);
}
}
int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 2;
    const bool steam=!std::wcscmp(argv[2],L"steam");
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam].hash)) return 2;
    CHECK(lp::hooks(nullptr).empty() && !lp::prepare(nullptr,!steam,image.base) && !lp::prepare(nullptr,steam,nullptr));
    CHECK(lp::prepare(nullptr,steam,image.base) && lp::hooks(nullptr).size()==1);
    nmb::HookRegistry reserved;
    lp::reserve(reserved,image.base,steam);
    CHECK(reserved.reservations().size()==1);

    const auto& at=lp::addresses(steam);
    CHECK(lp::pausedSend==reinterpret_cast<lp::Send>(image.base+at.paused));
    // Another menu, it must stay single player only. Its call is taken from the image as well.
    constexpr unsigned Other[]{0x34c9bc,0x34fcac};
    CHECK(nmb::enum_sources::direct(image.base,Other[steam],at.menu));
    const auto screen=isolate(image.base+at.screen), loader=isolate(image.base+at.loader), other=isolate(image.base+Other[steam]);
    unsigned char jump[12]{0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};
    void* const hook=lp::hooks(nullptr)[0].detour;
    std::memcpy(jump+2,&hook,sizeof hook);
    write(image.base+at.menu,jump,sizeof jump);
    lp::menuOriginal=&menu; lp::pausedSend=&paused; lp::dispatch=decide;

    unsigned char* pointer=setup+8;
    write(image.base+at.setup,&pointer,sizeof pointer);
    const auto call=[&](void(*from)(unsigned char*),bool online) {
        setup[0x62]=online; single=multi=events=0; stage=0; received=nullptr;
        SetLastError(77);
        from(manager);
        CHECK(received==manager && GetLastError()==77 && single+multi==1);
    };
    nmb::deliveryEnabled=true;
    for (const auto decision:{NMB_VOTE_NONE,NMB_VOTE_DENY}) {
        vote=decision;
        call(screen,true);  CHECK(events==1 && stage==NMB_LOADING_PAUSE_SCREEN && multi==unsigned(decision==NMB_VOTE_DENY));
        call(loader,true);  CHECK(events==1 && stage==NMB_LOADING_PAUSE_LOADER && multi==unsigned(decision==NMB_VOTE_DENY));
        call(other,true);   CHECK(!events && single);
        call(screen,false); CHECK(!events && single);
        call(loader,false); CHECK(!events && single);
    }
    nmb::deliveryEnabled=false;
    call(screen,true); CHECK(!events && single);
    nmb::deliveryEnabled=true;
    pointer=nullptr;
    write(image.base+at.setup,&pointer,sizeof pointer);
    call(screen,true); CHECK(!events && single);

    std::printf("Loading pause (%s): %u passed, %u failed\n",steam?"steam":"ubisoft",checks-failures,failures);
    return failures?1:0;
}
