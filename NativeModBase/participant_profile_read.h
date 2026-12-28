#pragma once
#include "participant_profiles.h"
#include <shared_mutex>

extern "C" {
void HostileOwner();
extern void *HostileOwnerOriginal,*HostileOwnerNext;
void HostileLoop();
void HostileFilter();
void HostileObject();
extern void *HostileOriginal[3],*HostileNext[4];
bool HostileProfile(void* owner,uint16_t id,bool excludePirates) noexcept;
void PartyValueTarget();
void PartyValueSource();
extern void *PartyValueOriginal[2],*PartyValueLookup[2];
void PartyOfferPeer();
extern void *PartyOfferOriginal,*PartyOfferNext,*PartyOfferReturn;
void PartyActionPeer();
extern void *PartyPeerOriginal,*PartyPeerNext,*PartyPeerReturn;
extern void *PartyActionReturn[4];
void PartyTagFilter();
void PartyTagLookup();
extern void *PartyTagOriginal,*PartyTagBranch,*PartyTagLookupOriginal,*PartyTagLookupNext,*PartyTagReturn;
void PartyRefreshOwner();
void PartyRefreshLink();
extern void *PartyRefreshOriginal[2],*PartyRefreshLookup[2];
void PartyEventCreate();
void PartyEventUpdate();
extern void *PartyEventOriginal[2],*PartyEventAllow[2],*PartyEventSkip[2];
bool MatchesPartyEvent(void* owner,uint16_t id) noexcept;
void PartyScopeEvent();
void PartyScopeNews();
void PartyScopeExists();
void PartyScopeRecord();
extern void *PartyScopeOriginal[4],*PartyScopeNext[4],*PartyScopeStop[2],*PartyScopeReturn[3];
void UnlockSelectorProfile();
extern void *UnlockSelectorOriginal,*UnlockSelectorBranch[3];
void UnlockQueryExists();
void UnlockQueryValue();
void UnlockChangeValue();
extern void *UnlockQueryNext[3],*UnlockQueryReturn[2];
void EconomyLoadFactory();
extern void *EconomyLoadOriginal,*EconomyLoadBranch[2];
void EconomyCreateBegin();
void EconomyCreateFactory();
void EconomyCreateDefaults();
void EconomyCreateGuid();
extern void *EconomyCreateOriginal[3],*EconomyCreateBranch[3],*EconomyCreateCache,*EconomyCreateDefaultsNext,*EconomyCreateGuidNext,*EconomyCreateGuidReturn;
void EconomyReadExists();
void EconomyReadValue();
void EconomyReadSum();
extern void *EconomyReadNext[3],*EconomyReadReturn[3];
void PartyTotalsFilter();
void PartyTotalsLoop();
extern void *PartyTotalsOriginal,*PartyTotalsAccept,*PartyTotalsAdvance,*PartyTotalsCompare;
void SecondPartyMembership();
void SecondPartyComponent();
extern void *SecondRouteOriginal[2],*SecondRouteAllow[2],*SecondRouteCheck[2],*SecondRouteReject[2];
unsigned SecondPartyRoute(void* owner,uint16_t id) noexcept;
void NonSecondOwner();
void SecondPartyCollect();
extern void *SecondGateOriginal[2],*SecondGateBranch[2];
bool IsNonSecondOwner(void* owner,uint16_t id) noexcept;
void ThirdPartyArea();
void ThirdPartyObject();
void ThirdPartyNotify();
extern void *ThirdOriginal[3],*ThirdAllow[3],*ThirdCheck[3],*ThirdReject[3];
unsigned ThirdPartyRoute(void* owner,uint16_t id) noexcept;
void WarFlagOrientation();
void PirateOwnerAction();
extern void *PirateGateOriginal[2],*PirateGateApply[2],*PirateGateSkip[2];
bool MatchesPirateProfile(void* owner,uint16_t id,bool pirate) noexcept;
void VirtualListener0();
void VirtualListener1();
void VirtualListener2();
void VirtualListener3();
void VirtualListener4();
void VirtualLoop();
void SecondPartyAppend();
void SelectionProfile();
// Install all six together before a fight update can run.
void FightMark();
void FightRead();
void FightCandidate();
void FightLimit();
void FightClear();
void FightRetain();
extern void *FightPresenceNext[6];
void ConditionAssetRole();
void ConditionScopeRole();
void ConditionTreeRole();
extern void *ConditionRoleOriginal[3],*ConditionRoleNext[3];
void SessionRoleSender();
void SessionRoleRecipient();
extern void *SessionRoleOriginal[2],*SessionRoleNext[2];
void PirateListOnly();
void PirateListOther();
extern void *PirateListOriginal[2],*PirateListCopy,*PirateListSkip;
void StageRoleProfile();
extern void *StageRoleOriginal,*StageRolePlayers,*StageRoleIndividual;
void PartyDispatchProfile();
extern void *PartyDispatchOriginal,*PartyDispatchAccept,*PartyDispatchNext;
void ThirdAreaProfile();
extern void *ThirdAreaOriginal,*ThirdAreaLookup,*ThirdAreaSkip;
void ThirdActionProfile();
extern void *ThirdActionOriginal,*ThirdActionLookup,*ThirdActionSkip;
void ThirdOwnerProfile();
extern void *ThirdOwnerOriginal,*ThirdOwnerStore;
void ThirdSetProfile();
extern void *ThirdSetOriginal,*ThirdSetInsert,*ThirdSetDone;
void SelectionDirectoryProfile();
extern void *SelectionDirectoryOriginal,*SelectionDirectoryLookup,*SelectionDirectorySkip,*SelectionDirectoryGame;
void SelectionKeyProfile();
extern void *SelectionKeyOriginal,*SelectionKeyStore,*SelectionKeySkip;
void SelectionGridProfile();
extern void *SelectionGridOriginal,*SelectionGridLookup,*SelectionGridAdvance;
void SelectionRowFirst();
void SelectionRowSecond();
extern void *SelectionRowOriginal[2],*SelectionRowBranch[2][4];
void RosterProfile();
void ProgressParticipant();
void IncidentProgress();
extern void *RosterOriginal,*RosterBranch,*ProgressOriginal,*ProgressLookup,*IncidentProgressOriginal,*IncidentAdvance;
void RelationAdmit();
void RelationProfile();
extern void *RelationAdmitOriginal,*RelationProfileOriginal,*RelationLookup,*RelationCheck,*RelationAdvance;
extern void *SelectionOriginal,*SelectionPirate,*SelectionThird,*SelectionAppend,*SelectionAdvance;
void* SelectProfile(void* owner,uint16_t id) noexcept;
extern void *SecondPartyOriginal,*SecondPartyNext;
bool IsSecondParty(void* owner,uint16_t id) noexcept;
extern void *VirtualOriginal[6],*VirtualNext[6];
bool IsVirtualParticipant(void* owner,uint16_t id) noexcept;
}

namespace nmb::participant {
// Private fixture binds one completed cache at a time. The owner must
// unbind before rebuilding or reusing its address. No native calls under lock.
class ProfileReaders {
    std::shared_mutex mutex_;
    const void* owner_{};
    ProfileTable table_;
public:
    void bind(const void* owner,const ProfileTable& table);
    void unbind(const void* owner);
    bool read(const void* owner,uint16_t id,ProfileFlags& out) noexcept;
};
extern ProfileReaders readers;
}
