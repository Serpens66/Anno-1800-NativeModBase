#pragma once
#include "hook_registry.h"
#include <Windows.h>
#include <array>

extern "C" BOOL WINAPI NmbMinHookGetPatch(void* target, const void** address, unsigned char* expected,
    size_t capacity, size_t* size);

namespace nmb {
template<size_t N>
inline bool matches_bytes(const void* address,const unsigned char (&expected)[N]) noexcept {
    unsigned char live[N];
    SIZE_T size=0;
    return ReadProcessMemory(GetCurrentProcess(),address,live,N,&size) && size==N
        && std::memcmp(live,expected,N)==0;
}

using PatchBytes = std::array<unsigned char, 7>; // Near jump and optional entry short jump.

struct HookPatch {
    HookSpec spec;
    const void* address = nullptr;
    PatchBytes expected{};
    size_t size = 0;
};

enum class PatchIntegrity { matching, changed, unreadable };

inline PatchIntegrity read_patch(const HookPatch& patch, PatchBytes& live) noexcept {
    SIZE_T size = 0;
    if (!patch.size || patch.size > live.size()
        || !ReadProcessMemory(GetCurrentProcess(), patch.address, live.data(), patch.size, &size)
        || size != patch.size)
        return PatchIntegrity::unreadable;
    return std::memcmp(live.data(), patch.expected.data(), patch.size) == 0
        ? PatchIntegrity::matching : PatchIntegrity::changed;
}
} // namespace nmb
