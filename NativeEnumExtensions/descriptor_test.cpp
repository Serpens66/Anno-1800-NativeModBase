#include "unique_types_api.h"
#include "module_parent_api.h"

namespace {
NmbCapability cap{sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_UNIQUE_TYPES,1,NMB_VOTE_NONE,0,0,nullptr};
NmbCapability parent{sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_MODULE_PARENT,1,NMB_VOTE_NONE,0,0,nullptr};
unsigned active{}, pending{};
bool rejectSharedParent{};
const char* group{};
uint64_t __cdecl Begin(const char* id) {
    if (group || !id || (strcmp(id,"module-parent") && strcmp(id,"unique-types"))) return 0;
    group=id;
    return 1;
}
int __cdecl Submit(int accepted) {
    // Each group owns its subscriptions. The extension requires both capabilities.
    const unsigned feature = group && !strcmp(group,"module-parent") ? 1u : 2u;
    const bool ok=group && accepted && pending==(feature | 1u) && !(active & feature);
    if (ok) active|=feature;
    group=nullptr;
    pending=0;
    return ok;
}
void __cdecl Log(const char*) {}
const NmbCapability* __cdecl Find(const char* id) {
    if (!strcmp(id,NMB_CAP_MODULE_PARENT)) return &parent;
    return strcmp(id,NMB_CAP_UNIQUE_TYPES) ? nullptr : &cap;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) {
    if (!Find(id) || !policy || user || policy(nullptr,nullptr)!=NMB_VOTE_NONE) return 0;
    const bool isParent=Find(id)==&parent;
    if (!group || (pending & (isParent ? 1u : 2u))) return 0;
    if (rejectSharedParent && isParent && !strcmp(group,"unique-types")) return 0;
    pending|=isParent ? 1u : 2u;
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
        return mod->init(&incomplete)==int(expected!=0) && active==expected && !pending && !group;
    };
    parent.state=NMB_CAP_UNAVAILABLE;
    if (!check(0)) return 9;
    parent.state=NMB_CAP_PREPARED;
    parent.payload_version=2;
    if (!check(0)) return 10;
    parent.payload_version=1;
    cap.state=NMB_CAP_UNAVAILABLE;
    if (!check(1)) return 11;
    cap.state=NMB_CAP_PREPARED;
    cap.payload_version=2;
    if (!check(1)) return 12;
    cap.payload_version=1;
    rejectSharedParent=true;
    if (!check(1)) return 15;
    rejectSharedParent=false;
    if (!check(3)) return 13;
    return mod->init(&incomplete)==0 && active==3 && !group ? 0 : 14;
}
