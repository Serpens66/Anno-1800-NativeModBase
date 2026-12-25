#pragma once
#include "groups.h"
#include "ffi_entry.h"
#include <deque>
#include "delivery.h"
#include <map>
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
    // MinHook writes at the entry only. Reserve the possible displaced
    // instructions independently of longer per-mod identity checks.
    static constexpr size_t Guard = 20;
    const bool useGlobalGate_;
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
        NmbSignature layout;
        NmbValueCallback before,after;
        NmbPointerAccess pointers;
        // The vector is sorted during planning, then remains fixed for dispatch.
        alignas(std::atomic_ref<uint64_t>::required_alignment) mutable uint64_t failures = 0;
        bool same(const Listener& b) const noexcept {
            // Permissions belong to the listener. Both fingerprints must also
            // match the image, so only their common prefix is comparable.
            return !std::memcmp(&layout,&b.layout,sizeof(layout)) &&
                !std::memcmp(bytes.data(), b.bytes.data(), (std::min)(bytes.size(), b.bytes.size()));
        }
    };
    struct Site {
        std::string name;
        void* original = nullptr;
        std::vector<const Listener*> listeners;
        std::array<size_t, MaxListeners> firstInGroup{};
        SharedDetours* host = nullptr;
        std::unique_ptr<FfiEntry> dynamic;
        size_t slot=2*Slots;
    };
    std::vector<Listener> entries_;
    std::deque<Site> sites_;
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
    void deliver(const Listener& entry,NmbCallback legacy,NmbFrame& call,uint64_t& state) noexcept {
        if (entry.signature!=NMB_GENERIC) {
            // A compact listener and a typed listener can share the same ABI.
            NmbCall c{sizeof(NmbCall),entry.signature,call.post,call.skipped,
                {int32_t(call.args[0]),int32_t(call.args[1])},int32_t(call.result),call.has_result,0};
            deliver(entry,legacy,c,state);
            call.args[0]=uint32_t(c.args[0]); call.args[1]=uint32_t(c.args[1]);
            call.result=uint32_t(c.result); call.skipped=c.skipped; call.has_result=c.has_result;
            return;
        }
        auto callback=call.post ? entry.after : entry.before;
        if (!callback) return;
        auto view=call;
        view.pointers=entry.pointers;
        view.permissions=entry.permissions;
        project_pointers(view,call,false);
        auto next=view;
        next.state=state;
        try {
            Policies::StoreScope noInheritedStore(nullptr);
            callback(&next,entry.user);
            if (allowed_frame(next,view,entry.permissions)) {
                project_pointers(next,call,true);
                next.pointers={};
                next.permissions=0;
                state=next.state;
                call=next;
                call.state=0;
                return;
            }
        } catch (...) {}
        std::atomic_ref<uint64_t>(entry.failures).fetch_add(1,std::memory_order_relaxed);
        faults_.fetch_add(1,std::memory_order_relaxed);
    }
    static bool has_result(const NmbCall& c) { return c.signature==NMB_I32_I32_I32; }
    static bool has_result(const NmbFrame& c) { return c.layout.result!=NMB_VOID; }
    static void ffi_entry(ffi_cif* cif,void* out,void** args,void* context) {
        auto& site=*static_cast<Site*>(context);
        auto& binding=*site.dynamic;
        const auto fn=reinterpret_cast<void(*)()>(binding.original.load(std::memory_order_acquire));
        NmbFrame call{};
        call.size=sizeof(call);
        call.layout=binding.layout;
        for (uint32_t i=0;i<call.layout.count;++i)
            call.args[i]=FfiEntry::read(call.layout.args[i],args[i]);
        uint64_t rawResult=0;
        const auto tag=call.layout.result;
        const uint64_t value=dispatch(site,call,[&](const NmbFrame& current) -> uint64_t {
            void* values[NMB_MAX_ARGS];
            for (uint32_t i=0;i<current.layout.count;++i)
                values[i]=const_cast<uint64_t*>(&current.args[i]);
            ffi_call(cif,fn,tag==NMB_VOID ? nullptr : &rawResult,values);
            return tag==NMB_VOID ? 0 : FfiEntry::read(tag,&rawResult);
        });
        if (tag!=NMB_VOID) {
            std::memcpy(out,&value,cif->rtype->size);
        }
    }
    struct Frame {
        const Site* site;
        Frame* previous;
        bool inCallbacks;
    };
    inline static thread_local Frame* current_ = nullptr;
    template<class Call,class Invoke>
    static auto dispatch(const Site& site, Call call, Invoke original) -> decltype(call.result) {
        DWORD lastError = GetLastError();
        auto& host = *site.host;
        if (!host.published_.load(std::memory_order_acquire) || (host.useGlobalGate_ && !delivery_active())) {
            SetLastError(lastError);
            return original(call);
        }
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
        call.has_result = has_result(call);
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
        return dispatch(site, NmbCall{sizeof(NmbCall), NMB_I32_I32_I32, 0, 0, {a,b}, 0, 0, 0},
            [fn](const NmbCall& c) { return fn(c.args[0], c.args[1]); });
    }
    template<size_t I> static void void_entry(int32_t a) {
        auto& site = *routing_[Slots + I].load(std::memory_order_acquire);
        const auto fn = reinterpret_cast<void(*)(int32_t)>(site.original);
        dispatch(site, NmbCall{sizeof(NmbCall), NMB_VOID_I32, 0, 0, {a,0}, 0, 0, 0},
            [fn](const NmbCall& c) { fn(c.args[0]); return 0; });
    }
    template<size_t... I> static auto adapters(std::index_sequence<I...>) {
        return std::array<void*, 2 * Slots>{
            reinterpret_cast<void*>(&int_entry<I>)..., reinterpret_cast<void*>(&void_entry<I>)...};
    }
public:
    explicit SharedDetours(bool useGlobalGate = false) : useGlobalGate_(useGlobalGate) {}
    // False again while the original function of the innermost site runs.
    static bool in_callback() noexcept { return current_ && current_->inCallbacks; }
    bool add(GroupPtr group, const NmbDetour& d) {
        if (!group || !group->valid() || validated_) return false;
        const bool generic=d.signature==NMB_GENERIC;
        if (d.size!=sizeof(d)) { group->reject("descriptor size mismatch"); return false; }
        const auto layout = generic ? d.layout : d.signature==NMB_I32_I32_I32
            ? NmbSignature{2,NMB_I32,{NMB_I32,NMB_I32}} : NmbSignature{1,NMB_VOID,{NMB_I32}};
        if (!FfiEntry::valid(layout) || !d.id || !ValidModuleId(d.id) || !d.rva || !d.sha256
            || std::strlen(d.sha256) != 64 || !d.bytes || d.length < 20 || d.length > 64
            || (generic ? ((!d.before && !d.after) || d.pre || d.post) :
                ((!d.pre && !d.post) || d.before || d.after || (d.signature!=NMB_I32_I32_I32 && d.signature!=NMB_VOID_I32)))
            || !valid_access(layout,d.pointers)
            || (layout.result==NMB_POINTER && ((d.permissions & NMB_EDIT_RESULT) ||
                ((d.permissions & NMB_SKIP) && !(d.pointers.replace & NMB_RESULT_BIT))))
            || (d.permissions & ~(NMB_EDIT_ARGS | NMB_EDIT_RESULT | NMB_SKIP))
            || (layout.result == NMB_VOID && (d.permissions & NMB_EDIT_RESULT))) {
            group->reject("invalid detour descriptor, signature or permissions");
            return false;
        }
        for (const auto& entry : entries_) if (entry.group->valid() && entry.group->owner == group->owner && entry.id == d.id) {
            group->reject("duplicate detour id");
            return false;
        }
        entries_.push_back({group, d.id, d.sha256, {d.bytes, d.bytes + d.length}, d.rva,
            d.signature, d.permissions, d.order, d.pre, d.post, d.user, layout,d.before,d.after,d.pointers});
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
            for (const auto& range : builtins.reservations())
                if (start < range.end && range.begin < start + Guard) {
                    e.group->reject("detour overlaps reserved host hook");
                    break;
                }
            for (const auto& spec : builtins.hooks()) {
                const auto range = *guarded_range(spec);
                if (start < range.end && range.begin < start + Guard) {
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
                if (b.rva >= a.rva + Guard) break;
                if (a.rva == b.rva && a.same(b)) continue;
                a.group->reject("incompatible or overlapping shared detours");
                b.group->reject("incompatible or overlapping shared detours");
            }
        }
        // A feature gets all its slots together. Failed groups must not
        // consume capacity or displace existing listeners at a shared site.
        std::sort(candidates.begin(), candidates.end(), [](const Listener* a, const Listener* b) {
            return std::tie(a->group->owner, a->group->id, a->rva) <
                   std::tie(b->group->owner, b->group->id, b->rva);
        });
        std::map<uint32_t,size_t> counts;
        for (size_t i = 0; i < candidates.size();) {
            auto& g = *candidates[i]->group;
            std::map<uint32_t,size_t> extra;
            do {
                const auto& e = *candidates[i++];
                if (!g.valid()) continue;
                auto& n = extra[e.rva];
                const auto existing = counts[e.rva];
                if (existing + ++n > MaxListeners)
                    g.reject("listener limit");
            } while (i < candidates.size() && candidates[i]->group.get() == &g);
            if (g.valid()) {
                for (auto [rva, n] : extra) counts[rva] += n;
            }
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
                current=&sites_.emplace_back();
                current->host=this;
                current->name="shared."+std::to_string(e.rva);
            }
            const size_t index = current->listeners.size();
            if (index >= MaxListeners) return false;
            size_t first = 0;
            while (first < index && current->listeners[first]->group != e.group) ++first;
            current->firstInGroup[index] = first;
            current->listeners.push_back(&e);
        }
        for (auto& site : sites_) {
            const auto& first=*site.listeners.front();
            auto* target=base_+first.rva;
            if (!needed(target)) continue;
            const size_t kind=first.signature-1;
            void* entry=nullptr;
            // Keep the existing fast paths for compact-only sites. Neither
            // their slot count nor the registering DLL limits typed entries.
            if (kind<2 && used[kind]<Slots && std::none_of(site.listeners.begin(),site.listeners.end(),
                [](const Listener* e){return e->signature==NMB_GENERIC;})) {
                site.slot=kind*Slots+used[kind]++;
                if (routing_[site.slot].load()) return false;
                entry=targets[site.slot];
            } else {
                site.dynamic=std::make_unique<FfiEntry>();
                if (!site.dynamic->prepare(first.layout,ffi_entry,&site)) {
                    for (auto e:site.listeners) e->group->reject("Win64 closure unavailable");
                    continue;
                }
                entry=site.dynamic->code;
            }
            if (!hooks.require({site.name.c_str(),target,entry,&site.original,0,Guard})) return false;
        }
        bound_ = true;
        return true;
    }
    // Planning only. A failed physical site disqualifies all groups that
    // require it, including their participation at other, healthy sites.
    bool reject_site(void* target, const char* why) {
        if (!bound_ || published_.load() || !why) return false;
        for (const auto& site : sites_) if (site.host && base_ + site.listeners.front()->rva == target) {
            for (const auto* e : site.listeners) e->group->reject(why);
            return true;
        }
        return false;
    }
    bool needed(void* target) const noexcept {
        for (const auto& site : sites_) if (site.host && base_ + site.listeners.front()->rva == target)
            return std::any_of(site.listeners.begin(), site.listeners.end(),
                [](const Listener* e) { return e->group->valid(); });
        return false;
    }
    bool verify() const noexcept {
        for (const auto& site : sites_) for (const auto* e : site.listeners)
            if (e->group->valid() && !matches(*e)) return false;
        // The backend has now filled the original slots. Publish them before
        // applying the queue, even when the batch subsequently fails halfway.
        for (size_t i = 0; i < sites_.size(); ++i) if (sites_[i].host && needed(base_ + sites_[i].listeners.front()->rva)) {
            auto& site=sites_[i];
            if (!site.original) return false;
            if (site.dynamic) site.dynamic->original.store(site.original,std::memory_order_release);
            else routing_[site.slot].store(const_cast<Site*>(&site),std::memory_order_release);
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
        for (const auto& e : entries_) f(*e.group, e.id.c_str(), e.order, e.rva, e.signature,e.pointers);
    }
};
} // namespace nmb
