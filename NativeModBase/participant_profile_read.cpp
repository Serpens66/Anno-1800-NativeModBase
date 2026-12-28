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
void *VirtualOriginal[6]{},*VirtualNext[6]{};
void *SecondPartyOriginal{},*SecondPartyNext{};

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
