#pragma once

#include "slot_ore_session.h"
#include <memory>

namespace nmb::slot_ore {
// One per accepted restored queue entry. The host assigns fresh sequence
// numbers for the append, retained archive and manager lifetime. A reusable
// address or a descriptor GUID alone is never a generation.
struct LoadKey {
    Owner owner;
    uint64_t archive;
    uint32_t descriptor;
    bool operator==(const LoadKey&) const = default;
};

class PendingLoad {
    enum class Phase { Waiting, Parsed, Entered, Closed };
    const LoadKey key_;
    std::mutex guard_;
    Phase phase_ = Phase::Waiting;
    std::shared_ptr<Session> candidate_;

    bool close() {
        phase_ = Phase::Closed;
        if (candidate_) candidate_->retire();
        candidate_.reset();
        return false;
    }
public:
    explicit PendingLoad(LoadKey key) : key_(key) {}
    ~PendingLoad() { abort(); }

    // Only the result of the matching Execute invocation may complete
    // this ticket. An absent optional field gives an engaged empty map.
    bool complete(LoadKey actual, bool workerSucceeded, std::optional<Choices> rows) {
        std::lock_guard lock(guard_);
        const auto owner = key_.owner;
        if (phase_ != Phase::Waiting || actual != key_ || !workerSucceeded || !rows ||
            !owner.request || !owner.node || !owner.generation || !key_.archive || !key_.descriptor)
            return close();
        try { candidate_ = std::make_shared<Session>(owner, std::move(*rows)); }
        catch (...) { return close(); }
        phase_ = Phase::Parsed;
        return true;
    }

    // Recheck the selected context's concrete manager on the Init side.
    // The returned session can materialize but cannot yet supply a save.
    std::shared_ptr<Session> enter(LoadKey actual) {
        std::lock_guard lock(guard_);
        if (phase_ != Phase::Parsed || actual != key_) {
            close();
            return {};
        }
        phase_ = Phase::Entered;
        return candidate_;
    }

    // Only after positive matching world publication and queue consumption.
    bool publish(LoadKey actual) {
        std::lock_guard lock(guard_);
        if (phase_ != Phase::Entered || actual != key_ || !candidate_->publish(key_.owner))
            return close();
        phase_ = Phase::Closed;
        candidate_.reset();
        return true;
    }
    void abort() {
        std::lock_guard lock(guard_);
        close();
    }
};
} // namespace nmb::slot_ore
