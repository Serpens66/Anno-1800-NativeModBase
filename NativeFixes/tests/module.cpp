/* Consumer verification uses only exported SDK headers and a mock host C API;
   no host implementation, private adapter, MinHook or native game code links. */
#include "module_api.h"
#include "blueprint_api.h"
#include "combat_api.h"
#include "notify_api.h"
#include <Windows.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstring>
#include <cstdio>

namespace {
struct Subscription { const char* id; NmbPolicy policy; void* user; };
std::vector<Subscription> subscriptions;
const NmbHostInfo info{sizeof info,NMB_ABI_VERSION,"fixture","test","fixture-only","test",0,0};
const NmbHostInfo* __cdecl Host() { return &info; }
uint32_t __cdecl Count() { return 7; }
const NmbCapability* __cdecl Cap(const char* id) {
    static const char* ids[]{NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
        NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_TARGET,NMB_CAP_ORDERED_TARGET,NMB_CAP_MOVING_NOTIFICATION_TARGET};
    static NmbCapability caps[7]{};
    for(size_t i=0;i<7;++i) {
        caps[i]={sizeof(NmbCapability),NMB_CAP_PREPARED,ids[i],1,NMB_VOTE_DENY,0,0,"scalar fixture"};
        if(id && !std::strcmp(id,ids[i])) return &caps[i];
    }
    return nullptr;
}
const NmbCapability* __cdecl At(uint32_t index) {
    static const char* ids[]{NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
        NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_TARGET,NMB_CAP_ORDERED_TARGET,NMB_CAP_MOVING_NOTIFICATION_TARGET};
    return index<7?Cap(ids[index]):nullptr;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) { subscriptions.push_back({id,policy,user}); return 1; }
void __cdecl Log(const char*) {}
uint32_t __cdecl State() { return NMB_CAP_PREPARED; }
}
int wmain(int argc,wchar_t**argv) {
    if(argc!=2) return 2;
    try {
        wchar_t image[32768];if(!GetModuleFileNameW(nullptr,image,32768)) return 2;
        const auto dir=std::filesystem::path(image).parent_path()/(L"consumer-sdk-"+std::to_wstring(GetCurrentProcessId()));
        std::filesystem::create_directory(dir);
        const auto dll=dir/L"Consumer.dll";
        std::filesystem::copy_file(argv[1],dll);
        std::ofstream config(dir/L"Consumer.ini",std::ios::binary);
        config<<"[Fixes]\r\nBlueprint=1\r\nStatusChains=1\r\nLineOfSight=1\r\nNotificationIdentity=1\r\nFlakTargeting=0\r\n";
        config.close();if(!config) return 2;
        const auto library=LoadLibraryW(dll.c_str());if(!library) return 2;
        const auto describe=reinterpret_cast<NmbDescribe>(GetProcAddress(library,"NativeModDescribe"));
        const auto* module=describe?describe():nullptr;
        const NmbApi api{sizeof api,NMB_ABI_VERSION,Host,Count,At,Cap,Subscribe,Log,State};
        if(!module || module->size<sizeof(NmbModule) || !module->init || module->init(&api)!=1 || subscriptions.size()!=6) return 1;
        NmbTargetEligibility facts{sizeof facts,1,NMB_OBJECT_STATE_BLUEPRINT,1,7,0};
        NmbEvent event{sizeof event,sizeof facts,NMB_CAP_TARGET_ELIGIBILITY,1,&facts};
        for(const auto& subscription:subscriptions) if(!std::strcmp(subscription.id,event.capability)) {
            if(subscription.policy(&event,subscription.user)!=NMB_VOTE_DENY) return 1;
            facts.state_flags=1;
            if(subscription.policy(&event,subscription.user)!=NMB_VOTE_NONE) return 1;
        }
        std::puts("PASS real consumer DLL registers and executes through SDK-only mock host");
        return 0;
    } catch(...) {return 2;}
}
