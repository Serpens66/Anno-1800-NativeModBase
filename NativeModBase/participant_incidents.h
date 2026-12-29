#pragma once
#include "participant_profiles.h"

namespace nmb::region::property_hooks::incident {
extern "C" {
    void IncidentObject();
    void IncidentArea();
    void IncidentCondition();
    void IncidentParticipant();
    void IncidentAction();
    void IncidentTarget();
    void IncidentCandidate();
    void IncidentAllowed();
    inline void *PermissionOriginal[8]{},*PermissionNext[8]{};
}
}

namespace nmb::participant {
// Stored with the existing GeneralIncidentConfiguration snapshot. Keep the
// native 169 bytes and the following regional fields at their original offsets.
class IncidentPermissions {
    std::array<unsigned char,candidates.count> values_{};
public:
    bool allowed(uint16_t id) const noexcept {
        const auto i=id-candidates.firstOrdinal;
        return i<values_.size() && values_[i]!=0;
    }

    // The original Read performs Reset first. For an omitted group the
    // caller retains that snapshot. Present rows use the game's bool reader.
    template<class Enter,class Read,class Leave>
    bool capture(const IncidentPermissions* parent,unsigned char* xml,Enter enter,Read read,Leave leave) {
        if (xml && !enter(xml,"ParticipantIncidents",0)) return true;
        if (parent) values_=parent->values_;
        else values_.fill(0);
        if (!xml) return true;
        for (unsigned i=0;i<values_.size();++i) {
            char name[16]{};
            if (!candidates.name(i,name)) return false;
            if (!enter(xml,name,0)) continue;
            read(xml,"allowIncidents",&values_[i],0);
            if (!leave(xml)) return false;
        }
        return leave(xml);
    }
};
}
