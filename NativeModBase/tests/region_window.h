#pragma once
#include "../region_building_readers.h"
#include <new>

// Private image only. Keep the resident cell until the test process exits.
template<class Window=nmb::region::bounds::SearchWindow>
inline Window* testWindow(unsigned char* base) {
    const auto origin=reinterpret_cast<uintptr_t>(base);
    for (auto p=origin+0x1a060000;p<origin+0x7fff0000;p+=65536) {
        auto* mem=VirtualAlloc(reinterpret_cast<void*>(p),sizeof(Window),
                               MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if (mem) return new(mem) Window;
    }
    return nullptr;
}
