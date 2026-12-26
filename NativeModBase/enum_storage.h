#pragma once
#include <windows.h>
#include <cstdint>

namespace nmb::enum_storage {
// Both the image-relative tables and RIP-relative data cells must fit in
// a signed displacement. Keep the existing host window beyond the image.
inline void* allocate(const void* image,size_t size) noexcept {
    const auto origin=reinterpret_cast<uintptr_t>(image);
    if (!origin || !size || origin>UINTPTR_MAX-0x7fff0000) return nullptr;
    for (auto p=origin+0x1a060000;p<origin+0x7fff0000;) {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof m)) break;
        if (m.State==MEM_FREE) {
            if (auto result=VirtualAlloc(reinterpret_cast<void*>(p),size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE))
                return result;
        }
        auto next=(reinterpret_cast<uintptr_t>(m.BaseAddress)+m.RegionSize+65535)&~uintptr_t(65535);
        if (next<=p) break;
        p=next;
    }
    return nullptr;
}
}
