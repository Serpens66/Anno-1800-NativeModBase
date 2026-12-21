#pragma once
#include "groups.h"
#include "policies.h"
#include "hook_registry.h"
#include "module_id.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace nmb {
// The process claim guarantees one installation. Sites and original-call storage
// must outlive even a partially enabled batch. No callbacks until publish().
class SharedDetours {
    static constexpr size_t Slots = 32, MaxListeners = 64, MaxDepth = 16;
    static bool executable(unsigned char* base, size_t size, uint32_t rva, size_t span) noexcept {
        if (!base || !rva || rva >= size || span > size - rva ||
            size > (std::numeric_limits<uintptr_t>::max)() - reinterpret_cast<uintptr_t>(base)) return false;
        MEMORY_BASIC_INFORMATION info{};
        const auto address = reinterpret_cast<uintptr_t>(base) + rva;
        if (!VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info))
            || info.AllocationBase != base || info.State != MEM_COMMIT || info.Type != MEM_IMAGE
            || (info.Protect & PAGE_GUARD)) return false;
        const DWORD mode = info.Protect & 0xffu;
        if (mode != PAGE_EXECUTE_READ && mode != PAGE_EXECUTE_READWRITE && mode != PAGE_EXECUTE_WRITECOPY)
            return false;
        const auto offset = address - reinterpret_cast<uintptr_t>(info.BaseAddress);
        return offset < info.RegionSize && span <= info.RegionSize - offset;
    }
    struct Listener {
        GroupPtr group;
        std::string id, sha;
        std::vector<uint8_t> bytes;
        uint32_t rva, signature, permissions;
        int32_t order;
        NmbCallback pre, post;
        void* user;
        // The vector is sorted during planning, then remains fixed for dispatch.
        alignas(std::atomic_ref<uint64_t>::required_alignment) mutable uint64_t failures = 0;
        bool same(const Listener& b) const noexcept {
            return signature == b.signature && bytes == b.bytes && permissions == b.permissions;
        }
    };
    struct Site {
        std::string name;
        void* original = nullptr;
        std::vector<const Listener*> listeners;
        std::array<size_t, MaxListeners> firstInGroup{};
        SharedDetours* host = nullptr;
    };
    std::vector<Listener> entries_;
    std::array<Site, 2 * Slots> sites_;
    inline static std::array<std::atomic<Site*>, 2 * Slots> routing_{};
    std::atomic<bool> published_{false};
    std::atomic<uint64_t> faults_{0};
    unsigned char* base_ = nullptr;
    size_t size_ = 0;
    bool validated_ = false, bound_ = false;

    bool matches(const Listener& e) const noexcept {
        // The pinned decoder reads one more instruction after the stolen prefix.
        if (!executable(base_, size_, e.rva, (std::max)(size_t{40}, e.bytes.size()))) return false;
        uint8_t bytes[64];
        SIZE_T got = 0;
        return ReadProcessMemory(GetCurrentProcess(), base_ + e.rva, bytes, e.bytes.size(), &got)
            && got == e.bytes.size() && !std::memcmp(bytes, e.bytes.data(), got);
    }

    static bool allowed(const NmbCall& next, const NmbCall& old, uint32_t permissions) noexcept {
        if (next.size != old.size || next.signature != old.signature || next.post != old.post
            || next.skipped > 1 || next.skipped < old.skipped) return false;
        const bool expectsResult = old.signature == NMB_I32_I32_I32 && (old.post || next.skipped);
        if (next.has_result != uint32_t(expectsResult)) return false;
        if (old.signature == NMB_VOID_I32 && (next.args[1] || next.result)) return false;
        const bool changedArgs = next.args[0] != old.args[0] || next.args[1] != old.args[1];
        if (changedArgs && (old.post || !(permissions & NMB_EDIT_ARGS))) return false;
        if (next.skipped != old.skipped) return !old.post && (permissions & NMB_SKIP);
        return next.result == old.result || ((old.post || old.skipped) && (permissions & NMB_EDIT_RESULT));
    }
    void deliver(const Listener& entry, NmbCallback callback, NmbCall& call, uint64_t& state) noexcept {
        if (!callback) return;
        auto next = call;
        next.state = state;
        try {
            Policies::StoreScope noInheritedStore(nullptr);
            callback(&next, entry.user);
            if (allowed(next, call, entry.permissions)) {
                state = next.state;
                call = next;
                call.state = 0;
                return;
            }
        } catch (...) { /* A bad callback cannot invalidate a prior vote. */ }
        std::atomic_ref<uint64_t>(entry.failures).fetch_add(1, std::memory_order_relaxed);
        faults_.fetch_add(1, std::memory_order_relaxed);
    }
    struct Frame {
        const Site* site;
        Frame* previous;
        bool inCallbacks;
    };
    inline static thread_local Frame* current_ = nullptr;
    template<class Invoke>
    static int32_t dispatch(const Site& site, NmbCall call, Invoke original) {
        DWORD lastError = GetLastError();
        auto& host = *site.host;
        if (!host.published_.load(std::memory_order_acquire)) return original(call);
        size_t depth = 0;
        for (auto f = current_; f; f = f->previous) {
            if (++depth >= MaxDepth || (f->site == &site && f->inCallbacks)) {
                SetLastError(lastError);
                return original(call);
            }
        }
        Frame frame{&site, current_, true};
        current_ = &frame;
        struct Restore {
            Frame* previous;
            ~Restore() { current_ = previous; }
        } restore{frame.previous};

        const Listener* active[MaxListeners];
        uint64_t states[MaxListeners]{};
        size_t count = 0;
        // A group can have more than one subscription at this site. Sample its
        // flag once so a concurrent toggle never splits a single invocation.
        size_t index = 0;
        bool enabled[MaxListeners];
        for (auto entry : site.listeners) {
            const size_t first = site.firstInGroup[index];
            enabled[index] = first == index ? entry->group->active() : enabled[first];
            if (enabled[index++]) active[count++] = entry;
        }
        for (size_t i = 0; i < count; ++i) {
            SetLastError(lastError);
            host.deliver(*active[i], active[i]->pre, call, states[i]);
        }
        if (!call.skipped) {
            frame.inCallbacks = false; // Natural recursion of the original is independent.
            SetLastError(lastError);
            call.result = original(call);
            lastError = GetLastError();
            frame.inCallbacks = true;
        }
        call.post = 1;
        call.has_result = call.signature == NMB_I32_I32_I32;
        for (size_t i = 0; i < count; ++i) {
            SetLastError(lastError);
            host.deliver(*active[i], active[i]->post, call, states[i]);
        }
        SetLastError(lastError);
        return call.result;
    }

    template<size_t I> static int32_t int_entry(int32_t a, int32_t b) {
        auto& site = *routing_[I].load(std::memory_order_acquire);
        const auto fn = reinterpret_cast<int32_t(*)(int32_t,int32_t)>(site.original);
        return dispatch(site, {sizeof(NmbCall), NMB_I32_I32_I32, 0, 0, {a,b}, 0, 0, 0},
            [fn](const NmbCall& c) { return fn(c.args[0], c.args[1]); });
    }
    template<size_t I> static void void_entry(int32_t a) {
        auto& site = *routing_[Slots + I].load(std::memory_order_acquire);
        const auto fn = reinterpret_cast<void(*)(int32_t)>(site.original);
        dispatch(site, {sizeof(NmbCall), NMB_VOID_I32, 0, 0, {a,0}, 0, 0, 0},
            [fn](const NmbCall& c) { fn(c.args[0]); return 0; });
    }
    template<size_t... I> static auto adapters(std::index_sequence<I...>) {
        return std::array<void*, 2 * Slots>{
            reinterpret_cast<void*>(&int_entry<I>)..., reinterpret_cast<void*>(&void_entry<I>)...};
    }
public:
    bool add(GroupPtr group, const NmbDetour& d) {
        if (!group || !group->valid() || validated_) return false;
        if (d.size != sizeof(d) || !d.id || !ValidModuleId(d.id) || !d.rva || !d.sha256
            || std::strlen(d.sha256) != 64 || !d.bytes || d.length < 20 || d.length > 64
            || (!d.pre && !d.post) || (d.signature != NMB_I32_I32_I32 && d.signature != NMB_VOID_I32)
            || (d.permissions & ~(NMB_EDIT_ARGS | NMB_EDIT_RESULT | NMB_SKIP))
            || (d.signature == NMB_VOID_I32 && (d.permissions & NMB_EDIT_RESULT))) {
            group->reject("invalid detour descriptor, signature or permissions");
            return false;
        }
        for (const auto& entry : entries_) if (entry.group->valid() && entry.group->owner == group->owner && entry.id == d.id) {
            group->reject("duplicate detour id");
            return false;
        }
        entries_.push_back({group, d.id, d.sha256, {d.bytes, d.bytes + d.length}, d.rva,
            d.signature, d.permissions, d.order, d.pre, d.post, d.user});
        return true;
    }
    void validate(unsigned char* base, size_t imageSize, const char* sha, const HookRegistry& builtins) {
        if (validated_) return;
        validated_ = true;
        base_ = base;
        size_ = imageSize;
        std::sort(entries_.begin(), entries_.end(), [](const Listener& a, const Listener& b) {
            return std::tie(a.rva, a.order, a.group->owner, a.id) < std::tie(b.rva, b.order, b.group->owner, b.id);
        });
        for (auto& e : entries_) {
            if (!e.group->valid()) continue;
            if (builtins.rejection()) {
                e.group->reject("reserved host ranges could not be verified");
                continue;
            }
            if (!sha || e.sha != sha || !matches(e)) {
                e.group->reject("detour image, executable range or live bytes mismatch");
                continue;
            }
            const auto start = reinterpret_cast<uintptr_t>(base) + e.rva;
            for (const auto& spec : builtins.hooks()) {
                const auto range = *guarded_range(spec);
                if (start < range.end && range.begin < start + e.bytes.size()) {
                    e.group->reject("detour overlaps reserved host hook");
                    break;
                }
            }
        }
        // Keep a fixed candidate set so that conflicting descriptions have no
        // implicit winner through registration or comparison order.
        std::vector<const Listener*> candidates;
        for (const auto& e : entries_) if (e.group->valid()) candidates.push_back(&e);
        for (size_t i = 0; i < candidates.size(); ++i) {
            const auto& a = *candidates[i];
            for (size_t j = i + 1; j < candidates.size(); ++j) {
                const auto& b = *candidates[j];
                if (b.rva >= a.rva + a.bytes.size()) break;
                if (a.rva == b.rva && a.same(b)) continue;
                a.group->reject("incompatible or overlapping shared detours");
                b.group->reject("incompatible or overlapping shared detours");
            }
        }
        size_t used[2]{};
        for (size_t i = 0; i < candidates.size();) {
            size_t end = i, live = 0;
            while (end < candidates.size() && candidates[i]->rva == candidates[end]->rva)
                if (candidates[end++]->group->valid()) ++live;
            if (live) {
                auto& n = used[candidates[i]->signature - 1];
                if (live > MaxListeners || n >= Slots) {
                    for (size_t j = i; j < end; ++j)
                        candidates[j]->group->reject(live > MaxListeners ? "listener limit" : "detour slot limit");
                } else ++n;
            }
            i = end;
        }
    }
    bool require(HookRegistry& hooks) {
        if (!validated_ || bound_) return false;
        const auto targets = adapters(std::make_index_sequence<Slots>{});
        size_t used[2]{};
        Site* current = nullptr;
        for (const auto& e : entries_) {
            if (!e.group->valid()) continue;
            if (!current || current->listeners.front()->rva != e.rva) {
                const size_t kind = e.signature - 1;
                if (used[kind] >= Slots) return false;
                const size_t slot = kind * Slots + used[kind]++;
                auto& site = sites_[slot];
                if (routing_[slot].load()) return false;
                site.host = this;
                site.name = "shared." + std::to_string(e.rva);
                // No patch above the entry. Host checks actual backend write
                // span against this exact range before queueing any writes.
                if (!hooks.require({site.name.c_str(), base_ + e.rva, targets[slot], &site.original, 0, e.bytes.size()}))
                    return false;
                current = &site;
            }
            const size_t index = current->listeners.size();
            if (index >= MaxListeners) return false;
            size_t first = 0;
            while (first < index && current->listeners[first]->group != e.group) ++first;
            current->firstInGroup[index] = first;
            current->listeners.push_back(&e);
        }
        for (size_t i = 0; i < sites_.size(); ++i) if (sites_[i].host)
            routing_[i].store(&sites_[i], std::memory_order_release);
        bound_ = true;
        return true;
    }
    bool verify() const noexcept {
        for (const auto& site : sites_) if (site.host && !matches(*site.listeners.front())) return false;
        // The backend has now filled the original slots. Publish them before
        // applying the queue, even when the batch subsequently fails halfway.
        for (size_t i = 0; i < sites_.size(); ++i) if (sites_[i].host) {
            Site* slot = routing_[i].load();
            if (slot != &sites_[i] || !slot->original) return false;
            routing_[i].store(slot, std::memory_order_release);
        }
        return bound_;
    }
    void publish() noexcept { if (bound_) published_.store(true, std::memory_order_release); }
    uint64_t faults() const noexcept { return faults_.load(std::memory_order_relaxed); }
    uint64_t faults(const Group& group, const char* id) const noexcept {
        if (id) for (const auto& entry : entries_) if (entry.group.get() == &group && entry.id == id)
            return std::atomic_ref<uint64_t>(entry.failures).load(std::memory_order_relaxed);
        return 0;
    }
    template<class F> void visit(F f) const {
        for (const auto& e : entries_) f(*e.group, e.id.c_str(), e.order, e.rva, e.signature);
    }
};
} // namespace nmb
