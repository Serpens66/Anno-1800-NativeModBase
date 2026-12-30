#pragma once
#include "fixed_region_menus.h"
#include <cstring>

namespace nee {
inline bool TrackerCallback(const void* payload,uint32_t size) noexcept {
    static_assert(sizeof(NmbTrackerState)<=NMB_MAX_PAYLOAD &&
                  sizeof(NmbTrackerState)!=sizeof(NmbEnumPin) &&
                  sizeof(NmbTrackerState)!=sizeof(NmbEnumWheel) &&
                  sizeof(NmbTrackerState)!=sizeof(NmbEnumMenu));
    if (!payload || size!=sizeof(NmbTrackerState)) return false;
    NmbTrackerState event{};
    std::memcpy(&event,payload,sizeof event);
    const auto& pass=event.header;
    if (pass.size!=size || pass.version!=NMB_ENUM_ARCHIVE_VERSION ||
        pass.phase!=NMB_ENUM_FIXED_MENU || pass.registered || !pass.generation || !pass.source_sequence ||
        pass.entry || pass.extend || !pass.copy_record || !pass.freeze || !event.submit_bits ||
        pass.bytes>NMB_ENUM_RECORD_LIMIT || pass.record_version!=(pass.bytes?1u:0u) ||
        event.peer>=saved::RegionMenus::peers || event.mode>NMB_TRACKER_SET ||
        event.slot>=nmb::fixed_slots::trackerCategories.count || event.minimized>1 ||
        (event.mode==NMB_TRACKER_READ && (event.slot || event.minimized))) return false;
    try {
        saved::Bytes bytes(pass.bytes);
        if (pass.copy_record(pass.bytes?bytes.data():nullptr,pass.bytes)!=1) return false;
        saved::DifficultyChoices choices{};
        std::vector<saved::SavedMenu> menus;
        std::optional<saved::TrackerRows> trackers;
        if (pass.bytes && saved::DecodeFixedRecord(bytes,choices,menus,&trackers)!=saved::Status::Ok)
            return false;
        // Keep the validated menu and difficulty bytes, including their
        // checksums. Collapsing a group only changes the outer NEET record.
        auto inner=std::span<const uint8_t>(bytes);
        if (trackers) inner=inner.subspan(saved::trackerPrefix,bytes.size()-saved::trackerBytes);
        else trackers.emplace();
        auto& row=(*trackers)[event.peer];
        if (event.mode==NMB_TRACKER_SET) {
            auto& byte=row[event.slot/8];
            const auto mask=static_cast<uint8_t>(1u<<(event.slot%8));
            if (bool(byte&mask)!=bool(event.minimized)) {
                byte^=mask;
                if (saved::WrapValidatedRecord(inner,*trackers,bytes)!=saved::Status::Ok) return false;
            }
        }
        if (event.submit_bits(row.data(),NMB_TRACKER_BYTES)!=1) return false;
        return pass.freeze(bytes.empty()?nullptr:bytes.data(),static_cast<uint32_t>(bytes.size()),nullptr,0)==1;
    } catch (...) { return false; }
}
}
