#pragma once
#include "save_data_filedb.h"

namespace nmb::participant {
// Private FileDB adapter. The caller owns the current Sellable group and
// calls the original serializer first. No additional participant is published.
struct Buyers {
    using Mask=std::array<uint64_t,3>;
    using Integer=void(*)(void*,const char*,uint32_t*,uint32_t);
    static constexpr char key[]="NEE_Buyers170";
    static constexpr uint64_t lower=(uint64_t{1}<<41)-1;
    static constexpr uint64_t reserved=uint64_t{1}<<41; // scope sentinel 169
    static constexpr uint32_t additional=(1u<<22)-1;

    // Old unrestricted offers stay open. Explicit zero must be serialized
    // when an offer admits all original buyers but excludes the new ones.
    static constexpr uint32_t inherited(const Mask& bits) noexcept {
        return bits[0]==UINT64_MAX && bits[1]==UINT64_MAX && (bits[2]&lower)==lower
               ? additional : 0;
    }

    static bool write(void* db,Integer integer,bool onSale,const Mask& bits) {
        if (!db || !integer || (bits[2]&reserved)) return false;
        if (onSale) {
            uint32_t high=uint32_t(bits[2]>>42);
            const auto fallback=inherited(bits);
            if (high!=fallback) integer(db,key,&high,fallback);
        }
        return true;
    }

    // Only a missing field inherits permissions. A malformed field must not
    // be silently converted to the native integer reader's fallback.
    static bool restore(Mask& stock,bool onSale,save_data::FieldStatus status,
                        std::span<const uint8_t> payload) noexcept {
        using Status=save_data::FieldStatus;
        if (stock[2]&~lower) return false;
        uint32_t high=inherited(stock);
        if (status==Status::Present) {
            if (!save_data::ConsumeWord(payload,high) || !payload.empty() || high>additional)
                return false;
        } else if (status!=Status::Missing || !payload.empty()) return false;
        // The original owner resets all low permissions when off sale.
        if (!onSale && (inherited(stock)!=additional || high!=additional)) return false;
        stock[2]|=uint64_t(high)<<42;
        return true;
    }
};
}
