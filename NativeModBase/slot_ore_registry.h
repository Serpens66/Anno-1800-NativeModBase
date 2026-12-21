#pragma once
#include "layouts/offsets.h"

#include "slot_ore_session.h"
#include "delivery.h"
#include "hook_registry.h"
#include <Windows.h>
#include <memory>
#include <set>

namespace nmb::slot_ore::registry {
namespace off = anno1800::game;
using Bind = void(*)(void*, void*);
using Remove = void(*)(void*, uint64_t);
using Visit = void(*)(void*);
using Locate = void*(*)(void*);
inline Locate locate{};
using Find = void*(*)(void*, uint64_t);
inline Bind bindOriginal{};
inline Remove eraseOriginal{}, dropOriginal{};
inline Visit flushOriginal{}, clearOriginal{};
inline Find find{};

template<class T>
T read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const uint8_t*>(ptr) + offset, sizeof value);
    return value;
}
inline bool blocked(void* bucket) noexcept { return read<uint8_t>(bucket, off::SlotRegistryBucket::blocked.offset) != 0; }
inline bool deferred(void* bucket) noexcept {
    return read<uint8_t>(bucket, off::SlotRegistryBucket::visiting.offset) || read<uint8_t>(bucket, off::SlotRegistryBucket::deferred.offset);
}

// One state per explicitly admitted, initially empty category bucket.
// The directory pins only host state across sequential worker handoffs.
// The world owner still owes exclusion of simultaneous native mutation.
class Tracker {
    void* const bucket_;
    const std::shared_ptr<Session> session_;
    mutable std::mutex guard_;
    std::map<uint64_t, Binding> active_;
    std::set<uint64_t> pending_;
    const bool attached_;
    bool closed_ = false;
    enum class Phase { Idle, Bind, Flush, Erase };
    Phase phase_ = Phase::Idle;
    DWORD thread_{};
    unsigned depth_{};

    void invalidate() {
        closed_ = true;
        active_.clear();
        pending_.clear();
        session_->retire();
    }
    void install(uint64_t id) {
        const auto key = session_->bind(id);
        if (!key.incarnation) return invalidate();
        active_.insert_or_assign(id, key);
    }
    void remove(uint64_t id) {
        if (auto it = active_.find(id); it != active_.end()) {
            session_->unbind(it->second);
            active_.erase(it);
        }
    }
    bool enter(Phase phase) {
        if (closed_) return false;
        if (depth_) {
            // Flush invokes owning erase, which in turn invokes unlink.
            if (phase != Phase::Erase || phase_ == Phase::Bind ||
                thread_ != GetCurrentThreadId() || depth_ >= 32) {
                invalidate();
                return false;
            }
        } else {
            if (!session_->beginRegistryChange()) {
                invalidate();
                return false;
            }
            phase_ = phase;
            thread_ = GetCurrentThreadId();
        }
        ++depth_;
        return true;
    }
    void leave() {
        if (!closed_ && !--depth_) {
            phase_ = Phase::Idle;
            session_->endRegistryChange();
        }
    }
public:
    Tracker(void* bucket, std::shared_ptr<Session> session, bool attached)
        : bucket_(bucket), session_(std::move(session)), attached_(attached) {}
    void clearArea() {
        std::lock_guard lock(guard_);
        if (!attached_ || depth_) return invalidate();
        // One area may disappear while others in the same world survive.
        while (!active_.empty()) remove(active_.begin()->first);
        pending_.clear();
    }
    Binding adopt(uint64_t id, void* object) {
        std::lock_guard lock(guard_);
        if (closed_ || depth_ || !id || !object || blocked(bucket_) ||
            find(bucket_, id) != object) return {};
        if (!active_.contains(id)) {
            if (!attached_ || pending_.contains(id)) return {};
            install(id);
        }
        return closed_ ? Binding{} : active_.at(id);
    }
    void fail() {
        std::lock_guard lock(guard_);
        if (!closed_) invalidate();
    }
    Binding resolve(const Session* session, uint64_t id, void* object) const {
        std::lock_guard lock(guard_);
        if (closed_ || depth_ || session != session_.get() || !object) return {};
        const auto it = active_.find(id);
        // The audited lookup is a leaf. Compare, never dereference its result.
        if (it == active_.end() || find(bucket_, id) != object) return {};
        return it->second;
    }
    bool begin(bool flush) {
        std::lock_guard lock(guard_);
        return enter(flush ? Phase::Flush : Phase::Bind);
    }
    bool revoke(uint64_t id) {
        std::lock_guard lock(guard_);
        if (!enter(Phase::Erase)) return false;
        remove(id);
        return true;
    }
    void removed() {
        std::lock_guard lock(guard_);
        leave();
    }
    void bound(uint64_t id, void* object, bool staged) {
        std::lock_guard lock(guard_);
        if (closed_) return;
        if (!id || blocked(bucket_) || staged != deferred(bucket_)) return invalidate();
        if (staged) pending_.insert(id);
        else if (find(bucket_, id) == object) install(id);
        else return invalidate();
        leave();
    }
    void flushed() {
        std::lock_guard lock(guard_);
        if (closed_) return;
        if (blocked(bucket_) || deferred(bucket_) || read<uint64_t>(bucket_, off::SlotRegistryBucket::deferredCount.offset) ||
            read<uintptr_t>(bucket_, off::SlotRegistryBucket::eraseBegin.offset) != read<uintptr_t>(bucket_, off::SlotRegistryBucket::eraseEnd.offset)) return invalidate();
        // Flush writes directly to the primary map before draining queued
        // erases. Reconcile only the affected keys after the complete drain.
        for (const auto id : pending_) {
            if (find(bucket_, id)) install(id);
            else remove(id);
            if (closed_) return;
        }
        pending_.clear();
        leave();
    }
};

class Scope {
    inline static std::mutex directoryGuard_;
    inline static std::map<void*, std::shared_ptr<Tracker>> directory_;
    void* const bucket_;
    std::shared_ptr<Tracker> state_;
public:
    enum class Admission { Empty, AllocationVisit };
    Scope(void* bucket, const std::shared_ptr<Session>& session,
          Admission admission = Admission::Empty) : bucket_(bucket) {
        const bool visiting = admission == Admission::AllocationVisit;
        std::lock_guard lock(directoryGuard_);
        if (!bucket || !session || !find || directory_.contains(bucket) ||
            blocked(bucket) || (!visiting && (deferred(bucket) || read<uint64_t>(bucket, off::SlotRegistryBucket::primaryCount.offset))) ||
            read<uint64_t>(bucket, off::SlotRegistryBucket::deferredCount.offset) ||
            read<uintptr_t>(bucket, off::SlotRegistryBucket::eraseBegin.offset) != read<uintptr_t>(bucket, off::SlotRegistryBucket::eraseEnd.offset)) return;
        state_ = std::make_shared<Tracker>(bucket, session, visiting);
        directory_.emplace(bucket, state_);
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    ~Scope() {
        if (!state_) return;
        std::lock_guard lock(directoryGuard_);
        state_->fail();
        directory_.erase(bucket_);
    }
    Binding adopt(uint64_t id, void* object) {
        return state_ ? state_->adopt(id, object) : Binding{};
    }
    explicit operator bool() const noexcept { return !!state_; }
    static std::shared_ptr<Tracker> match(void* bucket) {
        std::lock_guard lock(directoryGuard_);
        const auto it = directory_.find(bucket);
        return it == directory_.end() ? nullptr : it->second;
    }
    Binding resolve(const Session* session, uint64_t id, void* object) const {
        return state_ ? state_->resolve(session, id, object) : Binding{};
    }
};

// Only within an owned object and world scope. The native area selector
// can change TLS temporarily. Its callability at other sites is unproven.
inline Binding bindingFor(const Session* session, void* object) {
    if (!session || !object || !locate || read<int16_t>(object, off::GameObject::category.offset) != 4) return {};
    const auto id = read<uint64_t>(object, off::GameObject::identity.offset);
    if (!id) return {};
    auto tracker = Scope::match(locate(object));
    return tracker ? tracker->resolve(session, id, object) : Binding{};
}

inline std::shared_ptr<Tracker> owner(void* bucket) {
    const auto error = GetLastError();
    auto result = delivery_active() ? Scope::match(bucket) : nullptr;
    SetLastError(error);
    return result;
}

inline void BindHook(void* bucket, void* object) {
    auto scope = owner(bucket);
    if (!scope || blocked(bucket)) return bindOriginal(bucket, object);
    const auto id = read<uint64_t>(object, off::GameObject::identity.offset);
    const bool staged = deferred(bucket);
    const auto before = GetLastError();
    const bool observe = scope->begin(false);
    SetLastError(before);
    bindOriginal(bucket, object);
    const auto after = GetLastError();
    if (observe) {
        try { scope->bound(id, object, staged); }
        catch (...) { scope->fail(); }
    }
    SetLastError(after);
}
inline void FlushHook(void* bucket) {
    auto scope = owner(bucket);
    if (!scope) return flushOriginal(bucket);
    const auto before = GetLastError();
    const bool observe = scope->begin(true);
    SetLastError(before);
    flushOriginal(bucket);
    const auto after = GetLastError();
    if (observe) {
        try { scope->flushed(); }
        catch (...) { scope->fail(); }
    }
    SetLastError(after);
}
inline void removeWith(Remove original, void* bucket, uint64_t id) {
    auto scope = owner(bucket);
    if (!scope || blocked(bucket)) return original(bucket, id);
    const auto before = GetLastError();
    const bool observe = scope->revoke(id);
    SetLastError(before);
    original(bucket, id);
    const auto after = GetLastError();
    if (observe) scope->removed();
    SetLastError(after);
}
inline void EraseHook(void* bucket, uint64_t id) {
    // Erase may recycle storage while the old key is still visible.
    removeWith(eraseOriginal, bucket, id);
}
inline void DropHook(void* bucket, uint64_t id) {
    removeWith(dropOriginal, bucket, id);
}
inline void ClearHook(void* bucket) {
    if (auto scope = owner(bucket)) {
        const auto before = GetLastError();
        scope->clearArea();
        SetLastError(before);
    }
    clearOriginal(bucket);
}

struct Sites { size_t bind, erase, drop, flush, clear, lookup; };
inline constexpr Sites Ubisoft{0xc21e40,0xc21a70,0xc21ea0,0xc22cc0,0xc20d60,0xc21c50};
inline constexpr Sites Steam{0xc257e0,0xc25410,0xc25840,0xc26660,0xc24700,0xc255f0};

// Require exact-profile verification before registering any physical hook.
inline bool Prepare(std::span<unsigned char> image, bool steam, HookRegistry& hooks) {
    const auto p = steam ? Steam : Ubisoft;
    auto* base = image.data();
    const auto matches = [&](size_t at, const char (&bytes)[17]) {
        return at <= image.size() && image.size() - at >= 16 && !std::memcmp(base + at, bytes, 16);
    };
    if (!matches(p.bind, "\x40\x53\x48\x83\xec\x30\x80\xb9\xb0\x00\x00\x00\x00\x48\x8b\xda") ||
        !matches(p.erase, "\x48\x89\x5c\x24\x20\x48\x89\x54\x24\x10\x56\x48\x83\xec\x20\x80") ||
        !matches(p.drop, "\x48\x89\x54\x24\x10\x53\x48\x83\xec\x20\x80\xb9\xb0\x00\x00\x00") ||
        !matches(p.flush, "\x40\x53\x56\x57\x48\x83\xec\x40\x48\x8b\x79\x60\x48\x8b\xf1\x4c") ||
        !matches(p.clear, "\x48\x89\x5c\x24\x18\x55\x57\x41\x57\x48\x83\xec\x20\x48\x8b\x05") ||
        !matches(p.lookup, "\x48\x89\x7c\x24\x08\x80\xb9\xb0\x00\x00\x00\x00\x4c\x8b\xc9\x0f")) return false;
    const size_t locator = steam ? 0xc0e5a0 : 0xc0ac00;
    constexpr unsigned char category[]{
        0x48,0x0f,0xbf,0x46,0x0e,0x48,0x69,0xc8,0xb8,0,0,0,0x4c,0x8d,0x42,0x40,0x4c,0x03,0xc1};
    if (image.size() < locator + 0xee ||
        !matches(locator, "\x48\x89\x5c\x24\x18\x48\x89\x74\x24\x20\x57\x48\x83\xec\x40\x48") ||
        std::memcmp(base + locator + 0x6c, category, sizeof category) ||
        base[locator + 0x48] != 0xe8 ||
        static_cast<int64_t>(locator + 0x4d) + read<int32_t>(base, locator + 0x49) !=
            (steam ? 0x25fd30 : 0x25ca40)) return false;
    const auto add = [&](const char* name, size_t at, auto detour, auto& original) {
        return hooks.require({name, base + at, reinterpret_cast<void*>(detour),
                              reinterpret_cast<void**>(&original)});
    };
    if (!add("slot.bind", p.bind, BindHook, bindOriginal) ||
        !add("slot.erase", p.erase, EraseHook, eraseOriginal) ||
        !add("slot.drop", p.drop, DropHook, dropOriginal) ||
        !add("slot.flush", p.flush, FlushHook, flushOriginal) ||
        !add("slot.clear", p.clear, ClearHook, clearOriginal)) return false;
    locate = reinterpret_cast<Locate>(base + locator);
    find = reinterpret_cast<Find>(base + p.lookup);
    return true;
}
} // namespace nmb::slot_ore::registry
