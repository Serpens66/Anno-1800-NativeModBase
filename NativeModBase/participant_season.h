#pragma once
#include "participant_profile_xml.h"
#include <cstring>

namespace nmb::participant::profile_xml {
extern "C" void* ParticipantSplitEntry(const void*,void*,uintptr_t,int*);
extern "C" void* ParticipantSplitDispatch(const void*,void*,uintptr_t,int*,void*,uintptr_t);

// Only the two split returns in SeasonEffects have the live three-word
// mask in R13. Vanilla already cleared it and still owns the token.
inline bool supplySeason(uintptr_t image,bool steam,uintptr_t caller,void* mask,const void* token) noexcept {
    const auto offset=caller-image-(steam?0x23880f0:0x2384740);
    if((offset!=0x57f && offset!=0x6c9) || !mask || !token)return false;
    const auto id=ExtraProfileToken(token);
    if(id<170 || id>191)return false;
    auto last=static_cast<unsigned char*>(mask)+16;
    uint64_t bits;
    std::memcpy(&bits,last,sizeof bits);
    bits|=uint64_t{1}<<(id-128);
    std::memcpy(last,&bits,sizeof bits);
    return true;
}
}
