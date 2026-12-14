#pragma once
#include "policies.h"
#include "slot_ore_world.h"

namespace nmb::session_data {
namespace world = slot_ore::world;
namespace archive = slot_ore::archive;

// No consumer code runs in the serializer. Resolve the current component
// afresh on every operation. Neither pointer nor generation escapes the host.
template<class F> uint32_t access(F operation) noexcept {
    try {
        const auto* id = Policies::currentStore;
        if (!id || !delivery_active() || !archive::storesEnabled || !world::epoch ||
            world::visiting || archive::current) return NMB_SESSION_UNAVAILABLE;
        const auto request = world::epoch();
        const auto selected = world::context();
        if (!request || selected <= 1) return NMB_SESSION_UNAVAILABLE;
        std::lock_guard lock(world::directory);
        world::Handle match;
        for (const auto& pair : world::worlds) {
            const auto& w = pair.second;
            if (w->tls != selected || w->owner.request != request) continue;
            if (match) return NMB_SESSION_UNAVAILABLE;
            match = w;
        }
        if (match) {
            std::lock_guard guard(match->guard);
            if (!match->closed && match->activated && match->store && world::epoch() == request)
                return operation(*match->store,*id);
        }
    } catch (...) {}
    return NMB_SESSION_UNAVAILABLE;
}
inline uint32_t __cdecl get(uint32_t* version, void* bytes, uint32_t capacity, uint32_t* length) noexcept {
    if (!version || !length || (capacity && !bytes)) return NMB_SESSION_UNAVAILABLE;
    *version = *length = 0;
    return access([&](const save_data::Records& records,const std::string& id) {
        const auto it = records.find(id);
        if (it == records.end()) return NMB_SESSION_MISSING;
        const auto& record = it->second;
        *version = record.version;
        *length = static_cast<uint32_t>(record.bytes.size());
        if (capacity < *length) return NMB_SESSION_BUFFER_SMALL;
        if (*length) std::memcpy(bytes,record.bytes.data(),*length);
        return NMB_SESSION_OK;
    });
}
inline uint32_t __cdecl put(uint32_t version, const void* bytes, uint32_t length) noexcept {
    if (length > NMB_SAVE_DATA_MAX_MODULE_BYTES || (length && !bytes) ||
        (!version && (length || bytes))) return NMB_SESSION_UNAVAILABLE;
    return access([&](save_data::Records& records,const std::string& id) {
        if (!version) {
            records.erase(id);
            return NMB_SESSION_OK;
        }
        if (id.empty() || !save_data::EncodedSize(records,id,length)) return NMB_SESSION_UNAVAILABLE;
        save_data::Record value{version,{}};
        value.bytes.resize(length);
        if (length) std::memcpy(value.bytes.data(),bytes,length);
        records.insert_or_assign(id,std::move(value));
        return NMB_SESSION_OK;
    });
}
inline void enable() {
    archive::storesEnabled = true;
}
} // namespace nmb::session_data
