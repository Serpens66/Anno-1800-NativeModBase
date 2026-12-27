#include "unique_types_api.h"
#include "module_parent_api.h"

namespace {
enum Feature : unsigned { Parent=1, Types=2, Sockets=4, Trees=8, Items=16, All=31 };
struct Group { const char* name; unsigned feature,required; };
constexpr Group groups[]{
    {"module-parent",Parent,Parent},
    {"unique-types",Types,Parent|Types},
    {"sockets",Sockets,Parent|Types|Sockets},
    {"trees",Trees,Parent|Types|Sockets|Trees},
    {"items",Items,Parent|Types|Sockets|Items}
};
NmbCapability caps[]{
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_MODULE_PARENT,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_UNIQUE_TYPES,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_SOCKETS,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_TREES,1,NMB_VOTE_NONE,0,0,nullptr},
    {sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_FIXED_ITEMS,1,NMB_VOTE_NONE,0,0,nullptr}
};
unsigned active{},pending{},rejectParentIn{};
bool unexpectedRequest{},legacyOnly{},legacyId{};
const Group* group{};
uint64_t __cdecl Begin(const char* id) {
    if (group || !id) return 0;
    for (const auto& candidate:groups) {
        if (strcmp(id,candidate.name)) continue;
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
        if (legacyOnly && &cap!=caps) return nullptr;
        return &cap;
    }
    // A fixed module must never ask for dynamic sources or an archive.
    unexpectedRequest=true;
    return nullptr;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) {
    if (legacyId && !strcmp(id,NMB_CAP_FIXED_UNIQUE_TYPES)) { unexpectedRequest=true; return 0; }
    auto* found=Find(id);
    if (!found || !policy || !group || user) return 0;
    const unsigned bit=groups[found-caps].feature;
    if ((pending & bit) || (bit==Parent && rejectParentIn==group->feature)) return 0;
    if (policy(nullptr,user)!=NMB_VOTE_NONE) return 0;
    pending|=bit;
    return 1;
}
}
#include <Windows.h>
#include <cstring>

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 1;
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
    NmbApi incomplete{};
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
    // Missing fixed capabilities and a mismatched legacy descriptor must both leave only stock parents.
    legacyOnly=true;
    if (!check(Parent)) return 9;
    legacyOnly=false;
    legacyId=true;
    if (!check(Parent)) return 16;
    legacyId=false;
    constexpr unsigned fallback[]{0,Parent,Parent|Types,All^Trees,All^Items};
    for (auto& cap:caps) {
        const auto index=&cap-caps;
        cap.state=NMB_CAP_UNAVAILABLE;
        if (!check(fallback[index])) return 10;
        cap.state=NMB_CAP_PREPARED;
        cap.payload_version=2;
        if (!check(fallback[index])) return 11;
        cap.payload_version=1;
        cap.allowed_votes=NMB_VOTE_DENY;
        if (!check(fallback[index])) return 12;
        cap.allowed_votes=NMB_VOTE_NONE;
        rejectParentIn=groups[index].feature;
        if (!check(fallback[index])) return 13;
        rejectParentIn=0;
    }
    if (!check(All)) return 14;
    return mod->init(&incomplete)==0 && active==All && !group && !pending && !unexpectedRequest ? 0 : 15;
}
