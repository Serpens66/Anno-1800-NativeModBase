#pragma once
#include "enum_archive_api.h"
#include "region_menus.h"

namespace nee {
inline bool ValidMenuRequest(const NmbEnumMenu& menu) {
    const auto& pin=menu.target;
    if (pin.index || pin.left || pin.production_chain || pin.building || !menu.submit ||
        menu.wheel>9 || uint64_t{menu.left}+menu.right>NMB_ENUM_RECORD_LIMIT/5) return false;
    if (menu.mode==NMB_MENU_LOOKUP)
        return !menu.defaults && !menu.valid && !menu.wheel && !menu.left && !menu.right;
    return menu.defaults && ((menu.mode==NMB_MENU_DEFAULTS && !menu.valid) ||
                             (menu.mode==NMB_MENU_REPAIR && menu.valid));
}

inline bool ApplyMenu(const NmbEnumMenu& request,saved::RegionMenu& value,bool exists) {
    if (request.mode==NMB_MENU_LOOKUP) return exists;
    const auto count=request.wheel+request.left+request.right;
    std::vector<NmbMenuButton> batch(count,NmbMenuButton{0,0,2,0});
    if (count && request.defaults(batch.data(),count)!=1) return false;
    std::vector<saved::MenuDefaults::Slot> slots(count);
    for (size_t i=0;i<batch.size();++i) {
        const auto& button=batch[i];
        if (button.reserved || button.production_chain || button.present>1 ||
            (!button.present && button.building)) return false;
        if (button.present) slots[i]=button.building;
    }
    const std::span<const saved::MenuDefaults::Slot> all(slots);
    const saved::MenuDefaults defaults{all.first(request.wheel),all.subspan(request.wheel,request.left),
                                      all.last(request.right)};
    if (!exists) saved::ApplyMenuDefaults(value,defaults);
    else if (request.mode==NMB_MENU_REPAIR) {
        bool failed=false;
        saved::RepairMenu(value,defaults,[&](uint32_t guid) {
            if (failed) return false;
            const auto result=request.valid(guid);
            failed=result!=0 && result!=1;
            return result==1;
        });
        if (failed) return false;
    }
    return true;
}

inline bool SubmitMenu(const NmbEnumMenu& request,const saved::RegionMenu& value) {
    std::vector<NmbMenuButton> batch;
    batch.reserve(value.buttons.size()+value.left.size()+value.right.size());
    auto append=[&](const auto& buttons) {
        for (const auto& button:buttons)
            batch.push_back({button.building,button.productionChain,1,0});
    };
    append(value.buttons);
    append(value.left);
    append(value.right);
    return request.submit(value.lockPosition,batch.data(),static_cast<uint32_t>(value.left.size()),
                          static_cast<uint32_t>(value.right.size()))==1;
}
}
