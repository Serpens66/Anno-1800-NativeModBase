// Fresh test process. No game image, installer, live hooks or player data.
#include "policies.h"
#include "profiles.h"
#include "save_data_codec.h"
#include "unique_types_api.h"
#include "module_parent_api.h"
#include "difficulty_api.h"
#include "blueprint_api.h"
#include "combat_api.h"
#include "notify_api.h"
#include "mod_pass_api.h"
#include "step_order_api.h"
#include "loading_pause_api.h"
#include "takeover_api.h"
#include "fixed_world_test.h"
#include <Windows.h>
#include <set>
#include <string_view>

namespace {
constexpr char E[]="serp.nativeenumextensions", F[]="serp.nativefixes", L[]="serp.luaext";
std::vector<NmbCapability> caps;
nmb::Policies policies{caps};
NmbHostInfo info{};
uint32_t activation=NMB_CAP_PREPARED;
bool partial{};
std::set<std::string> luaRequests;
constexpr const char* enumCaps[]{
    NMB_CAP_MODULE_PARENT,NMB_CAP_FIXED_UNIQUE_TYPES,NMB_CAP_FIXED_SOCKETS,NMB_CAP_FIXED_TREES,
    NMB_CAP_FIXED_ITEMS,NMB_CAP_FIXED_REGION_MENUS,NMB_CAP_FIXED_FESTIVALS,NMB_CAP_FIXED_POPUPS,
    NMB_CAP_FIXED_DIFFICULTY,NMB_CAP_FIXED_BATTLE,NMB_CAP_FIXED_QUESTS};
constexpr const char* fixCaps[]{
    NMB_CAP_TARGET_ELIGIBILITY,NMB_CAP_OBJECT_STRENGTH,NMB_CAP_DANGER_ACTIVATION,
    NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_MOVING_NOTIFICATION_TARGET,NMB_CAP_FIRST_MOD_PASS,
    NMB_CAP_STEP_ORDER,NMB_CAP_LOADING_PAUSE,NMB_CAP_TAKEOVER_BUILDINGS,NMB_CAP_TAKEOVER_MODULES};

#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr,"interop:%d: %s\n",__LINE__,#x); return 1; } } while(false)

uint32_t deliver(const NmbEvent* event,void*) {
    bool clean=false;
    const auto votes=policies.dispatch(*event,&clean);
    return clean ? votes : uint32_t(NMB_VOTE_DENY);
}

int records() {
    using namespace world_test;
    using namespace nmb::save_data;
    REQUIRE(run(deliver,deliver));
    // Wrap an independent, small mixed world for the multi-provider check.
    DifficultyChoices choices{};
    choices[0]=2;
    choices[65]=1;
    TrackerRows flags{};
    flags[1][0]=1;
    RegionMenu menu{};
    menu.left.push_back({90000,1});
    std::vector<SavedMenu> rows{{1,12,menu}};
    Bytes own;
    REQUIRE(EncodeFixedRecord(choices,rows,flags,own)==Status::Ok);
    const Records others{{"lab.a",{42,{1,0,3}}},{"lab.z",{8,{4,5}}}};
    auto expected=others;
    expected[E]={1,own};
    Bytes bytes;
    Records read;
    REQUIRE(Encode(expected,bytes) && Decode(bytes,read) && read==expected);
    REQUIRE(track(deliver,read.at(E).bytes,0,true));
    flags[0][14]=8;
    REQUIRE(EncodeFixedRecord(choices,rows,flags,own)==Status::Ok && output==own);
    read.at(E).bytes=output;
    REQUIRE(Encode(read,bytes));
    Records final;
    REQUIRE(Decode(bytes,final) && final==read && load(deliver,final.at(E).bytes) && loaded==choices);
    final.erase(E);
    REQUIRE(final==others);
    bytes.pop_back();
    REQUIRE(!Decode(bytes,final) && final==others);
    return 0;
}

// LuaExtension submits generic descriptors. Model only host registration and
// rejection here. The separate LuaExtension collision test checks physical sites.
int external(const NmbDetour* d) {
    auto g=policies.current_group();
    if (!g || g->owner!=L || !d || d->size!=sizeof *d || !d->id || !d->sha256 ||
        std::strcmp(d->sha256,info.executable_sha256) || !luaRequests.insert(d->id).second) return 0;
    return !(partial && g->id=="owner-events") && policies.external();
}

void unavailable(const char* id) {
    for (auto& cap:caps) if (!std::strcmp(id,cap.id)) cap.state=NMB_CAP_UNAVAILABLE;
}
}

int wmain(int argc,wchar_t** argv) {
    REQUIRE(argc==7);
    const auto& profile=nmb::Profiles[std::wstring_view(argv[1])==L"steam"];
    info={sizeof info,NMB_ABI_VERSION,"lab",profile.id,profile.hash,profile.version,0,0};
    const std::wstring_view order=argv[2], fault=argv[3];
    partial=fault==L"partial";
    const bool late=fault==L"late";
    for (auto cap:enumCaps) caps.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,cap,1,NMB_VOTE_NONE});
    for (auto cap:fixCaps) caps.push_back({sizeof(NmbCapability),NMB_CAP_PREPARED,cap,1,NMB_VOTE_DENY});
    if (partial) {
        unavailable(NMB_CAP_FIXED_QUESTS);
        unavailable(NMB_CAP_DANGER_ACTIVATION);
    }

    NmbDifficultyApiV1 table{sizeof table,NMB_DIFFICULTY_VERSION,
        [](int32_t,NmbDifficultyResult*) -> int { return 0; }};
    NmbApiWithDifficulty extended{};
    extended.difficulty=&table;
    auto& api=extended.prefix.prefix.prefix.prefix.base;
    api.size=sizeof extended;
    api.version=NMB_ABI_VERSION;
    api.host_info=[]() -> const NmbHostInfo* { return &info; };
    api.activation_state=[](){return activation;};
    api.capability_count=[](){return uint32_t(caps.size());};
    api.capability_at=[](uint32_t i) -> const NmbCapability* { return i<caps.size()?&caps[i]:nullptr; };
    api.find_capability=[](const char* id){return policies.find(id);};
    api.subscribe=[](const char* id,NmbPolicy p,void* u)->int{return policies.subscribe(id,p,u);};
    api.log=[](const char* msg){std::puts(msg);};
    api.begin_group=[](const char* id)->uint64_t{return policies.begin_group(id)?policies.groups().size():0;};
    api.submit_group=[](int ok)->int{return policies.submit_group(ok==1);};
    api.group_status=[](uint64_t n)->uint32_t{return n && n<=policies.groups().size()?
        policies.groups()[n-1]->state.load():uint32_t(NMB_GROUP_REJECTED);};
    api.add_detour=external;
    const auto rollback=[&](wchar_t id){return fault.starts_with(L"rollback") && fault.back()==id;};
    const auto present=[&](wchar_t id){return order.find(id)!=order.npos && !rollback(id);};
    size_t expectedRequests=0;
    for (auto key:order) {
        if (key==L'-') continue;
        const auto dll=LoadLibraryW(argv[key==L'E'?4:key==L'F'?5:6]);
        REQUIRE(dll);
        auto entry=GetProcAddress(dll,"NativeModDescribe");
        NmbDescribe describe{};
        std::memcpy(&describe,&entry,sizeof describe);
        REQUIRE(describe);
        const auto mod=describe();
        REQUIRE(mod && mod->size>=sizeof(NmbModule) && mod->id && mod->init &&
                mod->min_abi<=api.version && mod->max_abi>=api.version && !mod->reserved);
        REQUIRE(!std::strcmp(mod->id,key==L'E'?E:key==L'F'?F:L));
        REQUIRE(mod->version);
        std::printf("%s %s\n",mod->id,mod->version);
        if (key==L'L') {
            // 0.17.1 adds a second request to share-event without adding a group.
            expectedRequests=std::strcmp(mod->version,"0.17.0") ? 36 : 35;
        }
        REQUIRE(policies.begin(mod->id) && mod->init(&api));
        REQUIRE(policies.finish(!rollback(key))==!rollback(key));
        if (!rollback(key)) REQUIRE(!policies.begin(mod->id));
    }
    if (late) {
        unavailable(NMB_CAP_FIXED_BATTLE);
        unavailable(NMB_CAP_CHAIN_REPLACEMENT);
        for (auto& g:policies.groups()) if (g->owner==L && g->id=="share-event") g->reject("test");
    }
    policies.reject_unavailable();
    policies.publish();
    activation=NMB_CAP_ACTIVE;
    REQUIRE(!policies.begin("too.late"));
    std::map<std::string,int> active;
    for (auto& g:policies.groups()) {
        if (g->owner==L && present(L'L')) {
            REQUIRE(g->active()==!((partial && g->id=="owner-events") || (late && g->id=="share-event")));
        }
        if (g->active()) ++active[g->owner];
        else std::printf("inactive %s %s\n",g->owner.c_str(),g->id.c_str());
    }
    REQUIRE(active[E]==(present(L'E')?11-partial-late:0));
    REQUIRE(active[F]==(present(L'F')?8-partial-late:0));
    REQUIRE(active[L]==(present(L'L')?29-partial-late:0));
    REQUIRE(luaRequests.size()==expectedRequests);
    for (auto id:enumCaps) {
        const auto enabled=present(L'E') && !(partial && !std::strcmp(id,NMB_CAP_FIXED_QUESTS))
            && !(late && !std::strcmp(id,NMB_CAP_FIXED_BATTLE));
        REQUIRE(policies.wants(id)==enabled);
    }
    for (auto id:fixCaps) {
        const auto enabled=present(L'F') && !(partial && (!std::strcmp(id,NMB_CAP_TARGET_ELIGIBILITY) ||
            !std::strcmp(id,NMB_CAP_OBJECT_STRENGTH) || !std::strcmp(id,NMB_CAP_DANGER_ACTIVATION)))
            && !(late && !std::strcmp(id,NMB_CAP_CHAIN_REPLACEMENT));
        REQUIRE(policies.wants(id)==enabled);
    }
    if (present(L'E')) REQUIRE(!records());
    REQUIRE(!policies.faults());
    return 0;
}
