#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <vector>

namespace nmb::region {
struct SpecialistPool {
    uint16_t level, padding;
    uint32_t guid;
};
struct PoolHeader {
    const SpecialistPool *first, *last, *limit;
};
static_assert(sizeof(SpecialistPool)==8 && offsetof(SpecialistPool,guid)==4);
static_assert(sizeof(PoolHeader)==24 && offsetof(PoolHeader,last)==8);

// Private read projection for the specialist selector only. In the actual
// TourismFeature, notifications occupy the address of a ninth header.
class SpecialistLists final {
    // The selector obtains its signed index *after* the property pointer.
    // Back its entire addressing range, even for an invalid WORD. Only
    // registered ordinals get rows. This is one table per snapshot of
    // asset 2001173, never a per-visitor allocation.
    static constexpr size_t zeroIndex=32768;
    static constexpr size_t prefix=0x1f8/sizeof(PoolHeader);
    static_assert(prefix*sizeof(PoolHeader)==0x1f8);
    std::unique_ptr<PoolHeader[]> headers_;
    std::array<std::vector<SpecialistPool>,32> owned_;

public:
    using List=std::span<const SpecialistPool>;
    SpecialistLists(const SpecialistLists&)=delete;
    SpecialistLists& operator=(const SpecialistLists&)=delete;
    explicit SpecialistLists(std::span<const List> lists) {
        if (lists.size()<8 || lists.size()>owned_.size()) return;
        for (auto list:lists)
            if (list.size()>static_cast<size_t>(std::numeric_limits<int32_t>::max())) return;
        headers_=std::make_unique<PoolHeader[]>(65536);
        for (size_t i=0;i<lists.size();++i) {
            if (lists[i].empty()) continue;
            auto& data=owned_[i];
            data.assign(lists[i].begin(),lists[i].end());
            const auto end=data.data()+data.size();
            headers_[zeroIndex+i]={data.data(),end,end};
        }
    }
    // Pin the owner throughout the call. Never give this interior
    // pointer to a property writer, unrelated reader or destructor.
    const void* forSelector() const & noexcept {
        return headers_ ? headers_.get()+(zeroIndex-prefix) : nullptr;
    }
    const void* forSelector() const && =delete;
};
}
