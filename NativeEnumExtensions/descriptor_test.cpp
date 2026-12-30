#include "fixed_enum_slots.h"
#include <string>
#include "module_parent_api.h"
#include "difficulty_api.h"
#include "fixed_world_test.h"

namespace {
// Independent expectations for the published XML spelling and position.
bool fixedNames() {
    using namespace nmb::fixed_slots;
    auto check=[](Range range,unsigned first,unsigned last,unsigned ordinal) {
        char name[9]{};
        if (range.firstOrdinal!=ordinal || range.count!=last-first+1 ||
            range.contains(first-1) || range.contains(last+1)) return false;
        for (auto number=first;number<=last;++number) {
            if (!range.contains(number) || !range.name(number-first,name) ||
                name!="Mod"+std::to_string(number)) return false;
        }
        return !range.name(range.count,name) && !name[0];
    };
    char shortName[5]{};
    return check(unique,21,109,38) && check(exclusive,21,65470,80) &&
        check(overlap,21,65529,26) && check(trees,11,246,20) &&
        check(items,21,41,43) && check(regions,4,27,8) && firstRegionId==12 &&
        check(festivals,1,7,25) && firstFestivalId==58 &&
        check(attacks,1,122,6) && check(attackables,1,27,5) &&
        check(questCategories,1,111,16) && check(trackerCategories,1,116,11) && check(bookCategories,1,115,11) &&
        check(popups,1,60,67) && firstPopupId==95 && check(difficulty,1,66,33) &&
        !unique.name(0,shortName) && !shortName[0];
}

enum Feature : unsigned { Parent=1, Types=2, Sockets=4, Trees=8, Items=16, Menus=32,
    Festivals=64, Popups=128, Difficulty=256, Battle=512, Quests=1024, Base=Parent|Types|Sockets|Trees|Items,
    Regional=Base|Menus, Independent=Popups|Battle|Quests, All=Regional|Festivals|Difficulty|Independent };
struct Group { const char* name; unsigned feature,required; };
constexpr Group groups[]{
    {"module-parent",Parent,Parent},
    {"unique-types",Types,Parent|Types},
    {"sockets",Sockets,Parent|Types|Sockets},
    {"trees",Trees,Parent|Types|Sockets|Trees},
    {"items",Items,Parent|Types|Sockets|Items},
    {"region-menus",Menus,Regional},
    {"festivals",Festivals,Festivals},
    {"popups",Popups,Popups},
    {"difficulty",Difficulty,Base|Difficulty},
    {"battle",Battle,Battle},
    {"quests",Quests,Quests}
};
NmbCapability caps[]{
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_MODULE_PARENT,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_UNIQUE_TYPES,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_SOCKETS,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_TREES,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_ITEMS,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_REGION_MENUS,NMB_ENUM_ARCHIVE_VERSION,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_FESTIVALS,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_POPUPS,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_DIFFICULTY,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_BATTLE,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_QUESTS,1,NMB_VOTE_NONE,0,0,nullptr}
};
unsigned active{},pending{},rejectIn{},rejectBit{Parent};
bool unexpectedRequest{},legacyOnly{},legacyId{},missingMenu{},missingFestivals{},missingQuests{};
const Group* group{};
uint64_t __cdecl Begin(const char* id) {
    if (group || !id) return 0;
    for (const auto& candidate:groups) {
        if (strcmp(id,candidate.name)) continue;
        if (candidate.feature==Menus && (active & Base)!=Base) unexpectedRequest=true;
        if (candidate.feature==Festivals && (active & Regional)!=Regional) unexpectedRequest=true;
        if (active & candidate.feature) return 0;
        group=&candidate;
        return candidate.feature;
    }
    unexpectedRequest=true;
    return 0;
}
int __cdecl Submit(int accepted) {
    // Every prerequisite must be subscribed in this group, not just elsewhere.
    const bool ok=group && accepted && pending==group->required;
    if (ok) active|=group->feature;
    group=nullptr;
    pending=0;
    return ok;
}
void __cdecl Log(const char*) {}
const NmbCapability* __cdecl Find(const char* id) {
    static const NmbCapability old{sizeof(NmbCapability),NMB_CAP_PREPARED,"enum.unique_type.dynamic.v1",1,NMB_VOTE_NONE,0,0,nullptr};
    if (legacyId && !strcmp(id,NMB_CAP_FIXED_UNIQUE_TYPES)) return &old;
    for (auto& cap:caps) {
        if (strcmp(id,cap.id)) continue;
        if (missingMenu && !strcmp(id,NMB_CAP_FIXED_REGION_MENUS)) return nullptr;
        if (missingFestivals && !strcmp(id,NMB_CAP_FIXED_FESTIVALS)) return nullptr;
        if (missingQuests && !strcmp(id,NMB_CAP_FIXED_QUESTS)) return nullptr;
        if (legacyOnly && &cap!=caps) return nullptr;
        return &cap;
    }
    // The menu capability does not require dynamic sources or the general archive.
    unexpectedRequest=true;
    return nullptr;
}
NmbPolicy menuPolicy{},difficultyPolicy{};
bool trackerDispatch() {
    if (!menuPolicy) return false;
    static unsigned calls;
    NmbTrackerState request{};
    request.header={sizeof request,1,NMB_ENUM_FIXED_MENU,0,1,1,0,0,nullptr,
        [](void* data,uint32_t bytes)->int {return ++calls==1 && !data && !bytes;},
        nullptr,
        [](const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count)->int {
            return ++calls==3 && !data && !bytes && !routes && !count;
        }};
    request.submit_bits=[](const uint8_t* bits,uint32_t count)->int {
        if (++calls!=2 || !bits || count!=15) return 0;
        for (unsigned i=0;i<count;++i) if (bits[i]) return 0;
        return 1;
    };
    NmbEvent event{sizeof event,sizeof request,NMB_CAP_FIXED_REGION_MENUS,1,&request};
    const auto ignored=[&] { return menuPolicy(&event,nullptr)==NMB_VOTE_NONE && !calls; };
    request.header.phase=NMB_ENUM_PIN;
    if (!ignored()) return false;
    request.header.phase=NMB_ENUM_FIXED_MENU;
    event.payload_size--;
    if (!ignored()) return false;
    event.payload_size++;
    request.header.size--;
    if (!ignored()) return false;
    request.header.size++;
    return menuPolicy(&event,nullptr)==NMB_VOTE_NONE && calls==3;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) {
    if (legacyId && !strcmp(id,NMB_CAP_FIXED_UNIQUE_TYPES)) { unexpectedRequest=true; return 0; }
    auto* found=Find(id);
    if (!found || !policy || !group || user) return 0;
    const unsigned bit=groups[found-caps].feature;
    if ((pending & bit) || (bit==rejectBit && rejectIn==group->feature)) return 0;
    if (policy(nullptr,user)!=NMB_VOTE_NONE) return 0;
    if (bit==Menus) menuPolicy=policy;
    if (bit==Difficulty) difficultyPolicy=policy;
    pending|=bit;
    return 1;
}
}
#include <Windows.h>
#include <cstring>

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 1;
    if (!fixedNames()) return 19;
    auto dll = LoadLibraryW(argv[1]);
    if (!dll) return 2;
    auto entry = GetProcAddress(dll, "NativeModDescribe");
    if (!entry) return 3;
    NmbDescribe describe{};
    static_assert(sizeof(describe) == sizeof(entry));
    std::memcpy(&describe, &entry, sizeof(entry));
    const auto* mod = describe();
    if (!mod || mod != describe() || mod->size != sizeof(NmbModule) || mod->reserved) return 4;
    if (!mod->id || std::strcmp(mod->id, "serp.nativeenumextensions") || !mod->version) return 5;
    if (mod->min_abi > NMB_ABI_VERSION || mod->max_abi < NMB_ABI_VERSION) return 6;
    if (!mod->init || mod->init(nullptr)) return 7;
    NmbApiWithDifficulty extended{};
    auto& incomplete=extended.prefix.prefix.prefix.prefix.base;
    incomplete.size = sizeof(incomplete);
    incomplete.version = NMB_ABI_VERSION;
    if (mod->init(&incomplete)) return 8;
    incomplete.find_capability=Find;
    incomplete.subscribe=Subscribe;
    incomplete.begin_group=Begin;
    incomplete.submit_group=Submit;
    incomplete.log=Log;
    auto check=[&](unsigned expected) {
        active=0;
        return mod->init(&incomplete)==int(expected!=0) && active==expected && !pending && !group &&
            !unexpectedRequest;
    };
    // Legacy hosts can lack all fixed capabilities. A rejected family descriptor leaves popups independent.
    legacyOnly=true;
    if (!check(Parent)) return 9;
    legacyOnly=false;
    legacyId=true;
    if (!check(Parent|Independent)) return 16;
    legacyId=false;
    if (!check(All^Difficulty)) return 21;
    incomplete.size=sizeof extended;
    incomplete.activation_state=[]() -> uint32_t { return NMB_CAP_ACTIVE; };
    incomplete.group_status=[](uint64_t) -> uint32_t { return NMB_GROUP_ACTIVE; };
    NmbDifficultyApiV1 table{sizeof table,NMB_DIFFICULTY_VERSION,
        [](int32_t,NmbDifficultyResult*) -> int { return 0; }};
    extended.difficulty=&table;
    missingMenu=true;
    if (!check(Base|Difficulty|Independent)) return 17;
    missingMenu=false;
    missingFestivals=true;
    if (!check(Regional|Difficulty|Independent)) return 20;
    missingFestivals=false;
    missingQuests=true;
    if (!check(All^Quests)) return 24;
    missingQuests=false;
    constexpr unsigned fallback[]{Independent,Parent|Independent,Parent|Types|Independent,
        (Base^Trees)|Independent,(Base^Items)|Independent,Base|Difficulty|Independent,
        Regional|Difficulty|Independent,All^Popups,All^Difficulty,All^Battle,All^Quests};
    static_assert(sizeof(fallback)/sizeof(*fallback)==sizeof(caps)/sizeof(*caps));
    for (auto& cap:caps) {
        const auto index=&cap-caps;
        cap.state=NMB_CAP_UNAVAILABLE;
        if (!check(fallback[index])) return 10;
        cap.state=NMB_CAP_PREPARED;
        const auto version=cap.payload_version;
        cap.payload_version=version+1;
        if (!check(fallback[index])) return 11;
        cap.payload_version=version;
        cap.allowed_votes=NMB_VOTE_DENY;
        if (!check(fallback[index])) return 12;
        cap.allowed_votes=NMB_VOTE_NONE;
        rejectBit=groups[index].feature;
        rejectIn=groups[index].feature;
        if (!check(fallback[index])) return 13;
        rejectIn=0;
    }
    // A refusal inside the optional group must leave all earlier groups intact.
    rejectIn=Menus;
    for (const auto& dependency:groups) {
        if (!(dependency.feature & Regional)) continue;
        rejectBit=dependency.feature;
        if (!check(Base|Difficulty|Independent)) return 18;
    }
    rejectIn=0;
    rejectIn=Difficulty;
    for (const auto& dependency:groups) {
        if (!(dependency.feature & Base)) continue;
        rejectBit=dependency.feature;
        if (!check(All^Difficulty)) return 22;
    }
    rejectIn=0;
    // A standalone quest request succeeds even without the shared XML readers' other clients.
    for (auto& cap:caps) if (strcmp(cap.id,NMB_CAP_FIXED_QUESTS)) cap.state=NMB_CAP_UNAVAILABLE;
    if (!check(Quests)) return 23;
    for (auto& cap:caps) cap.state=NMB_CAP_PREPARED;
    if (!check(All)) return 14;
    if (!trackerDispatch()) return 25;
    if (!world_test::run(menuPolicy,difficultyPolicy)) return 26;
    return mod->init(&incomplete)==0 && active==All && !group && !pending && !unexpectedRequest ? 0 : 15;
}
