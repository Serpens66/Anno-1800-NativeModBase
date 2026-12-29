#pragma once
#include "unique_types_api.h"
#include "enum_archive_api.h"
#include <charconv>
#include <cstddef>
#include <cstdint>

namespace nmb::fixed_slots {
// A slot's index is relative to the first additional name. Neither the
// ordinal nor a FileDB ID is the decimal suffix of a ModN token.
struct Range {
    std::uint32_t firstNumber, firstOrdinal, count;

    constexpr bool contains(std::uint32_t number) const noexcept {
        return number>=firstNumber && number-firstNumber<count;
    }

    template<std::size_t N>
    bool name(std::size_t index,char (&out)[N]) const noexcept {
        static_assert(N>=5);
        out[0]=0;
        if (index>=count) return false;
        auto result=std::to_chars(out+3,out+N-1,firstNumber+index);
        if (result.ec!=std::errc{}) return false;
        out[0]='M';
        out[1]='o';
        out[2]='d';
        *result.ptr=0;
        return true;
    }
};

// Append only after checking both game builds. Keep gaps and sentinels
// in the owning codec rather than inferring a save format from the name.
inline constexpr Range unique{21,38,NMB_FIXED_UNIQUE_COUNT};
inline constexpr Range exclusive{21,80,NMB_FIXED_EXCLUSIVE_COUNT};
inline constexpr Range overlap{21,26,NMB_FIXED_OVERLAP_COUNT};
inline constexpr Range trees{11,20,NMB_FIXED_TREE_COUNT};
inline constexpr Range items{21,43,NMB_FIXED_ITEM_COUNT};
inline constexpr Range regions{4,8,NMB_FIXED_REGION_COUNT};
inline constexpr std::uint32_t firstRegionId=12;
// Availability still requires the separate festival capability.
inline constexpr Range festivals{1,25,NMB_FIXED_FESTIVAL_COUNT};
inline constexpr std::uint32_t firstFestivalId=58;
inline constexpr Range popups{1,67,NMB_FIXED_POPUP_COUNT};
inline constexpr std::uint32_t firstPopupId=95;
inline constexpr Range attacks{1,6,NMB_FIXED_ATTACK_COUNT};
inline constexpr Range attackables{1,5,NMB_FIXED_ATTACKABLE_COUNT};
inline constexpr Range questCategories{1,16,NMB_FIXED_QUEST_CATEGORY_COUNT};
inline constexpr Range trackerCategories{1,11,NMB_FIXED_TRACKER_CATEGORY_COUNT};
inline constexpr Range bookCategories{1,11,NMB_FIXED_BOOK_CATEGORY_COUNT};
inline constexpr Range difficulty{1,33,NMB_FIXED_DIFFICULTY_COUNT};
}
