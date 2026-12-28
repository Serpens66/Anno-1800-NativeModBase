#pragma once
#include "enum_reward_walk.h"
#include "enum_region_fields.h"
#include "enum_building_index.h"
#include "item_allocation_group.h"
#ifdef NMB_ENUM_REGION_TRIAL
#include "enum_replacement_publish.h"
#include "enum_ai_children.h"
#endif

namespace nmb::enum_sources::cache_group {
namespace ia=item_allocation;
inline ia::TextState text;
inline std::optional<ia::AllocationGroup<text>> allocations;
inline ia::ColumnHooks<ia::Texts> labels;
inline ia::ColumnHooks<ia::Weights> weights;
inline ia::FieldHooks fields;
inline std::optional<SelectedCache> cache;
inline HookRegistry* owner{};
inline std::array<void*,8> workers{};
inline std::optional<region::property_hooks::Group> properties;
#ifdef NMB_ENUM_REGION_TRIAL
#ifdef NMB_ENUM_FESTIVAL_TRIAL
inline std::array<void*,252> rewardSites{};
inline size_t rewardSiteCount() noexcept {return festivals::staged?rewardSites.size():233u;}
#else
inline std::array<void*,233> rewardSites{};
#endif
#else
inline std::array<void*,6> rewardSites{};
#endif
#ifndef NMB_ENUM_FESTIVAL_TRIAL
inline size_t rewardSiteCount() noexcept {return rewardSites.size();}
#endif
inline std::optional<region::walks::Group> walks;
inline std::optional<regional_fields::Group> regional;
inline std::optional<building_index::Group> buildings;
#ifdef NMB_ENUM_REGION_TRIAL
inline std::optional<replacement_hooks::Group> replacements;
inline std::optional<ai::Plan> children;
#endif
inline size_t firstRange{},endRange{};

// Only before hook creation. No trampoline or callback has been published.
inline void discardStaged() {
    owner=nullptr;
    rewardSites.fill(nullptr);
    allocations.reset();
    text.configEntry=nullptr;
    labels={};
    weights={};
    fields={};
#ifdef NMB_ENUM_REGION_TRIAL
    children.reset();
    replacements.reset();
#endif
    buildings.reset();
    regional.reset();
    walks.reset();
    draw::routes.reset();
    properties.reset();
    cache.reset();
    text.routes.reset();
}

// Serialized host setup, before creation. The registry itself must keep
// its address because the reader checks use it again before publication.
inline bool prepare(HookRegistry& registry,Byte* imageBase,bool steamProfile,
                    bool regionalRewards=false,bool regionalFields=false) {
    if (owner || cache || draw::routes || text.routes || scheduler::binding || scheduler::checked || registry.rejection()) return false;
    auto prior=registry;
    const auto offset=prior.hooks().size();
    auto oldBase=scheduler::base;
    auto oldSteam=scheduler::steam;
    if (!scheduler::prepare(registry,imageBase,steamProfile,regionalRewards)) return false;
    auto restore=[&] {
        discardStaged();
        scheduler::base=oldBase;
        scheduler::steam=oldSteam;
        registry=std::move(prior);
    };
    try {
        if (registry.hooks().size()!=offset+workers.size() ||
            (regionalRewards && (!properties.emplace(imageBase,steamProfile).prepare(registry) ||
                          !draw::prepare(registry,imageBase,steamProfile) ||
                          !walks.emplace(imageBase,steamProfile,regionalFields).prepare(registry)))) {
            restore();
            return false;
        }
        auto& routes=text.routes.emplace(imageBase,steamProfile,ia::TextRouting<text>::callbacks(),text.originals);
        cache.emplace(routes);
        const auto expected=offset+workers.size()+(regionalRewards?rewardSiteCount()+4:0);
        if (registry.hooks().size()!=expected || !routes.prepare(registry) ||
            !routes.prepareColumns<labels,weights,fields>() ||
            (regionalFields && (!regionalRewards || !regional.emplace(imageBase,steamProfile).prepare(registry) ||
#ifdef NMB_ENUM_REGION_TRIAL
                                !replacements.emplace(imageBase,steamProfile).prepare(registry) ||
                                !children.emplace(imageBase,steamProfile).prepare(registry) ||
#endif
                                !buildings.emplace(imageBase,steamProfile).prepare(registry)))) {
            restore();
            return false;
        }
    } catch (...) {
        restore();
        throw;
    }
    for (size_t i=0;i<workers.size();++i) workers[i]=registry.hooks()[offset+i].target;
    if (properties) for (size_t i=0;i<rewardSiteCount();++i)
        rewardSites[i]=registry.hooks()[offset+workers.size()+i].target;
    firstRange=prior.reservations().size();
    endRange=registry.reservations().size();
    owner=&registry;
    return true;
}
inline bool prepareAllocations(HookRegistry& registry,HookRegistry& claims,Byte* imageBase,bool steamProfile) {
    if(owner!=&registry || !cache || allocations) return false;
    auto prior=registry;
    auto reserved=claims;
    if(!allocations.emplace().stage(registry,reserved,imageBase,steamProfile,draw::routes?&*draw::routes:nullptr)) {
        registry=std::move(prior);
        allocations.reset();
        return false;
    }
    claims=std::move(reserved);
    return true;
}
inline bool owns(const void* target) noexcept {
    if (allocations && allocations->owns(target)) return true;
#ifdef NMB_ENUM_REGION_TRIAL
    if (children && children->owns(target)) return true;
    if (replacements && replacements->owns(target)) return true;
#endif
    return target && text.routes && (text.routes->owns(target) || (buildings && buildings->owns(target)) || (regional && regional->owns(target)) || (walks && walks->owns(target)) ||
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
#ifdef NMB_ENUM_REGION_TRIAL
    if (children && !children->verify(registry,ai::Phase::Created)) return false;
    if (replacements && !replacements->verify(registry,replacement_hooks::Phase::Created)) return false;
#endif
    return (!regional || regional->verify(registry,regional_fields::Phase::Created)) &&
           (!buildings || buildings->verify(registry,building_index::Phase::Created)) &&
           text.routes->prepared() && (!properties || (draw::routes->prepared() && properties->prepared(registry))) &&
           scheduler::prepared(registry);
}
// Call after ApplyQueued and the host's integrity check. Keep the
// scheduler receipt for publication after the loop edits succeed.
inline MH_STATUS installWalks(const HookRegistry& registry) {
    if (!walks || owner!=&registry || scheduler::checked!=&registry) return MH_ERROR_UNSUPPORTED_FUNCTION;
#ifdef NMB_ENUM_REGION_TRIAL
    if (buildings) {
        if (!replacements || !replacements->verify(registry,replacement_hooks::Phase::Enabled) ||
            !walks->bindSelector(replacements->directSelector())) return MH_ERROR_UNSUPPORTED_FUNCTION;
        return buildings->install(registry,*walks);
    }
#endif
    return walks->install(registry);
}
inline bool prepared(const HookRegistry& registry) {
    return (!walks || walks->prepared(registry)) && created(registry);
}
// No new source receipt is visible until the host publishes its catalog.
// Keep both sides dormant on a partial queue or a late conflict.
inline bool publish(const HookRegistry& registry) {
    if (owner!=&registry || (regional && !regional->verify(registry,regional_fields::Phase::Enabled)) ||
        (buildings && !buildings->verify(registry,building_index::Phase::Enabled)) ||
        (walks && !walks->enabled(registry))) return false;
#ifdef NMB_ENUM_REGION_TRIAL
    if (replacements && !replacements->verify(registry,replacement_hooks::Phase::Enabled)) return false;
    if (children && !children->verify(registry,ai::Phase::Enabled)) return false;
    if (buildings && !buildings->enabled()) return false;
    if (buildings) region::property_hooks::indexedRegions=[](const scheduler::Ticket& ticket) {
        return buildings->indexed(ticket);
    };
    if (children) region::property_hooks::incident::matches=[](const ai::Ticket& ticket,Byte* child,unsigned ordinal) {
        using Child=anno1800::game::RegionConstructionChild;
        auto parent=ai::c::read<Byte*>(child,Child::parent.offset);
        auto record=ai::findOwner(parent);
        if (!record || record->ticket!=ticket || ai::pin(ai::manager())!=ticket) return false;
        for (auto id:record->bindings.identities())
            if (id.ordinal==ordinal)
                return ai::confirmed(ticket,record->source.manager,id.guid,id.ordinal) &&
                       ai::findOwner(parent)==record && record->group.get(record->source,id)==child;
        return false;
    };
#endif
    if (allocations && !allocations->enabled(registry)) return false;
    auto activate=[&]{return scheduler::publish(registry,*cache,true,properties?&*properties:nullptr,allocations.has_value());};
    if (properties ? !draw::routes->publishWith(&registry,activate) : !activate()) return false;
    owner=nullptr;
    return true;
}
}
