#include "offline_image.h"
#include "../profiles.h"
#include "../slot_ore_mode.h"
#include "../hook_diagnostics.h"
#include <MinHook.h>
#include <array>
#include <cstdio>

namespace {
using namespace nmb::slot_ore::mode;
int failures{}, checks{};
#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; std::printf("FAIL %u: %s\n", __LINE__, #expr); } } while (false)
template<class T> void put(unsigned char* base, size_t offset, T value) {
    std::memcpy(base+offset,&value,sizeof value);
}
void setSlot(size_t offset, void* value) {
    DWORD old{}, unused{};
    CHECK(VirtualProtect(image+offset,8,PAGE_READWRITE,&old));
    put(image,offset,value);
    CHECK(VirtualProtect(image+offset,8,old,&unused));
}
bool branch = true, forceZero{}, flipMode{};
void promotionFixture(void* setup) {
    auto* bytes = static_cast<unsigned char*>(setup);
    CHECK(!active());
    if (forceZero || (branch && !bytes[0x63])) promoting->sawZero = true;
    bytes[0x62] = bytes[0x63] ^ static_cast<uint8_t>(flipMode);
    bytes[0x63] = 0;
    std::memcpy(bytes+0x48,bytes+0x70,8);
}
uint64_t duringPump{};
uint8_t blockingFixture(void* loader,void*,void*,void*,uintptr_t,void*) {
    CHECK(!active());
    onPump(loader,image+sites.accept+0x2fe);
    CHECK(!active());
    put(static_cast<unsigned char*>(loader),0xc,1u);
    onPump(loader,image+sites.accept+0x2fe);
    duringPump = active();
    return 1;
}
void exercise() {
    // Fixture world has no sessions and an empty DLC validation tree.
    // The true acceptance routine still evaluates state, copies its pair
    // and publishes state 1. Only the blocking case uses a substitute.
    std::array<unsigned char,0x500> setup{}, meta{}, loader{}, tree{}, object{}, payload{}, callback{};
    put(meta.data(),0x298,tree.data());
    put(meta.data(),0x2d0,loader.data()+0x200);
    put(tree.data(),0,tree.data());
    tree[0x19]=1;
    put(object.data(),0x48,tree.data());
    void* pair[]{object.data(),nullptr};
    unsigned char blocking=0;
    setSlot(sites.setup,setup.data()+8);
    setSlot(sites.meta,meta.data()+8);
    setSlot(sites.meta-0x30,&blocking);
    const auto realAccept = accept;
    promote = promotionFixture;
    std::array<uintptr_t,200> frame{};
    auto attempt = [&](bool saved,uint64_t revision,uint8_t modeByte=0,bool correctFrame=true) {
        const auto depth = saved ? 0x100u : 0x530u;
        auto slot = reinterpret_cast<uintptr_t>(frame.data());
        put(setup.data(),0x70,revision);
        setup[0x63]=modeByte;
        onPromotion(setup.data(),image+(saved?sites.savedPromotion:sites.freshPromotion)+5,slot+depth);
        CHECK(!active());
        frame[depth/8]=reinterpret_cast<uintptr_t>(image)+(saved?sites.savedLoader:sites.freshLoader)+5;
        put(loader.data(),0xc,0u);
        return onAccept(loader.data(),loader.data()+0x10,pair,payload.data(),0,callback.data(),
                        image+(saved?sites.savedAccept:sites.freshAccept)+5,slot+(correctFrame?0:8));
    };
    CHECK(!active());
    CHECK(attempt(true,0x100000001)==1 && loader[0xc]==1 && active());
    CHECK(singlePlayer().id==active() && singlePlayer().path==Path::Saved);
    const uint64_t original=active();
    CHECK(original && attempt(false,0x200000001)==1 && active() && active()!=original);
    const auto next=active();
    CHECK(singlePlayer().id==next && singlePlayer().path==Path::Fresh);
    CHECK(departing(original) && !departing(next));
    setup[0x63]=1;
    CHECK(!departing(original));
    setup[0x63]=0;
    setup[0x62]=1;
    CHECK(!departing(original));
    setup[0x62]=0;
    put(loader.data(),0xc8,1u);
    CHECK(attempt(true,9)==0 && !loader[0xc] && active()==next);
    CHECK(!departing(original) && !departing(next));
    CHECK(singlePlayer().id==next && singlePlayer().path==Path::Fresh);
    put(loader.data(),0xc8,0u);
    CHECK(attempt(true,10,1)==1 && active() && selected.stamp.multiplayer==1);
    CHECK(!singlePlayer().id);
    const auto mp=active();
    CHECK(!departing(next));
    setup[0x62]=0;
    CHECK(!active());
    setup[0x62]=1;
    CHECK(active()==mp);
    put(setup.data(),0x70,uint64_t{11});
    CHECK(!active() && departing(mp));
    setup[0x63]=1;
    CHECK(!active() && departing(mp));
    CHECK(attempt(false,11,1)==1 && active() && active()!=mp && departing(mp));
    const auto freshMp=active();
    CHECK(attempt(true,12)==1 && active() && !departing(freshMp));
    forceZero=true;
    CHECK(attempt(true,13,1)==1 && !active());
    forceZero=false;
    flipMode=true;
    CHECK(attempt(true,14,1)==1 && !active());
    CHECK(attempt(false,15,0)==1 && !active());
    flipMode=false;
    CHECK(attempt(true,16,1,false)==1 && !active());
    for (auto value : {2,255}) CHECK(attempt(true,10,static_cast<uint8_t>(value))==1 && !active());
    CHECK(!departing(next));
    branch=false;
    CHECK(attempt(true,11)==1 && !active());
    branch=true;
    CHECK(attempt(false,12,0,false)==1 && !active());
    CHECK(attempt(false,13)==1 && active());
    put(setup.data(),0x70,0x10000000dull);
    CHECK(!active());
    const auto old = selected.id;
    CHECK(departing(old));
    setup[0x63]=1;
    CHECK(!departing(old));
    setup[0x63]=0;
    put(setup.data(),0x48,uint64_t{14});
    CHECK(!departing(old));
    put(setup.data(),0x48,uint64_t{13});
    put(setup.data(),0x70,uint64_t{13});
    setup[0x62]=1;
    CHECK(!active());
    setup[0x62]=0;
    setup[0x63]=1;
    CHECK(!active());
    setup[0x63]=0;
    accept=blockingFixture;
    CHECK(attempt(true,14)==1 && duringPump && active()==duringPump);
    CHECK(attempt(true,15,1)==1 && duringPump && active()==duringPump && selected.stamp.multiplayer);
    accept=realAccept;
    setSlot(sites.setup,nullptr);
    CHECK(!active());
    setSlot(sites.meta,nullptr);
    setSlot(sites.meta-0x30,nullptr);
}
}
int wmain(int argc, wchar_t** argv) {
    if (argc!=3) return 2;
    const bool steam = !std::wcscmp(argv[2],L"steam");
    if (!steam && std::wcscmp(argv[2],L"ubisoft")) return 2;
    nmb_test::OfflineImage mapped;
    if (!mapped.Load(argv[1],nmb::Profiles[steam?1:0].hash,true)) return 2;
    nmb::HookRegistry hooks;
    CHECK(!Prepare({mapped.base,64},steam,hooks));
    CHECK(!Prepare({mapped.base,mapped.size},!steam,hooks));
    CHECK(hooks.hooks().empty());
    CHECK(Prepare({mapped.base,mapped.size},steam,hooks));
    CHECK(hooks.hooks().size()==4);
    CHECK(MH_Initialize()==MH_OK);
    CHECK(hooks.create_all([](const nmb::HookSpec& spec) {
        if (MH_CreateHook(spec.target,spec.detour,spec.original)!=MH_OK) return false;
        const auto code = static_cast<unsigned char*>(*spec.original);
        void* resume{};
        std::memcpy(&resume,code+11,8);
        return !std::memcmp(code,spec.target,5) && code[5]==0xff && code[6]==0x25 &&
               resume==static_cast<unsigned char*>(spec.target)+5;
    }));
    if (failures) return 1;
    for (const auto& spec:hooks.hooks()) CHECK(MH_QueueEnableHook(spec.target)==MH_OK);
    CHECK(MH_ApplyQueued()==MH_OK);
    for (const auto& spec:hooks.hooks()) {
        nmb::HookPatch patch{spec};
        nmb::PatchBytes live{};
        CHECK(NmbMinHookGetPatch(spec.target,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size));
        CHECK(patch.address==spec.target && patch.size==5 && nmb::read_patch(patch,live)==nmb::PatchIntegrity::matching);
    }
    if (failures) return 1;
    nmb::deliveryEnabled.store(true);
    exercise();
    nmb::deliveryEnabled.store(false);
    std::printf("slot mode: %d checks, %d failed\n",checks,failures);
    return failures?1:0;
}
