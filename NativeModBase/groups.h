#pragma once
#include "module_api.h"
#include <atomic>
#include <memory>
#include <string>
#include <utility>

namespace nmb {
// Stable identity across registration rollback, planning and callback snapshots.
struct Group {
    std::string owner, id, reason;
    std::atomic<uint32_t> state{NMB_GROUP_PENDING};
    bool toggleable = true;
    Group(std::string mod, std::string name) : owner(std::move(mod)), id(std::move(name)) {}
    void reject(const char* why) {
        if (state.load() != NMB_GROUP_PENDING) return;
        reason = why;
        state.store(NMB_GROUP_REJECTED);
    }
    bool valid() const noexcept { return state.load() != NMB_GROUP_REJECTED; }
    bool active() const noexcept { return state.load(std::memory_order_acquire) == NMB_GROUP_ACTIVE; }
};
using GroupPtr = std::shared_ptr<Group>;
}
