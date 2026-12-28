#include "participant_profile_read.h"
#include <mutex>

namespace nmb::participant {
ProfileReaders readers;

void ProfileReaders::bind(const void* owner,const ProfileTable& table) {
    std::unique_lock lock(mutex_);
    owner_=owner;
    table_=table;
}

void ProfileReaders::unbind(const void* owner) {
    std::unique_lock lock(mutex_);
    if (owner_==owner) owner_=nullptr;
}

bool ProfileReaders::read(const void* owner,uint16_t id,ProfileFlags& out) noexcept {
    std::shared_lock lock(mutex_);
    if (!owner || owner!=owner_) return false;
    const auto row=table_.find(id);
    if (!row || !row->present) return false;
    out=*row;
    return true;
}
}

extern "C" {
void *HostileOwnerOriginal{},*HostileOwnerNext{};
void *HostileOriginal[3]{},*HostileNext[4]{};
bool HostileProfile(void* owner,uint16_t id,bool excludePirates) noexcept {
    nmb::participant::ProfileFlags flags;
    return nmb::participant::readers.read(owner,id,flags) && (!excludePirates || !flags.pirate);
}

void *PirateGateOriginal[2]{},*PirateGateApply[2]{},*PirateGateSkip[2]{};
bool MatchesPirateProfile(void* owner,uint16_t id,bool pirate) noexcept {
    nmb::participant::ProfileFlags flags;
    // Absent profiles must skip both actions, including the non-pirate one.
    return nmb::participant::readers.read(owner,id,flags) && flags.pirate==pirate;
}

void *VirtualOriginal[6]{},*VirtualNext[6]{};
void *SecondPartyOriginal{},*SecondPartyNext{};

void *RosterOriginal{},*RosterBranch{},*ProgressOriginal{},*ProgressLookup{},*IncidentProgressOriginal{},*IncidentAdvance{};
void *RelationAdmitOriginal{},*RelationProfileOriginal{},*RelationLookup{},*RelationCheck{},*RelationAdvance{};
void *SelectionOriginal{},*SelectionPirate{},*SelectionThird{},*SelectionAppend{},*SelectionAdvance{};

void* SelectProfile(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    if (!nmb::participant::readers.read(owner,id,flags)) return SelectionAdvance;
    if (flags.pirate) return SelectionPirate;
    if (flags.thirdParty) return SelectionThird;
    return flags.secondParty?SelectionAppend:SelectionAdvance;
}

bool IsSecondParty(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    return nmb::participant::readers.read(owner,id,flags) && flags.secondParty;
}

bool IsVirtualParticipant(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    // All six branches skip their calls when set. Never consult Neutral
    // for an extra ID while the matching profile cache is unavailable.
    return !nmb::participant::readers.read(owner,id,flags) || flags.virtualParticipant;
}
}
