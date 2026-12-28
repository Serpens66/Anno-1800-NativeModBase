#pragma once
#include "participant_profiles.h"
#include <span>

namespace nmb::participant {
// Private scalar FileDB path only. The stock ordinal 169 is a scope
// sentinel. Preserve all stock archive gaps and skip invalid writes.
class ScalarIds {
    static constexpr uint16_t stockCount=169, firstId=191;
    static_assert(candidates.firstOrdinal==stockCount+1);
    std::span<const uint16_t,stockCount> stock_;
    using Field=void(*)(void*,const char*,uint16_t*,uint16_t);
public:
    explicit ScalarIds(std::span<const uint16_t,stockCount> ids) noexcept : stock_(ids) {}

    uint16_t encode(uint16_t ordinal) const noexcept {
        if (ordinal<stockCount) return stock_[ordinal];
        const auto index=ordinal-candidates.firstOrdinal;
        if (index>=candidates.count) return UINT16_MAX;
        return static_cast<uint16_t>(firstId+index);
    }

    uint16_t decode(uint16_t id,uint16_t fallback) const noexcept {
        if (id>=firstId) {
            const auto index=static_cast<unsigned>(id)-firstId;
            return index<candidates.count?static_cast<uint16_t>(candidates.firstOrdinal+index):fallback;
        }
        for (uint16_t i=0;i<stockCount;++i)
            if (stock_[i]==id) return i;
        return fallback;
    }

    void transfer(void* db,Field field,bool reading,uint16_t& ordinal,uint16_t fallback) const {
        const auto missing=encode(fallback);
        if (reading) {
            auto id=missing;
            field(db,"id",&id,missing);
            ordinal=decode(id,fallback);
        } else {
            auto id=encode(ordinal);
            if (id!=UINT16_MAX) field(db,"id",&id,missing);
        }
    }
};
}
