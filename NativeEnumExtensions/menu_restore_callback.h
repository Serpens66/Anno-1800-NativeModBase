#pragma once
#include "fixed_region_menus.h"
#include <cstring>

namespace nee {
// The profile pass visits only saved rows. Resolve one set of defaults per
// Region, then discard it before asking the host about the next Region.
inline bool MenuRestoreCallback(const void* payload,uint32_t size) noexcept {
    static_assert(sizeof(NmbMenuRestore)<=NMB_MAX_PAYLOAD &&
                  sizeof(NmbMenuRestore)!=sizeof(NmbTrackerState) &&
                  sizeof(NmbMenuRestore)!=sizeof(NmbEnumPin) &&
                  sizeof(NmbMenuRestore)!=sizeof(NmbEnumWheel) &&
                  sizeof(NmbMenuRestore)!=sizeof(NmbEnumMenu));
    if (!payload || size!=sizeof(NmbMenuRestore)) return false;
    NmbMenuRestore event{};
    std::memcpy(&event,payload,sizeof event);
    const auto& pass=event.header;
    if (pass.size!=size || pass.version!=NMB_ENUM_ARCHIVE_VERSION ||
        pass.phase!=NMB_ENUM_FIXED_MENU || pass.registered || !pass.generation || !pass.source_sequence ||
        pass.entry || pass.extend || !pass.copy_record || !pass.freeze || !event.defaults || !event.valid ||
        !pass.bytes || pass.bytes>NMB_ENUM_RECORD_LIMIT || pass.record_version!=1) return false;
    try {
        saved::Bytes bytes(pass.bytes);
        if (pass.copy_record(bytes.data(),pass.bytes)!=1) return false;
        saved::DifficultyChoices choices{};
        std::vector<saved::SavedMenu> menus;
        std::optional<saved::TrackerRows> trackers;
        if (saved::DecodeFixedRecord(bytes,choices,menus,&trackers)!=saved::Status::Ok) return false;

        bool changed=false;
        size_t remaining=(NMB_ENUM_RECORD_LIMIT-pass.bytes)/saved::menu_wire::ButtonBytes;
        constexpr auto range=nmb::fixed_slots::regions;
        for (uint32_t i=0;i<range.count;++i) {
            const auto id=nmb::fixed_slots::firstRegionId+i;
            if (std::none_of(menus.begin(),menus.end(),[&](const auto& row){return row.regionId==id;}))
                continue;
            const auto ordinal=range.firstOrdinal+i;
            std::array<uint32_t,3> sizes{};
            const int found=event.defaults(ordinal,sizes.data(),nullptr,0);
            if (!found) continue;
            const auto [wheel,left,right]=sizes;
            if (found!=1 || wheel>9 || uint64_t{left}+right>NMB_ENUM_RECORD_LIMIT/5) return false;
            const auto count=wheel+left+right;
            if (!count) continue;
            std::vector<NmbMenuButton> batch(count,NmbMenuButton{0,0,2,0});
            auto confirmed=sizes;
            if (event.defaults(ordinal,confirmed.data(),batch.data(),count)!=1 || confirmed!=sizes)
                return false;
            std::vector<saved::MenuDefaults::Slot> slots(count);
            for (size_t j=0;j<batch.size();++j) {
                const auto& b=batch[j];
                if (b.reserved || b.production_chain || b.present>1 || (!b.present && b.building))
                    return false;
                if (b.present) slots[j]=b.building;
            }
            const std::span<const saved::MenuDefaults::Slot> all(slots);
            const saved::MenuDefaults defaults{all.first(wheel),all.subspan(wheel,left),all.last(right)};
            for (auto& row:menus) if (row.regionId==id) {
                auto& menu=row.value;
                const auto buttons=menu.buttons;
                const auto pins=menu.left.size()+menu.right.size();
                bool failed=false;
                saved::RepairMenu(menu,defaults,[&](uint32_t guid) {
                    if (failed) return false;
                    const int valid=event.valid(guid);
                    failed=valid!=0 && valid!=1;
                    return valid==1;
                });
                // Repair only appends to empty sides. Bound cumulative
                // allocations before another peer can repeat a large list.
                const auto added=menu.left.size()+menu.right.size()-pins;
                if (failed || added>remaining) return false;
                remaining-=added;
                if (added || buttons!=menu.buttons) changed=true;
            }
        }
        if (changed && !saved::EncodeMenuUpdate(choices,menus,trackers,pass.bytes,bytes)) return false;
        return pass.freeze(bytes.data(),static_cast<uint32_t>(bytes.size()),nullptr,0)==1;
    } catch (...) { return false; }
}
}
