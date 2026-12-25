#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

namespace nmb::region {
struct CitySize {
    uint32_t population;
    int32_t amount;
    uint16_t required, padding;
};
static_assert(sizeof(CitySize)==12 && offsetof(CitySize,required)==8);

struct HappinessState {
    float contribution;
    uint16_t required;
    int32_t index;
};

// Pure regional rule evaluation, with no writes to the AreaHappiness
// receiver. Missing assets and choosing a region belong to the caller.
struct HappinessRules {
    bool enabled;
    std::span<const CitySize> sizes;
    float factor;

    template<class Population>
    std::optional<HappinessState> evaluate(HappinessState state,uint16_t current,
                                            Population&& population) const {
        if (!enabled) {
            state.contribution=0.f;
            return state;
        }
        // The original reads the cached rule before comparing the count.
        // Leave stale-index recovery to the save policy.
        if (sizes.size()>static_cast<size_t>(std::numeric_limits<int32_t>::max()) ||
            (state.index!=-1 && static_cast<size_t>(state.index)>=sizes.size()))
            return std::nullopt;
        const size_t start=state.index==-1 ? 0 : static_cast<size_t>(state.index);
        state.required=state.index==-1 ? current : sizes[start].required;
        for (size_t i=start;i<sizes.size();++i) {
            const auto& rule=sizes[i];
            const int32_t count=population(rule.population);
            if (count>=rule.amount) {
                state.required=rule.required;
                state.index=static_cast<int32_t>(i);
            }
        }
        const int difference=std::bit_cast<int16_t>(current)-std::bit_cast<int16_t>(state.required);
        state.contribution=static_cast<float>(difference)*factor;
        return state;
    }
};
}
