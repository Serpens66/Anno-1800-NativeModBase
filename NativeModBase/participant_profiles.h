#pragma once
#include "fixed_enum_slots.h"
#include <array>

namespace nmb::participant {
// Private candidates only. Position 169 remains the scope restore sentinel.
inline constexpr fixed_slots::Range candidates{21,170,22};

struct ProfileFlags {
    bool secondParty{},virtualParticipant{},pirate{},thirdParty{};
    bool present{}; // A real profile may have all four predicates clear.
};

// One fresh value per profile cache rebuild. Copy only predicates. The
// native ordered GUID lists remain the source of the default profile.
class ProfileTable {
    friend class ProfileBuild;
    std::array<ProfileFlags,candidates.count> rows_{};

    static constexpr unsigned index(uint16_t id) noexcept {
        return static_cast<unsigned>(id)-candidates.firstOrdinal;
    }
public:
    const ProfileFlags* find(uint16_t id) const noexcept {
        const auto i=index(id);
        return i<rows_.size()?&rows_[i]:nullptr;
    }

    bool add(uint16_t id,uint16_t type,bool hasPirateProperty) noexcept {
        const auto i=index(id);
        if (i>=rows_.size()) return false;
        auto& row=rows_[i];
        row.present=true;
        row.secondParty|=type==1;
        row.virtualParticipant|=type==3;
        row.pirate|=hasPirateProperty;
        row.thirdParty|=type==2;
        return true;
    }
};
}
