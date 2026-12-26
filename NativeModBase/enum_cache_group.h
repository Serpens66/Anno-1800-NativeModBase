#pragma once
#include "enum_reward_walk.h"

namespace nmb::enum_sources::cache_group {
namespace ia=item_allocation;
inline ia::TextState text;
inline ia::ColumnHooks<ia::Texts> labels;
inline ia::ColumnHooks<ia::Weights> weights;
inline ia::FieldHooks fields;
inline std::optional<SelectedCache> cache;
inline HookRegistry* owner{};
inline std::array<void*,8> workers{};
inline std::optional<region::property_hooks::Group> properties;
inline std::array<void*,6> rewardSites{};
inline std::optional<region::walks::Group> walks;
inline size_t firstRange{},endRange{};

// Serialized host setup, before creation. The registry itself must keep
// its address because the reader checks use it again before publication.
inline bool prepare(HookRegistry& registry,Byte* imageBase,bool steamProfile,
                    bool regionalRewards=false) {
    if (owner || cache || draw::routes || text.routes || scheduler::binding || scheduler::checked || registry.rejection()) return false;
    auto prior=registry;
    const auto offset=prior.hooks().size();
    auto oldBase=scheduler::base;
    auto oldSteam=scheduler::steam;
    if (!scheduler::prepare(registry,imageBase,steamProfile)) return false;
    auto restore=[&] {
        labels={};
        weights={};
        fields={};
        walks.reset();
        draw::routes.reset();
        properties.reset();
        cache.reset();
        text.routes.reset();
        scheduler::base=oldBase;
        scheduler::steam=oldSteam;
        registry=std::move(prior);
    };
    try {
        if (registry.hooks().size()!=offset+workers.size() ||
            (regionalRewards && (!properties.emplace(imageBase,steamProfile).prepare(registry) ||
                          !draw::prepare(registry,imageBase,steamProfile) ||
                          !walks.emplace(imageBase,steamProfile).prepare(registry)))) {
            restore();
            return false;
        }
        auto& routes=text.routes.emplace(imageBase,steamProfile,ia::TextRouting<text>::callbacks(),text.originals);
        cache.emplace(routes);
        const auto expected=offset+workers.size()+(regionalRewards?rewardSites.size()+4:0);
        if (registry.hooks().size()!=expected || !routes.prepare(registry) ||
            !routes.prepareColumns<labels,weights,fields>()) {
            restore();
            return false;
        }
    } catch (...) {
        restore();
        throw;
    }
    for (size_t i=0;i<workers.size();++i) workers[i]=registry.hooks()[offset+i].target;
    if (properties) for (size_t i=0;i<rewardSites.size();++i)
        rewardSites[i]=registry.hooks()[offset+workers.size()+i].target;
    firstRange=prior.reservations().size();
    endRange=registry.reservations().size();
    owner=&registry;
    return true;
}
inline bool owns(const void* target) noexcept {
    return target && text.routes && (text.routes->owns(target) || (walks && walks->owns(target)) ||
        (properties && std::find(rewardSites.begin(),rewardSites.end(),target)!=rewardSites.end()) ||
        std::find(workers.begin(),workers.end(),target)!=workers.end());
}
// Mirror only this group's targets and dependency ranges into the host's
// conflict check before resolving shared descriptors.
inline bool reserve(const HookRegistry& registry,HookRegistry& reserved) {
    if (&registry==&reserved || owner!=&registry || registry.rejection() || reserved.rejection()) return false;
    if (registry.reservations().size()<endRange) return false;
    auto clear=[&](HookRange range) {
        auto overlaps=[&](HookRange other) { return range.begin<other.end && other.begin<range.end; };
        for (auto prior:reserved.reservations()) if (overlaps(prior)) return false;
        for (const auto& spec:reserved.hooks()) if (overlaps(*guarded_range(spec))) return false;
        return true;
    };
    auto staged=reserved;
    for (const auto& spec:registry.hooks())
        if (owns(spec.target) && (!clear(*guarded_range(spec)) || !staged.require(spec))) return false;
    for (size_t i=firstRange;i<endRange;++i) {
        auto range=registry.reservations()[i];
        if (!clear(range)) return false;
        staged.reserve(reinterpret_cast<void*>(range.begin),0,range.end-range.begin);
    }
    if (staged.rejection()) return false;
    reserved=std::move(staged);
    return true;
}
inline bool created(const HookRegistry& registry) {
    if (owner!=&registry) return false;
    scheduler::checked=nullptr;
    return text.routes->prepared() && (!properties || (draw::routes->prepared() && properties->prepared(registry))) &&
           scheduler::prepared(registry);
}
// All trampolines must exist, with none of the entries enabled yet.
// A failed or partial installation is terminal for this startup.
inline MH_STATUS installWalks(const HookRegistry& registry) {
    if (!walks || !created(registry)) return MH_ERROR_UNSUPPORTED_FUNCTION;
    scheduler::checked=nullptr;
    return walks->install(registry);
}
inline bool prepared(const HookRegistry& registry) {
    return (!walks || walks->prepared(registry)) && created(registry);
}
// No new source receipt is visible until the host publishes its catalog.
// Keep both sides dormant on a partial queue or a late conflict.
inline bool publish(const HookRegistry& registry) {
    if (owner!=&registry || (walks && !walks->enabled(registry))) return false;
    auto activate=[&]{return scheduler::publish(registry,*cache,true,properties?&*properties:nullptr);};
    if (properties ? !draw::routes->publishWith(&registry,activate) : !activate()) return false;
    owner=nullptr;
    return true;
}
}
