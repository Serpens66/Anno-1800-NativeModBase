#pragma once
#include "participant_profiles.h"

extern "C" {
void ProfileAdmit();
void ProfileFlag();
extern void *ProfileAdmitOriginal,*ProfileFlagOriginal,*ProfileAdvance;
unsigned char* ProfileSlot(void* cache,uint16_t id,bool write) noexcept;
}

namespace nmb::participant {
// Private offline binding. The owner must keep both sites installed for
// the entire synchronous call. The native GUID map is mutated in place.
class ProfileBuild {
    static constexpr unsigned stride=169;
    static_assert(candidates.firstOrdinal==stride+1 && candidates.count<=stride);
    inline static thread_local ProfileBuild* current_{};
    ProfileBuild* const previous_=current_;
    void* const cache_;
    // Original stores are spaced by one full stock participant table.
    unsigned char flags_[3*stride+candidates.count]{};
    bool present_[candidates.count]{};
    uint16_t pending_{};
    bool failed_{};

    explicit ProfileBuild(void* cache) noexcept : cache_(cache) { current_=this; }
    ~ProfileBuild() { current_=previous_; }
    ProfileBuild(const ProfileBuild&)=delete;
    friend unsigned char* ::ProfileSlot(void*,uint16_t,bool) noexcept;
public:
    using Builder=void(*)(void*);
    static bool run(void* cache,Builder produce,bool admitEnabled,bool flagEnabled,ProfileTable& result);
};
}
