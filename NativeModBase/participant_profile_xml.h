#pragma once
#include <atomic>
#include <cstdint>

extern "C" {
void ComputerFallback();
extern void *ComputerFallbackOriginal,*ComputerWrite;
void ProfileFallback();
extern void *ProfileFallbackOriginal,*ProfileWrite;
uint16_t ExtraProfileToken(const void* token) noexcept;
}

namespace nmb::participant::profile_xml {
using Parser=uint16_t(*)(const void*,uint16_t);
using Compare=int(*)(const void*,const char*);

// Bind once before installing any site. All original destinations
// must remain valid until all reader calls have drained.
extern Compare compareName;
extern Parser parseName;
extern const void* childReturn;
extern std::atomic_bool allowNames;
uint16_t parseChild(const void* token,uint16_t fallback);
}
