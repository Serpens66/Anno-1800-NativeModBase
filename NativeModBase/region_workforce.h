#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace nmb::region::workforce {
struct Tier { float value; uint32_t guid; };
struct Row {
    const Tier *begin,*end,*limit;
    float modifier;
    uint32_t pad;
};
struct Factors { float base,coast,electricity,mine; };
struct View {
    const Tier *emptyBegin{},*emptyEnd{};
    Factors factors{};
    Row rows[32]{};
};
static_assert(sizeof(Row)==0x20 && offsetof(Row,modifier)==0x18 && sizeof(Tier)==8);
static_assert(offsetof(View,factors)==0x10 && offsetof(View,rows)==0x20 &&
              offsetof(Factors,electricity)==8 && sizeof(View)==0x420);

// For the first-set-bit consumer only. The game caches the owner in a
// local and reuses the scalar factors later in the same calculation.
// Never expose this read view to a property manager or a destructor.
class Projection final {
    View view_{};
    std::array<std::vector<Tier>,32> tiers_;
    uint32_t allowed_{};
public:
    struct Input { std::span<const Tier> tiers; float modifier; };
    Projection(const Projection&)=delete;
    Projection& operator=(const Projection&)=delete;
    Projection(Factors factors,std::span<const Input> rows) {
        if (rows.size()<8 || rows.size()>tiers_.size()) return;
        view_.factors=factors;
        for (size_t j=0;j<rows.size();++j) {
            auto& out=view_.rows[j];
            out.modifier=rows[j].modifier;
            auto& data=tiers_[j];
            auto source=rows[j].tiers;
            if (!source.empty()) {
                data.assign(source.begin(),source.end());
                out.begin=data.data();
                out.limit=out.end=data.data()+data.size();
            }
            allowed_|=uint32_t{1}<<j;
        }
    }
    const View* select(uint32_t mask) const & noexcept {
        // Decline a detached source or an unregistered bit. No synthetic
        // ordinal for an empty mask and no shift by 32.
        return mask && !(mask&~allowed_)?&view_:nullptr;
    }
    const View* select(uint32_t) const && =delete;
};
}
