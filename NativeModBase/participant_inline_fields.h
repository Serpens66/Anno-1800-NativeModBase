#pragma once
#include "participant_profile_xml.h"
#include <cstddef>
#include <cstring>
#include <iterator>

namespace nmb::participant::profile_xml {
enum class FieldBase : uint8_t { rbx,rsi,rdi,r12,r13,r14 };
struct InlineFrame {
    void* bases[6];
    uintptr_t caller;
};
extern "C" unsigned char ParticipantTextEntry(void*,const char*,void*);
extern "C" unsigned char ParticipantTextDispatch(void*,const char*,void*,const InlineFrame*);
static_assert(offsetof(InlineFrame,caller)==48 && sizeof(InlineFrame)==56);
struct InlineField {
    uint32_t ubisoft,steam;
    FieldBase source;
    uint16_t offset;
    const char* key;
};
inline constexpr InlineField inlineFields[]{
    {0x2047cca,0x204b67a,FieldBase::r13,0x14,"ParticipantTarget"},
    {0x2048966,0x204c316,FieldBase::r13,0x16,"AffectedParticipant"},
    {0x2049521,0x204ced1,FieldBase::r13,0x12,"NewParticipantID"},
    {0x204ad41,0x204e6f1,FieldBase::rbx,0x12,"DiscoverSourceParticipant"},
    {0x204ae80,0x204e830,FieldBase::rbx,0x14,"DiscoverTargetParticipant"},
    {0x204cbaa,0x205055a,FieldBase::rsi,0x14,"DiplomaticSourceParticipant"},
    {0x204ccf5,0x20506a5,FieldBase::rsi,0x18,"DiplomaticTargetParticipant"},
    {0x204d6a4,0x2051054,FieldBase::rdi,0x12,"ForceRelationSourceParticipant"},
    {0x204d7e6,0x2051196,FieldBase::rdi,0x14,"ForceRelationTargetParticipant"},
    {0x204e758,0x2052108,FieldBase::r13,0x10,"NewIslandOwner"},
    {0x20551c3,0x2058b73,FieldBase::r13,0x18,"NewOwner"},
    {0x2056730,0x205a0e0,FieldBase::rdi,0x2a,"SpecifyParticipant"},
    {0x205732e,0x205acde,FieldBase::rsi,0x2a,"Owner"},
    {0x205746f,0x205ae1f,FieldBase::rsi,0x2e,"VisualSpawnOwner"},
    {0x208eae7,0x2092497,FieldBase::r13,0x10,"AIParticipantID"},
    {0x2096004,0x20999b4,FieldBase::rsi,0x12,"SourceParticipant2"},
    {0x209615d,0x2099b0d,FieldBase::rsi,0x16,"TargetParticipant2"},
    {0x20ae90a,0x20b22ba,FieldBase::r13,0x40,"ParticipantMessageArcheType"},
    {0x2104f88,0x2108938,FieldBase::r14,0x10,"TraderParticipant"},
    {0x2145c55,0x2149605,FieldBase::rsi,0x16,"Participant_chl"},
    {0x214a53b,0x214deeb,FieldBase::r13,0x10,"InGameParticipant"},
    {0x214dbf0,0x21515a0,FieldBase::r13,0x22,"PrebuiltObjectOwner"},
    {0x214eb9f,0x215254f,FieldBase::rdi,0x34,"ObjectOwner"},
    {0x214ee39,0x21527e9,FieldBase::rdi,0x3a,"VisualObjectOwner"},
    {0x214f6de,0x215308e,FieldBase::rbx,0x14,"HPTargetOwner"},
    {0x2151abe,0x215546e,FieldBase::rsi,0x38,"CheckedParticipant"},
    {0x216baf8,0x216f4a8,FieldBase::r13,0x10,"BuyerParticipant"},
    {0x2173a1d,0x21773cd,FieldBase::rbx,0x1a,"TargetOwnerParticipant"},
    {0x2173b77,0x2177527,FieldBase::rbx,0x1e,"ShipOwnerParticipant"},
    {0x2174123,0x2177ad3,FieldBase::rdi,0x20,"ShipOwner"},
    {0x21744e1,0x2177e91,FieldBase::r13,0x12,"ShipyardOwner"},
    {0x21d06b3,0x21d4063,FieldBase::r13,0x0,"Participant"},
    {0x21d86f9,0x21dc0a9,FieldBase::rbx,0x0,"Participant"},
    {0x21f8702,0x21fc0b2,FieldBase::rsi,0x150,"Captain"},
    {0x223f323,0x2242cd3,FieldBase::r13,0x0,"Owner"},
    {0x22a9863,0x22ad213,FieldBase::r13,0x0,"ParticipantID"},
    {0x22ac3db,0x22afd8b,FieldBase::rbx,0x10,"ParticipantSource"},
    {0x22ae521,0x22b1ed1,FieldBase::r13,0x12,"OwnerMatched"},
    {0x22f5e07,0x22f97b7,FieldBase::r12,0x24c,"EditorProfile"},
    {0x22fb2a0,0x22fec50,FieldBase::rsi,0x62,"DefaultParticipant"},
    {0x22fc445,0x22ffdf5,FieldBase::rbx,0x1e,"ObjectParticipantID"},
    {0x22fead8,0x2302488,FieldBase::rbx,0x26,"Owner"},
    {0x22fec21,0x23025d1,FieldBase::rbx,0x2a,"VisualOwner"},
    {0x2300519,0x2303ec9,FieldBase::r13,0x4,"PortraitParticipant"},
    {0x230efe3,0x2312993,FieldBase::rdi,0x28,"VisitorParticipant"},
    {0x2310145,0x2313af5,FieldBase::rbx,0x1e,"TargetParticipantID"},
    {0x231d54a,0x2320efa,FieldBase::rsi,0xe,"RequiredReputationParticipant"},
    {0x231f3a1,0x2322d51,FieldBase::rdi,0x12,"SourceParticipant"},
    {0x231f4f9,0x2322ea9,FieldBase::rdi,0x16,"TargetParticipant"},
    {0x232f652,0x2333002,FieldBase::rdi,0x198,"PopulationParticipant"},
    {0x232f695,0x2333045,FieldBase::rdi,0x19a,"PopulationAtWorkParticipant"},
    {0x2339321,0x233ccd1,FieldBase::r14,0x2c,"ParticipantID"},
    {0x233a45c,0x233de0c,FieldBase::r14,0xa4,"IsChildOf"},
    {0x2340e91,0x2344841,FieldBase::r13,0x0,"ReputationParticipant"},
    {0x2355327,0x2358cd7,FieldBase::rbx,0x24,"ThirdPartyParticipant"},
    {0x236908f,0x236ca3f,FieldBase::r12,0x208,"PaMSyArchetype"},
    {0x2377988,0x237b338,FieldBase::r14,0x24,"ItemTraderParticipant"},
    {0x2377abf,0x237b46f,FieldBase::rdi,0x26,"ItemGiver"}
};

static_assert([]{
    for(size_t n=1;n<std::size(inlineFields);++n){
        if(inlineFields[n-1].ubisoft>=inlineFields[n].ubisoft ||
           inlineFields[n-1].steam>=inlineFields[n].steam)return false;
    }
    return true;
}());

// Only successful XML reads whose next instruction loads the inherited
// WORD. The original loop still handles [NONE], stock names and cleanup.
inline bool supplyInline(uintptr_t image,bool steam,const unsigned char* reader,const char* key,
                         const void* token,const InlineFrame& frame) noexcept {
    const auto pc=frame.caller-image;
    if(pc<inlineFields[0].ubisoft || pc>inlineFields[std::size(inlineFields)-1].steam || !key || !token)return false;
    if(!allowNames.load(std::memory_order_acquire))return false;
    for(const auto& site:inlineFields){
        auto ret=steam?site.steam:site.ubisoft;
        if(ret<pc)continue;
        if(ret!=pc || !reader || !reader[0x91] || std::strcmp(key,site.key))return false;
        auto object=frame.bases[static_cast<unsigned>(site.source)];
        if(!object)return false;
        auto id=ExtraProfileToken(token);
        if(!id)return false;
        std::memcpy(static_cast<unsigned char*>(object)+site.offset,&id,sizeof id);
        return true;
    }
    return false;
}
}
