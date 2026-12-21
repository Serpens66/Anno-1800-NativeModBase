#pragma once
#include "policies.h"
#include "delivery.h"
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
        NmbPointerAccess pointers{};
        uint64_t overlappingWriters{};
    };
    Policies& policies;
    std::vector<GroupPtr> tokens;
    std::vector<Row> rows;
    const bool useGlobalGate_;
    enum class Publication { pending, failed, complete };
    std::atomic<Publication> publication_{Publication::pending};
    bool visible() const noexcept {
        const auto state = publication_.load(std::memory_order_acquire);
        // Installation failures must remain diagnosable without delivery.
        return state == Publication::failed || (state == Publication::complete
            && (!useGlobalGate_ || delivery_active()));
    }
public:
    SharedDetours detours;
    explicit SharedHost(Policies& p, bool useGlobalGate=false)
        : policies(p), useGlobalGate_(useGlobalGate), detours(useGlobalGate) {}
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
        if (!visible()) return NMB_GROUP_PENDING;
        return token && token <= tokens.size() ? tokens[token-1]->state.load() : uint32_t(NMB_GROUP_UNKNOWN);
    }
    bool toggle(uint64_t token,bool enable) noexcept {
        if (!visible() || !token || token > tokens.size()) return false;
        auto& g = *tokens[token-1];
        if (!g.toggleable || !g.valid()) return false;
        g.state.store(enable ? NMB_GROUP_ACTIVE : NMB_GROUP_DISABLED,std::memory_order_release);
        return true;
    }
    void describe() {
        if (publication_.load() != Publication::pending) return;
        rows.clear();
        policies.visit_bindings([&](const Group& group,const char* cap) {
            rows.push_back({&group,cap,0,0,0,false});
        });
        detours.visit([&](const Group& group,const char* id,int32_t order,uint32_t rva,uint32_t signature,NmbPointerAccess access) {
            rows.push_back({&group,id,order,rva,signature,false,access});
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
                // This is a conservative warning. Two slots may alias and
                // two writers to one object may touch disjoint fields.
                if (row.rva && row.group->valid()) for (const auto& peer:rows)
                    if (&peer!=&row && peer.rva==row.rva && peer.group->valid())
                        row.overlappingWriters |= (row.pointers.write|row.pointers.replace) &
                            (peer.pointers.write|peer.pointers.replace);
                row.installed = row.group->valid() || std::any_of(rows.begin(), rows.end(), [&](const Row& other) {
                    return other.group->valid() && other.rva == row.rva &&
                        (row.rva || (!row.id.empty() && row.id == other.id));
                });
            }
        }
        publication_.store(success ? Publication::complete : Publication::failed, std::memory_order_release);
    }
    uint32_t count() const noexcept {
        return visible() ? static_cast<uint32_t>(rows.size()) : 0;
    }
    bool at(uint32_t index,NmbHookStatus* out) const noexcept {
        if (!out || out->size<sizeof(*out) || index>=count()) return false;
        const auto& row=rows[index];
        const auto& g=*row.group;
        *out={sizeof(*out),g.state.load(),row.rva,row.signature,row.order,
              g.owner.c_str(),g.id.c_str(),row.id.c_str(),g.reason.c_str(),row.installed,g.toggleable,
              row.rva ? detours.faults(g,row.id.c_str()) : 0,row.pointers,row.overlappingWriters};
        return true;
    }
};
}
