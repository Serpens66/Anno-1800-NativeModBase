#include "participant_profile_read.h"
#include <mutex>

namespace nmb::participant {
ProfileReaders readers;

void ProfileReaders::bind(const void* owner,const ProfileTable& table,
                          std::shared_ptr<const void> generation,Ready ready) {
    std::unique_lock lock(mutex_);
    if (bool(generation)!=bool(ready) || (ready && !ready(generation.get(),owner))) return;
    generation_=std::move(generation);
    ready_=ready;
    owner_=owner;
    table_=table;
}

void ProfileReaders::unbind(const void* owner) {
    std::unique_lock lock(mutex_);
    if (owner_==owner) {
        owner_=nullptr;
        generation_.reset();
        ready_=nullptr;
    }
}

bool ProfileReaders::read(const void* owner,uint16_t id,ProfileFlags& out) noexcept {
    std::shared_lock lock(mutex_);
    if (!owner || owner!=owner_) return false;
    const auto row=table_.find(id);
    if (!row || !row->present || (ready_ && !ready_(generation_.get(),owner))) return false;
    out=*row;
    return true;
}
}

extern "C" {
#ifdef NMB_ENUM_CITY_NAMES_TRIAL
// Shared assembler also checks these return sites. Keep them unbound
// until the corresponding consumers are installed in the joint host.
void *ThreatReturn{},*PartyRemovalReturn{},*PartyValueReturn{},*PurchaseReturn{},*NegotiationReturns[2]{};
#endif
void *HostileOwnerOriginal{},*HostileOwnerNext{};
void *HostileOriginal[3]{},*HostileNext[4]{};
bool HostileProfile(void* owner,uint16_t id,bool excludePirates) noexcept {
    nmb::participant::ProfileFlags flags;
    return nmb::participant::readers.read(owner,id,flags) && (!excludePirates || !flags.pirate);
}

void *PartyValueOriginal[2]{},*PartyValueLookup[2]{};
void *PartyOfferOriginal{},*PartyOfferNext{},*PartyOfferReturn{};
void *PartyPeerOriginal{},*PartyPeerNext{},*PartyPeerReturn{};
void *PartyActionReturn[4]{};
void *PartyTagOriginal{},*PartyTagBranch{},*PartyTagLookupOriginal{},*PartyTagLookupNext{},*PartyTagReturn{};
void *PartyRefreshOriginal[2]{},*PartyRefreshLookup[2]{};
void *PartyEventOriginal[2]{},*PartyEventAllow[2]{},*PartyEventSkip[2]{};
bool MatchesPartyEvent(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    // The intermediate stock predicate accepts only players 0..7.
    return nmb::participant::readers.read(owner,id,flags) && (flags.secondParty || flags.pirate);
}

void *PartyScopeOriginal[4]{},*PartyScopeNext[4]{},*PartyScopeStop[2]{},*PartyScopeReturn[3]{};
void *UnlockSelectorOriginal{},*UnlockSelectorBranch[3]{};
void *UnlockQueryNext[3]{},*UnlockQueryReturn[2]{};
void *EconomyLoadOriginal{},*EconomyLoadBranch[2]{};
void *EconomyCreateOriginal[3]{},*EconomyCreateBranch[3]{},*EconomyCreateCache{},*EconomyCreateDefaultsNext{},*EconomyCreateGuidNext{},*EconomyCreateGuidReturn{};
void *EconomyReadNext[3]{},*EconomyReadReturn[3]{};
void *PartyTotalsOriginal{},*PartyTotalsAccept{},*PartyTotalsAdvance{},*PartyTotalsCompare{};
void *SecondRouteOriginal[2]{},*SecondRouteAllow[2]{},*SecondRouteCheck[2]{},*SecondRouteReject[2]{};
unsigned SecondPartyRoute(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    if (!nmb::participant::readers.read(owner,id,flags)) return 0;
    return flags.secondParty?2u:1u;
}

void *SecondGateOriginal[2]{},*SecondGateBranch[2]{};
bool IsNonSecondOwner(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    // The inverse predicate must also reject an unbound or absent row.
    return nmb::participant::readers.read(owner,id,flags) && !flags.secondParty;
}

void *ThirdOriginal[3]{},*ThirdAllow[3]{},*ThirdCheck[3]{},*ThirdReject[3]{};
unsigned ThirdPartyRoute(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    if (!nmb::participant::readers.read(owner,id,flags)) return 0;
    return flags.thirdParty?2u:1u;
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

void *PartyDispatchOriginal{},*PartyDispatchAccept{},*PartyDispatchNext{};
void *FightPresenceNext[6]{};
void *ScopeStatusOriginal{},*ScopeStatusNext{},*ScopeStatusReturn{};
void *ScopeDisplayOriginal{},*ScopeDisplayNext{};
void *StateRowOriginal{},*StateRowNext{};
void *IteratedRoleOriginal{},*IteratedRoleNext{};
void *DropAreaOriginal{},*DropAreaNext{},*DropSourceOriginal{},*DropSourceNext{};
void *ObjectRoleOriginal{},*ObjectRoleNext{},*ListRoleOriginal{},*ListRoleNext{},*ListRoleReturn{};
void *EventRoleOriginal[3]{},*EventRoleNext[3]{};
void *QuestBuyerGuidReturn{},*PurchaseGuidReturn{},*PurchaseStatsReturn[6]{},*PurchaseStatsNext{};
void *AreaCodeOriginal{},*AreaCodeNext{},*AreaCodeDefault{},*AreaCodeReturn{};
void *CallbackRoleOriginal{},*CallbackRoleNext{};
void *IslandRoleOriginal{},*IslandRoleNext{},*RewardRoleOriginal{},*RewardRoleNext{};
void *TakeoverOriginal[9]{},*TakeoverNext[9]{};
void *MilitaryReturn[3]{},*MilitaryPirateOriginal{},*MilitaryPirateNext{};
void *ScopeListOriginal{},*ScopeListNext{},*ScopeListSkip{};
void *ConditionRoleOriginal[3]{},*ConditionRoleNext[3]{};
void *SessionRoleOriginal[2]{},*SessionRoleNext[2]{};
void *PirateListOriginal[2]{},*PirateListCopy{},*PirateListSkip{};
void *StageRoleOriginal{},*StageRolePlayers{},*StageRoleIndividual{};
void *ThirdAreaOriginal{},*ThirdAreaLookup{},*ThirdAreaSkip{};
void *ThirdActionOriginal{},*ThirdActionLookup{},*ThirdActionSkip{};
void *ThirdOwnerOriginal{},*ThirdOwnerStore{};
void *ThirdSetOriginal{},*ThirdSetInsert{},*ThirdSetDone{};
void *SelectionDirectoryOriginal{},*SelectionDirectoryLookup{},*SelectionDirectorySkip{},*SelectionDirectoryGame{};
void *SelectionKeyOriginal{},*SelectionKeyStore{},*SelectionKeySkip{};
void *SelectionGridOriginal{},*SelectionGridLookup{},*SelectionGridAdvance{};
void *SelectionRowOriginal[2]{},*SelectionRowBranch[2][4]{};
unsigned SelectionRowKind(void* owner,uint16_t id) noexcept {
    nmb::participant::ProfileFlags flags;
    if (!nmb::participant::readers.read(owner,id,flags)) return 0;
    return flags.pirate?1u:flags.thirdParty?2u:3u;
}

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
