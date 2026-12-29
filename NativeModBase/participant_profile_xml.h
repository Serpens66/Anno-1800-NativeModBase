#pragma once
#include <array>
#include <atomic>
#include <cstdint>

extern "C" {
void QuestBuyerFallback();
extern void *QuestBuyerFallbackOriginal,*QuestBuyerWrite;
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
// IsChildOf and six XML fields. Exclude the archive's legacy text reader.
extern std::array<const void*,7> xmlReturns;
extern std::atomic_bool allowNames;
uint16_t parseXmlName(const void* token,uint16_t fallback);
}
