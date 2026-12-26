#pragma once
#include "item_allocation_bounds.h"
#include "item_allocation_catalog.h"

namespace nmb::item_allocation {
constexpr MaskSites displaySites(MaskSites sites) {
    auto& icon=sites[2];
    icon.count=region::bounds::Bound::Count::IconText;
    icon.after=icon.start+0x39;
    icon.additional[0]=icon.operand;
    icon.operand=icon.start+0x9e;
    return sites;
}
inline constexpr auto displayUbisoft=displaySites(ubisoft);
inline constexpr auto displaySteam=displaySites(steam);
using DisplayPlan=region::bounds::MaskPlan<displayUbisoft,displaySteam,43,64>;

// Only the dedicated ItemConfig lookup inside 2405EC0/2409870 can
// consume this layout. No vtable, ownership or aliased text/vector rows.
struct IconView {
    Byte prefix[0x2c8]{};
    const Byte *begin{},*end{};
    Byte unused[0x38]{};
    std::array<Text,64> rows{};

    struct Icon { Byte value[16]; };
    std::array<Icon,65> filtered{};

    // The selector only reads the ordinal. With a missing or shorter
    // table, omit unresolved extras so they cannot hide a stock match.
    // Keep the first occurrence of each ordinal in native order. Stop at
    // the first invalid row, which still reaches the game's bounds check.
    void restrictIcons(const Texts* columns) noexcept {
        if (columns && columns->at(63)) return;
        auto first=reinterpret_cast<uintptr_t>(begin);
        auto last=reinterpret_cast<uintptr_t>(end);
        if (!first || last<first || (last-first)%sizeof(Icon)) {
            begin=end=nullptr;
            return;
        }
        size_t used=0;
        uint64_t seen=0;
        for (auto p=first;p<last;p+=sizeof(Icon)) {
            uint16_t index{};
            memcpy(&index,reinterpret_cast<const void*>(p),sizeof index);
            if (index<64) {
                if (index>=43 && (!columns || !columns->at(index))) continue;
                auto bit=uint64_t{1}<<index;
                if (seen&bit) continue;
                seen|=bit;
            }
            memcpy(&filtered[used++],reinterpret_cast<const void*>(p),sizeof(Icon));
            if (index>=64) break;
        }
        begin=reinterpret_cast<const Byte*>(filtered.data());
        end=begin+used*sizeof(Icon);
    }

    // The native caller pins the vector until selection. There is no
    // intervening call between getter return and the last use of the
    // projection on any successful path. Never expose this to other getters.
    static const Byte* select(const Byte* property,Catalog<Texts>* catalog) noexcept {
        if (!property) return nullptr;
        auto error=GetLastError();
        auto columns=catalog?catalog->lookup(property):Catalog<Texts>::Lease{};
        static thread_local IconView view;
        memcpy(&view.begin,property+0x2c8,sizeof view.begin);
        memcpy(&view.end,property+0x2d0,sizeof view.end);
        view.restrictIcons(columns.get());
        if (columns) view.rows=columns->project().rows;
        else std::fill(view.rows.begin()+43,view.rows.end(),Text{});
        // Missing registration still has to support every stock asset.
        memcpy(view.rows.data(),property+0x170,43*sizeof(Text));
        SetLastError(error);
        return reinterpret_cast<const Byte*>(&view);
    }
};
static_assert(offsetof(IconView,begin)==0x2c8 && offsetof(IconView,end)==0x2d0 &&
              offsetof(IconView,rows)==0x310);
}
