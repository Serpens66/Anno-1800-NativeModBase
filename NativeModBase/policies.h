#pragma once
#include "module_api.h"
#include "module_id.h"
#include "session_data_api.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <cstddef>

namespace nmb {
/* Registration finishes before any hook is enabled. publish() freezes it. */
class Policies {
public:
    // The executing policy supplies the namespace, including on nested delivery.
    inline static thread_local const std::string* currentStore{};
    struct StoreScope {
        const std::string* outer = currentStore;
        explicit StoreScope(const std::string* id) { currentStore = id; }
        ~StoreScope() { currentStore = outer; }
    };
    using FaultSink = void (*)(const char*, const char*, const char*) noexcept;
    explicit Policies(const std::vector<NmbCapability>& caps) : caps_(caps) {}
    bool begin(const char* id) {
        if (published_.load() || registering_ || !id || !ValidModuleId(id)) return false;
        if (std::find(ids_.begin(), ids_.end(), id) != ids_.end()) return false;
        owner_ = id; first_ = entries_.size(); failed_ = false; registering_ = true;
        return true;
    }
    bool subscribe(const char* id, NmbPolicy callback, void* user) {
        return add(id, callback, user, nullptr, nullptr);
    }
    // These callbacks share the module's identity, rollback and dependency
    // checks. There is no generic policy vote for a module's private record.
    bool subscribe_save_data(NmbSaveDataLoad load, NmbSaveDataCapture capture, void* user) {
        return add(NMB_CAP_SAVE_DATA, nullptr, user, load, capture);
    }
    template<class Visitor>
    void visit_save_data(Visitor&& visit) noexcept {
        if (!published_.load(std::memory_order_acquire)) return;
        const auto* cap = find(NMB_CAP_SAVE_DATA);
        if (!cap || cap->state == NMB_CAP_UNAVAILABLE) return;
        for (const auto& entry : entries_) {
            if (!entry.load) continue;
            try {
                if (const char* error = visit(entry.owner, entry.load, entry.capture, entry.user))
                    fault(entry, error);
            } catch (...) { fault(entry, "save data C++ exception"); }
        }
    }
private:
    bool add(const char* id, NmbPolicy callback, void* user, NmbSaveDataLoad load, NmbSaveDataCapture capture) {
        if (!registering_ || failed_) return false;
        const auto* cap = find(id);
        const bool valid = cap && (!std::strcmp(id, NMB_CAP_SAVE_DATA)
            ? load && capture && cap->payload_version == NMB_SAVE_DATA_VERSION : callback != nullptr);
        if (!valid || cap->state == NMB_CAP_UNAVAILABLE || entries_.size() == 128) {
            failed_ = true; return false;
        }
        if (std::any_of(entries_.begin() + first_, entries_.end(), [&](const Entry& e) { return e.capability == id; })) {
            failed_ = true; return false;
        }
        try {
            entries_.push_back({owner_, id, callback, user, load, capture});
            return true;
        } catch (...) {
            failed_ = true;
            return false;
        }
    }
public:
    bool finish(bool accepted) {
        if (!registering_) return false;
        const bool ok = accepted && !failed_ && entries_.size() != first_;
        if (!ok) entries_.resize(first_);
        else ids_.push_back(owner_);
        registering_ = false;
        return ok;
    }
    void publish() {
        if (registering_) return;
        std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) { return a.owner < b.owner; });
        for (auto& entry : entries_) {
            entry.hasStore = std::any_of(entries_.begin(), entries_.end(), [&](const Entry& e) {
                return e.owner == entry.owner && e.capability == NMB_CAP_SESSION_DATA;
            });
        }
        published_.store(true, std::memory_order_release);
    }
    uint32_t dispatch(const NmbEvent& event) noexcept {
        if (!published_.load(std::memory_order_acquire)) return 0;
        const auto* cap = find(event.capability);
        if (!cap || cap->state == NMB_CAP_UNAVAILABLE) return 0;
        // Per-callback value copies contain accidental const_cast writes. This
        // is not a sandbox against arbitrary native code or retained pointers.
        constexpr size_t MaxPayload=NMB_MAX_PAYLOAD;
        if (event.payload_size>MaxPayload || (event.payload_size && !event.payload)) { ++faults_; return 0; }
        alignas(std::max_align_t) std::array<unsigned char,MaxPayload> baseline{}, copy{};
        if (event.payload_size) std::memcpy(baseline.data(),event.payload,event.payload_size);
        uint32_t votes = 0;
        for (const auto& entry : entries_) {
            if (!entry.callback || entry.capability != event.capability) continue;
            try {
                if (event.payload_size) std::memcpy(copy.data(),baseline.data(),event.payload_size);
                NmbEvent snapshot{event.size,event.payload_size,event.capability,event.sequence,
                    event.payload_size ? copy.data() : nullptr};
                StoreScope scope(entry.hasStore ? &entry.owner : nullptr);
                const auto vote = entry.callback(&snapshot, entry.user);
                if (snapshot.size!=event.size || snapshot.payload_size!=event.payload_size
                    || snapshot.capability!=event.capability || snapshot.sequence!=event.sequence
                    || snapshot.payload!=(event.payload_size ? copy.data() : nullptr)
                    || (event.payload_size && std::memcmp(copy.data(),baseline.data(),event.payload_size))) fault(entry,"mutated snapshot");
                else if (vote & ~cap->allowed_votes) fault(entry, "invalid vote");
                else votes |= vote;
            } catch (...) { fault(entry, "C++ exception"); }
        }
        return votes;
    }
    const NmbCapability* find(const char* id) const noexcept {
        if (!id) return nullptr;
        for (const auto& cap : caps_) if (std::strcmp(cap.id, id) == 0) return &cap;
        return nullptr;
    }
    size_t size() const noexcept { return entries_.size(); }
    bool wants(const char* id) const noexcept {
        if (!id) return false;
        return std::any_of(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.capability == id; });
    }
    /* A dependency changed during external module initialization. Reject whole
       dependent transactions, retaining unrelated modules and loaded code. */
    void reject_unavailable() {
        if (published_.load() || registering_) return;
        for (auto it=ids_.begin();it!=ids_.end();) {
            const auto& id=*it;
            const bool unavailable=std::any_of(entries_.begin(),entries_.end(),[&](const Entry& entry) {
                const auto* cap=find(entry.capability.c_str());
                return entry.owner==id && (!cap || cap->state==NMB_CAP_UNAVAILABLE);
            });
            if(unavailable) {
                entries_.erase(std::remove_if(entries_.begin(),entries_.end(),[&](const Entry& entry){return entry.owner==id;}),entries_.end());
                it=ids_.erase(it);
            } else ++it;
        }
    }
    uint64_t faults() const noexcept { return faults_.load(); }
    void set_fault_sink(FaultSink sink) noexcept {
        if (!published_.load()) faultSink_ = sink;
    }
private:
    struct Entry {
        std::string owner, capability;
        NmbPolicy callback;
        void* user;
        NmbSaveDataLoad load;
        NmbSaveDataCapture capture;
        bool hasStore{};
    };
    void fault(const Entry& entry, const char* reason) noexcept {
        // Bound hot-path logging; the aggregate counter retains every failure.
        if (faults_.fetch_add(1) < 16 && faultSink_) faultSink_(entry.owner.c_str(), entry.capability.c_str(), reason);
    }
    const std::vector<NmbCapability>& caps_;
    std::vector<Entry> entries_;
    std::vector<std::string> ids_;
    std::string owner_;
    size_t first_ = 0;
    bool registering_ = false, failed_ = false;
    std::atomic<bool> published_{false};
    std::atomic<uint64_t> faults_{0};
    FaultSink faultSink_ = nullptr;
};
} // namespace nmb
