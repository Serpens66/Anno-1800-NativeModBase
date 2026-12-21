#pragma once
#include "layouts/offsets.h"
#include "slot_ore_capture.h"
#include "slot_ore_registry.h"
#include "slot_ore_archive.h"
#include <atomic>

namespace nmb::slot_ore::world {
namespace off = anno1800::game;
using Epoch = uint64_t(*)();
using Compatible = bool(*)(uint32_t, uint32_t);
using Driver = void(*)(void*);
using Destroy = void*(*)(void*, uint32_t);
using Report = void(*)(const char*,uint64_t,uint64_t) noexcept;
inline Report report{};
inline Epoch epoch{};
inline bool (*departing)(uint64_t) noexcept {};
inline Compatible compatible{};
inline Driver driver{};
inline Destroy destroy{};
inline void* managerTable{};
inline std::atomic<uint64_t> serial{};

inline uintptr_t context() noexcept {
    const auto block = *reinterpret_cast<const uintptr_t*>(__readgsqword(0x58));
    return block ? registry::read<uintptr_t>(reinterpret_cast<void*>(block), off::GameThreadBlock::context.offset) : 0;
}

// A component owns its private field. No file name, global last load,
// descriptor ID or cross-session pointer search participates in restoration.
struct Instance {
    struct Object { uintptr_t address; Binding binding; };
    const Owner owner;
    const uintptr_t tls;
    const std::shared_ptr<Session> session;
    std::mutex guard;
    std::map<void*, std::unique_ptr<registry::Scope>> buckets;
    std::map<uint64_t, Object> objects;
    archive::Store store{save_data::Records{}};
    bool closed = false, activated = false;

    Instance(uint64_t request, uintptr_t selected, Choices rows)
        : owner{request, ++serial, ++serial}, tls(selected),
          session(std::make_shared<Session>(owner, std::move(rows))) {}
    void close() {
        std::lock_guard lock(guard);
        closed = true;
        session->retire();
        buckets.clear();
        objects.clear();
    }
    void ready() {
        std::lock_guard lock(guard);
        if (!closed && !activated) activated = session->publish(owner);
    }
    Binding adopt(void* bucket, uint64_t id, void* object) {
        std::lock_guard lock(guard);
        if (!bucket || closed) return {};
        auto& scope = buckets[bucket];
        if (!scope || !*scope)
            scope = std::make_unique<registry::Scope>(bucket, session, registry::Scope::Admission::AllocationVisit);
        const auto key = scope->adopt(id, object);
        if (key.incarnation) objects[id] = {reinterpret_cast<uintptr_t>(object),key};
        return key;
    }
    Binding known(uint64_t id, void* object) {
        std::lock_guard lock(guard);
        auto it = objects.find(id);
        if (closed || it == objects.end() || it->second.address != reinterpret_cast<uintptr_t>(object)) return {};
        // Session::installed checks the incarnation again at the actual store.
        return it->second.binding;
    }
};
using Handle = std::shared_ptr<Instance>;
inline std::mutex directory;
inline std::map<void*, Handle> worlds;
inline thread_local Handle visiting;

inline void detach(void* manager) {
    std::lock_guard lock(directory);
    if (auto old = worlds.extract(manager)) old.mapped()->close();
}
inline void* DestroyHook(void* manager, uint32_t flags) {
    const auto error = GetLastError();
    detach(manager);
    SetLastError(error);
    return destroy(manager, flags);
}
inline bool valid(void* manager) {
    return manager && registry::read<void*>(manager, off::SlotManager::vtable.offset) == managerTable;
}
// Diagnostic only. Sort order is the full OID. Never include local
// generations, pointers, thread IDs or hook timing in a peer comparison.
inline uint64_t fingerprint(const Choices& rows) noexcept {
    uint64_t value = 14695981039346656037ull;
    const auto mix = [&](uint64_t word, unsigned bytes) {
        while (bytes--) {
            value = (value ^ (word & 255)) * 1099511628211ull;
            word >>= 8;
        }
    };
    for (const auto& [id, choice] : rows) {
        mix(id,8);
        mix(choice.original,4);
        mix(choice.current,4);
    }
    return value;
}
inline void restore(void* manager, std::optional<Choices> rows, archive::Store records) noexcept {
    try {
        detach(manager);
        const auto request = epoch();
        const auto selected = context();
        if (report) report("read",request,rows ? rows->size() : UINT64_MAX);
        if (report && rows && !rows->empty()) report("read_digest",request,fingerprint(*rows));
        if (!request || selected <= 1 || !valid(manager) || (!rows && !archive::storesEnabled)) return;
        auto instance = std::make_shared<Instance>(request, selected, rows ? std::move(*rows) : Choices{});
        instance->store = std::move(records);
        std::lock_guard lock(directory);
        worlds.emplace(manager, std::move(instance));
    } catch (...) { detach(manager); }
}
inline Handle lookup(void* manager, bool fresh) {
    const auto request = epoch();
    if (!request || !valid(manager)) return {};
    const auto selected = context();
    if (selected <= 1) return {};
    std::lock_guard lock(directory);
    auto it = worlds.find(manager);
    if (it == worlds.end()) {
        if (!fresh) return {};
        it = worlds.emplace(manager, std::make_shared<Instance>(request, selected, Choices{})).first;
    }
    auto& w = it->second;
    return w->owner.request == request && w->tls == selected ? w : Handle{};
}
inline Handle exportOwner(void* manager) {
    try {
        auto w = lookup(manager, false);
        if (!w && departing && valid(manager)) {
            const auto selected = context();
            std::lock_guard lock(directory);
            auto it = worlds.find(manager);
            if (it != worlds.end() && it->second->tls == selected &&
                departing(it->second->owner.request)) {
                w = it->second;
            } else if (report) {
                report("skip",epoch(),it == worlds.end() ? 0 :
                       it->second->tls != selected ? 1 : it->second->owner.request + 2);
            }
        }
        return w;
    } catch (...) { return {}; }
}
inline std::optional<Choices> snapshot(void* manager, archive::Store* values = nullptr) noexcept {
    try {
        if (auto w = exportOwner(manager)) {
            const bool previous = w->owner.request != epoch();
            std::lock_guard lock(w->guard);
            if (values && w->activated && !w->closed) *values = w->store;
            auto rows = w->session->freeze(w->owner);
            if (report && rows && !rows->empty()) report(previous ? "departing" : "save",w->owner.request,rows->size());
            if (report && rows && !rows->empty()) report("snapshot_digest",w->owner.request,fingerprint(*rows));
            if (report && !rows) report("inactive",w->owner.request,0);
            return rows;
        }
    } catch (...) {}
    return std::nullopt;
}
inline void DriverHook(void* manager) {
    if (!delivery_active()) return driver(manager);
    const auto before = GetLastError();
    struct Restore {
        Handle outer;
        ~Restore() { visiting = std::move(outer); }
    } frame{std::move(visiting)};
    try { visiting = lookup(manager, true); } catch (...) {}
    if (report) report("driver",epoch(),visiting ? visiting->owner.generation : 0);
    SetLastError(before);
    driver(manager);
    const auto after = GetLastError();
    // Only the same component may subsequently export a private snapshot.
    // This is not a publication event for SDK consumers.
    if (visiting && visiting->owner.request == epoch()) visiting->ready();
    SetLastError(after);
}
inline capture::Selection select(void* object, capture::Origin origin, uint32_t guid,
                                 uint32_t, uint8_t) noexcept {
    try {
        if (!object || !guid || registry::read<int16_t>(object, off::GameObject::category.offset) != 4) return {};
        const auto request = epoch();
        if (!request) return {};
        const auto selected = context();
        const auto id = registry::read<uint64_t>(object, off::GameObject::identity.offset);
        if (!id || selected <= 1) return {};
        if (origin == capture::Origin::Other) {
            capture::Selection found{};
            std::lock_guard lock(directory);
            for (const auto& pair : worlds) {
                const auto& w = pair.second;
                if (w->tls != selected || w->owner.request != request) continue;
                auto key = w->known(id, object);
                if (!key.incarnation) continue;
                if (found.session) return {};
                found = {w->session, {key,guid}};
            }
            return found;
        }
        auto w = visiting;
        if (!w || w->tls != selected || w->owner.request != request) return {};
        const auto key = w->adopt(registry::locate(object), id, object);
        if (!key.incarnation) return {};
        const auto observed = registry::read<uint32_t>(object, off::GameObject::guid.offset);
        auto mutation = w->session->materialize(key, guid, origin == capture::Origin::First,
            observed, [&](uint32_t value) { return compatible(observed, value); });
        if (report && mutation && mutation->target != guid) report("substitute",request,mutation->target);
        if (mutation && epoch() == request && context() == selected)
            return {w->session, *mutation};
    } catch (...) { if (visiting) visiting->close(); }
    return {};
}

inline constexpr size_t dtor_rva(bool steam) { return steam ? 0x26a780 : 0x267490; }

inline constexpr size_t allocate_rva(bool steam) { return steam ? 0x26ffe0 : 0x26ccf0; }

inline bool Prepare(std::span<unsigned char> image, bool steam, HookRegistry& hooks,
                    Epoch active, Compatible validate, bool deposits = true) {
    const size_t table = steam ? 0x5076068 : 0x50729e8;
    const size_t dtor = dtor_rva(steam);
    const size_t allocate = allocate_rva(steam);
    auto* base = image.data();
    constexpr unsigned char dt[]{0x48,0x89,0x4c,0x24,8,0x53,0x56,0x57,0x48,0x83,0xec,0x30,0x8b,0xf2,0x48,0x8b};
    constexpr unsigned char entry[]{0x48,0x89,0x4c,0x24,8,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41};
    if (!active || (deposits && !validate) || image.size() != (steam ? 0x1a055000 : 0x1a057000) ||
        registry::read<uint32_t>(base, steam ? 0x6294fb0 : 0x628fcd0) ||
        registry::read<void*>(base,table+off::SlotManagerVtable::destroy.offset) != base+dtor ||
        registry::read<void*>(base,table+off::SlotManagerVtable::serialize.offset) != base+(steam ? 0x26ab60 : 0x267870) ||
        registry::read<void*>(base,table+off::SlotManagerVtable::afterLoad.offset) != base+(steam ? 0x26b7a0 : 0x2684b0) ||
        std::memcmp(base+dtor,dt,sizeof dt) || std::memcmp(base+allocate,entry,sizeof entry)) return false;
    if (!hooks.require({"slot.destroy",base+dtor,reinterpret_cast<void*>(DestroyHook),reinterpret_cast<void**>(&destroy)}) ||
        !hooks.require({"slot.driver",base+allocate,reinterpret_cast<void*>(DriverHook),reinterpret_cast<void**>(&driver)}) ||
        (deposits && (!registry::Prepare(image,steam,hooks) || !capture::Prepare(image,steam,select,hooks))) ||
        !archive::Prepare(image,steam,hooks,snapshot,restore)) return false;
    epoch = active;
    compatible = validate;
    managerTable = base+table;
    return true;
}
} // namespace nmb::slot_ore::world
