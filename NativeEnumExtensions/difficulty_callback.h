#pragma once
#include "fixed_region_menus.h"
#include <cstring>

namespace nee {
inline bool DifficultyCallback(const void* payload,uint32_t size) noexcept {
    static_assert(sizeof(NmbDifficultyRecord)<=NMB_MAX_PAYLOAD);
    static_assert(NMB_FIXED_DIFFICULTY_COUNT==std::tuple_size_v<saved::DifficultyChoices>);
    if (!payload || size!=sizeof(NmbDifficultyRecord)) return false;
    NmbDifficultyRecord event{};
    std::memcpy(&event,payload,sizeof event);
    if (event.size!=size || event.version!=NMB_ENUM_ARCHIVE_VERSION ||
        !event.generation || !event.source_sequence || event.reserved) return false;
    try {
        saved::DifficultyChoices choices{};
        saved::Bytes bytes;
        if (event.mode==NMB_DIFFICULTY_NEW) {
            if (event.bytes || event.copy_record || !event.submit_record || event.submit_choices) return false;
            for (size_t i=0;i<choices.size();++i) {
                const auto index=event.choices[i];
                if (index<-1) return false;
                if (index>=0) choices[i]=static_cast<uint16_t>(index);
            }
            return saved::EncodeFixedRecord(choices,{},bytes)==saved::Status::Ok &&
                event.submit_record(bytes.data(),static_cast<uint32_t>(bytes.size()))==1;
        }
        if (event.mode!=NMB_DIFFICULTY_LOAD || !event.bytes || event.bytes>NMB_ENUM_RECORD_LIMIT ||
            !event.copy_record || event.submit_record || !event.submit_choices) return false;
        bytes.resize(event.bytes);
        if (event.copy_record(bytes.data(),event.bytes)!=1) return false;
        std::vector<saved::SavedMenu> menus;
        if (saved::DecodeFixedRecord(bytes,choices,menus)!=saved::Status::Ok) return false;
        // The host checks availability against the current XML. Do not lose
        // indices for content that was temporarily removed from this world.
        int16_t indices[NMB_FIXED_DIFFICULTY_COUNT];
        for (size_t i=0;i<choices.size();++i)
            indices[i]=choices[i]?static_cast<int16_t>(*choices[i]):int16_t{-1};
        return event.submit_choices(indices,NMB_FIXED_DIFFICULTY_COUNT)==1;
    } catch (...) { return false; }
}
}
