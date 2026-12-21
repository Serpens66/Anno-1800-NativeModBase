#pragma once
#include "policies.h"
#include "shared_detours.h"
#include <algorithm>
#include <atomic>
#include <string>
#include <vector>
#include <tuple>

namespace nmb {
// The table is built once on the registration thread. Readers only see a
// complete plan. No handles or views survive process exit.
class SharedHost {
    struct Row {
        const Group* group;
        std::string id;
        int32_t order;
        uint32_t rva, signature;
        bool installed;
    };
    Policies& policies;
    std::vector<GroupPtr> tokens;
    std::vector<Row> rows;
    std::atomic<bool> ready{};
public:
    SharedDetours detours;
    explicit SharedHost(Policies& p) : policies(p) {}
    uint64_t begin(const char* id) {
        if (!policies.begin_group(id)) return 0;
        tokens.push_back(policies.current_group());
        return tokens.size();
    }
    bool add(const NmbDetour* request) {
        if (!policies.external()) return false;
        auto group = policies.current_group();
        if (request && request->size >= sizeof(NmbDetour) && detours.add(group,*request)) return true;
        group->reject("invalid shared detour request");
        return false;
    }
    uint32_t status(uint64_t token) const noexcept {
        if (!ready.load(std::memory_order_acquire)) return NMB_GROUP_PENDING;
        return token && token <= tokens.size() ? tokens[token-1]->state.load() : uint32_t(NMB_GROUP_UNKNOWN);
    }
    bool toggle(uint64_t token,bool enable) noexcept {
        if (!ready.load(std::memory_order_acquire) || !token || token > tokens.size()) return false;
        auto& g = *tokens[token-1];
        if (!g.toggleable || !g.valid()) return false;
        g.state.store(enable ? NMB_GROUP_ACTIVE : NMB_GROUP_DISABLED,std::memory_order_release);
        return true;
    }
    void describe() {
        policies.visit_bindings([&](const Group& group,const char* cap) {
            rows.push_back({&group,cap,0,0,0,false});
        });
        detours.visit([&](const Group& group,const char* id,int32_t order,uint32_t rva,uint32_t signature) {
            rows.push_back({&group,id,order,rva,signature,false});
        });
        for (const auto& ptr : tokens)
            if (std::none_of(rows.begin(),rows.end(),[&](const Row& row){return row.group==ptr.get();}))
                rows.push_back({ptr.get(),"",0,0,0,false});
        std::sort(rows.begin(),rows.end(),[](const Row& a,const Row& b) {
            return std::tie(a.rva,a.order,a.group->owner,a.id,a.group->id)
                 < std::tie(b.rva,b.order,b.group->owner,b.id,b.group->id);
        });
    }
    // A rejected listener can name a site installed for another participant.
    void publish(bool success, const char* failure = "installation incomplete") {
        if (!success) {
            for (const auto& g : policies.groups()) g->reject(failure);
        } else {
            for (auto& row : rows) {
                row.installed = row.group->valid() || (row.rva && std::any_of(rows.begin(),rows.end(),
                    [&](const Row& other){return other.rva==row.rva && other.group->valid();}));
            }
        }
        ready.store(true,std::memory_order_release);
    }
    uint32_t count() const noexcept {
        return ready.load(std::memory_order_acquire) ? static_cast<uint32_t>(rows.size()) : 0;
    }
    bool at(uint32_t index,NmbHookStatus* out) const noexcept {
        if (!out || out->size<sizeof(*out) || index>=count()) return false;
        const auto& row=rows[index];
        const auto& g=*row.group;
        *out={sizeof(*out),g.state.load(),row.rva,row.signature,row.order,
              g.owner.c_str(),g.id.c_str(),row.id.c_str(),g.reason.c_str(),row.installed,g.toggleable,
              row.rva ? detours.faults(g,row.id.c_str()) : 0};
        return true;
    }
};
}
