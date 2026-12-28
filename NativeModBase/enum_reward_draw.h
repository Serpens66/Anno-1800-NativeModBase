#pragma once
#include "enum_cache_scheduler.h"
#include "region_reward_hooks.h"
#include "item_allocation_rewards.h"

namespace nmb::enum_sources::draw {
using Routes=region::RewardHooks;
using Scope=region::RewardCatalog::Scope;
inline std::optional<Routes> routes;
inline Routes::Resolver original{};
inline Routes::Getter pool{},regionGetter{};

inline region::RewardCatalog::Lease pin(uint32_t* walkMask=nullptr) {
    auto owner=scheduler::propertyOwner();
    if (!owner) return {};
    auto ticket=owner->lookupTicket();
    if (!ticket) return {};
#ifdef NMB_ENUM_REGION_TRIAL
    if (walkMask) *walkMask=region::property_hooks::walkRegions(ticket);
#else
    (void)walkMask;
#endif
    // Capture before reading either registry. A reload between the reads
    // invalidates this ticket even if the native addresses are reused.
    auto cache=scheduler::field<Byte*>(scheduler::base,scheduler::steam?0x62da320:0x62d5050);
    return owner->pin(ticket,scheduler::sample(cache));
}

__declspec(noinline) inline void Resolve(Byte* output,uint32_t guid,Byte a,Byte b,Byte c,Byte d,Byte e,Byte f) {
    auto caller=_ReturnAddress();
    if (!routes->ready()) return original(output,guid,a,b,c,d,e,f);
    auto error=GetLastError();
    item_allocation::DivingRewards::resolving(caller,output);
    const bool recursive=caller==routes->resolverReturn(0x893);
    auto rows=Scope::inherits(recursive,output)?region::RewardCatalog::Lease{}:pin();
    SetLastError(error);
    Scope::resolve(std::move(rows),recursive,original,output,guid,a,b,c,d,e,f);
}
__declspec(noinline) inline const Byte* Pool(void* asset) {
    auto caller=_ReturnAddress();
    auto property=pool(asset);
    if (!routes->ready() || caller!=routes->resolverReturn(0x9c) || !Scope::resolving()) return property;
    return Scope::pool(property);
}
__declspec(noinline) inline const Byte* Region(void* asset) {
    auto caller=_ReturnAddress();
    auto property=regionGetter(asset);
    return routes->regionView(property,caller);
}
inline bool prepare(HookRegistry& registry,Byte* imageBase,bool steam) {
    return !routes && routes.emplace(imageBase,steam,Resolve,original,Pool,pool,Region,regionGetter).prepare(registry);
}
}
