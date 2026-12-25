#pragma once
#include "module_api.h"
#include "groups.h"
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
        owner_ = id;
        first_ = entries_.size();
        firstGroup_ = groups_.size();
        explicitGroups_ = false;
        registering_ = true;
        return true;
    }
    bool begin_group(const char* id) {
        if (!registering_ || current_ || !id || !ValidModuleId(id)) return false;
        if (std::any_of(groups_.begin()+firstGroup_, groups_.end(),
                [&](const GroupPtr& g) { return g->id == id; })) return false;
        start(id);
        explicitGroups_ = true;
        return true;
    }
    GroupPtr current_group() const noexcept { return current_; }
    const std::vector<GroupPtr>& groups() const noexcept { return groups_; }
    template<class F>
    void visit_bindings(F f) const {
        for (const auto& binding : bindings_) f(*binding.group, binding.capability.c_str());
    }
    bool external() noexcept {
        if (!explicitGroups_ || !current_ || !current_->valid()) return false;
        external_ = true;
        return true;
    }
    bool requested_here(const char* capability) const noexcept {
        return registering_ && current_ && std::any_of(entries_.begin()+firstEntry_,entries_.end(),
            [&](const Entry& e){ return e.capability==capability; });
    }
    bool submit_group(bool accepted = true) {
        if (!explicitGroups_ || !current_) return false;
        return close(accepted);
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
    void start(const char* id) {
        auto group = std::make_shared<Group>(owner_, id);
        groups_.push_back(group);
        current_ = group;
        firstEntry_ = entries_.size();
        external_ = false;
    }
    bool close(bool accepted) {
        if (!accepted && current_->valid()) current_->reject("withdrawn by module");
        if (!external_ && firstEntry_ == entries_.size() && current_->valid()) current_->reject("empty group");
        const bool ok = current_->valid();
        if (!ok) entries_.resize(firstEntry_);
        current_.reset();
        return ok;
    }
    bool add(const char* id, NmbPolicy callback, void* user, NmbSaveDataLoad load, NmbSaveDataCapture capture) {
        if (!registering_ || (!current_ && explicitGroups_)) return false;
        // A module using subscribe alone gets one implicit all-or-nothing group.
        if (!current_) start("default");
        if (!current_->valid()) return false;
        // Record the attempted binding before validation. Only host-owned data
        // survives a rollback, including for implicit groups whose DLL unloads.
        const char* name = id ? id : "";
        if (std::none_of(bindings_.begin(), bindings_.end(), [&](const Binding& b) {
                return b.group == current_ && b.capability == name;
            })) bindings_.push_back({current_, name});
        current_->toggleable = false; // Built-in operations may outlive individual calls.
        const auto* cap = find(id);
        const bool valid = cap && (!std::strcmp(id, NMB_CAP_SAVE_DATA)
            ? load && capture && cap->payload_version == NMB_SAVE_DATA_VERSION : callback != nullptr);
        if (!valid || cap->state == NMB_CAP_UNAVAILABLE || entries_.size() == 128) {
            current_->reject(!valid ? "invalid subscription" : cap->state == NMB_CAP_UNAVAILABLE
                ? "capability unavailable" : "subscription capacity exhausted");
            return false;
        }
        // Save records have one writer per module, even with separate groups.
        const auto startIndex = load ? first_ : firstEntry_;
        if (std::any_of(entries_.begin() + startIndex, entries_.end(), [&](const Entry& e) { return e.capability == id; })) {
            current_->reject("duplicate subscription");
            return false;
        }
        try {
            entries_.push_back({owner_, id, callback, user, load, capture, current_});
            return true;
        } catch (...) {
            current_->reject("subscription allocation failed");
            return false;
        }
    }
public:
    bool finish(bool accepted) {
        if (!registering_) return false;
        if (current_) close(!explicitGroups_ && accepted);
        const bool ok = accepted && std::any_of(groups_.begin()+firstGroup_, groups_.end(),
            [](const GroupPtr& g) { return g->valid(); });
        if (!ok) {
            // Detour planning also holds group references. Invalidate those
            // before a rejected module and its executable callbacks disappear.
            for (size_t i = firstGroup_; i < groups_.size(); ++i)
                if (groups_[i]->valid()) groups_[i]->reject("module initialization failed");
            groups_.resize(firstGroup_);
            entries_.resize(first_);
        } else ids_.push_back(owner_);
        registering_ = false;
        return ok;
    }
    // An archive callback receives private bytes. Its companion source
    // callback must belong to exactly the same group, with no other readers.
    const Group* exclusive_pair(const char* primary,const char* companion) const noexcept {
        if (registering_ || !primary || !companion) return nullptr;
        const Group* first=nullptr;
        const Group* second=nullptr;
        for (const auto& entry:entries_) {
            if (entry.capability!=primary && entry.capability!=companion) continue;
            auto& found=entry.capability==primary ? first : second;
            if (found || !entry.callback || !entry.group->valid()) return nullptr;
            found=entry.group.get();
        }
        return first==second ? first : nullptr;
    }
    void require_exclusive_pair(const char* primary,const char* companion) {
        if (registering_ || published_.load() || !primary || !companion) return;
        prune();
        if (exclusive_pair(primary,companion)) return;
        for (auto& entry:entries_)
            if (entry.capability==primary || entry.capability==companion)
                entry.group->reject("expected one shared owner group");
        prune();
    }
    void publish() {
        if (registering_ || published_.load()) return;
        prune();
        std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) {
            return a.owner != b.owner ? a.owner < b.owner : a.group->id < b.group->id;
        });
        for (auto& entry : entries_) {
            entry.hasStore = std::any_of(entries_.begin(), entries_.end(), [&](const Entry& e) {
                return e.group == entry.group && e.capability == NMB_CAP_SESSION_DATA;
            });
        }
        for (const auto& g : groups_) if (g->valid()) g->state.store(NMB_GROUP_ACTIVE, std::memory_order_release);
        published_.store(true, std::memory_order_release);
    }
    uint32_t dispatch(const NmbEvent& event, bool* clean=nullptr) noexcept {
        if (clean) *clean=false;
        if (!published_.load(std::memory_order_acquire)) return 0;
        const auto* cap = find(event.capability);
        if (!cap || cap->state == NMB_CAP_UNAVAILABLE) return 0;
        // Per-callback value copies contain accidental const_cast writes. This
        // is not a sandbox against arbitrary native code or retained pointers.
        constexpr size_t MaxPayload=NMB_MAX_PAYLOAD;
        if (event.payload_size>MaxPayload || (event.payload_size && !event.payload)) { ++faults_; return 0; }
        alignas(std::max_align_t) std::array<unsigned char,MaxPayload> baseline{}, copy{};
        if (event.payload_size) std::memcpy(baseline.data(),event.payload,event.payload_size);
        bool ok=true;
        const auto failure=[&](const Entry& e,const char* why) { ok=false; fault(e,why); };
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
                    || (event.payload_size && std::memcmp(copy.data(),baseline.data(),event.payload_size))) failure(entry,"mutated snapshot");
                else if (vote & ~cap->allowed_votes) failure(entry, "invalid vote");
                else votes |= vote;
            } catch (...) { failure(entry, "C++ exception"); }
        }
        if (clean) *clean=ok;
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
    void prune() {
        if (published_.load() || registering_) return;
        std::erase_if(entries_, [](const Entry& e) { return !e.group->valid(); });
    }
    // Late validation rejects all subscriptions of the affected feature,
    // preserving sibling groups and their shared module namespace.
    void reject_unavailable() {
        if (published_.load() || registering_) return;
        for (const auto& entry : entries_) {
            const auto* cap = find(entry.capability.c_str());
            if (entry.group->valid() && (!cap || cap->state == NMB_CAP_UNAVAILABLE))
                entry.group->reject("capability failed revalidation");
        }
        prune();
    }
    uint64_t faults() const noexcept { return faults_.load(); }
    void set_fault_sink(FaultSink sink) noexcept {
        if (!published_.load()) faultSink_ = sink;
    }
private:
    struct Binding {
        GroupPtr group;
        std::string capability;
    };
    struct Entry {
        std::string owner, capability;
        NmbPolicy callback;
        void* user;
        NmbSaveDataLoad load;
        NmbSaveDataCapture capture;
        GroupPtr group;
        bool hasStore{};
    };
    void fault(const Entry& entry, const char* reason) noexcept {
        // Bound hot-path logging; the aggregate counter retains every failure.
        if (faults_.fetch_add(1) < 16 && faultSink_) faultSink_(entry.owner.c_str(), entry.capability.c_str(), reason);
    }
    const std::vector<NmbCapability>& caps_;
    std::vector<Entry> entries_;
    std::vector<Binding> bindings_;
    std::vector<std::string> ids_;
    std::string owner_;
    std::vector<GroupPtr> groups_;
    GroupPtr current_;
    size_t first_ = 0, firstGroup_ = 0, firstEntry_ = 0;
    bool registering_ = false, explicitGroups_ = false, external_ = false;
    std::atomic<bool> published_{false};
    std::atomic<uint64_t> faults_{0};
    FaultSink faultSink_ = nullptr;
};
} // namespace nmb
