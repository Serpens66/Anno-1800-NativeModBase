#include "unique_types_api.h"

namespace {
NmbCapability cap{sizeof(NmbCapability),NMB_CAP_PREPARED,NMB_CAP_UNIQUE_TYPES,1,NMB_VOTE_NONE,0,0,nullptr};
int calls{};
const NmbCapability* __cdecl Find(const char* id) {
    return strcmp(id,NMB_CAP_UNIQUE_TYPES) ? nullptr : &cap;
}
int __cdecl Subscribe(const char* id,NmbPolicy policy,void* user) {
    if (!Find(id) || !policy || user || policy(nullptr,nullptr)!=NMB_VOTE_NONE) return 0;
    return ++calls==1;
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
    cap.state=NMB_CAP_UNAVAILABLE;
    if (mod->init(&incomplete) || calls) return 9;
    cap.state=NMB_CAP_PREPARED;
    cap.payload_version=2;
    if (mod->init(&incomplete) || calls) return 10;
    cap.payload_version=1;
    if (mod->init(&incomplete)!=1 || calls!=1) return 11;
    return mod->init(&incomplete)==0 && calls==2 ? 0 : 12;
}
