#pragma once
#include "region_building_cache.h"
#include "unique_types.h"
#include <algorithm>
#include <new>

namespace nmb::region::sessions {
// Snapshot on the caller's pinned registry pass. ConstructionAI can cache
// 8 for a missing link, so its worker needs the actual Session GUIDs.
template<class Current>
std::optional<std::vector<uint32_t>> mod4Sessions(const unsigned char* image,bool steam,
        const void* registry,const void* manager,Current current) try {
    using Byte=unsigned char;
    using Table=anno1800::game::RegionBuildingRegistryTable;
    using Range=anno1800::game::RegionBuildingRange;
    using Enumerate=const Byte*(*)(const void*,uint32_t);
    using Property=const Byte*(*)(const Byte*);
    using Guid=uint32_t(*)(const void*,uint16_t);
    using children::read;
    if (!image || !registry || !manager) return {};
    const auto& layout=steam?steamLayout:ubisoftLayout;
    const auto& index=steam?children::steam:children::ubisoft;
    bool live=true;
    auto valid=[&] {
        live=live && current() && read<const void*>(image,layout.registry)==registry &&
            read<const void*>(image,index.manager)==manager;
        return live;
    };
    if (!valid()) return {};
    auto table=read<const Byte*>(static_cast<const Byte*>(registry),0);
    if (!table || !read<const void*>(table,Table::lookup.offset)) return {};
    auto enumerate=read<Enumerate>(table,Table::enumerate.offset);
    if (!enumerate || !valid()) return {};
    // 20385A0 / 203BF50 enumerate property 2C0 via slot +28.
    auto range=enumerate(registry,0x2c0);
    if (!valid() || !range) return {};
    uintptr_t bounds[2]{};
    static_assert(Range::first.offset==0 && Range::last.offset==sizeof(void*));
    if (!unique_types::read(range,bounds,sizeof bounds)) return {};
    auto first=bounds[0],last=bounds[1];
    if (last<first || (last && !first) || (first|last)%sizeof(void*)) return {};

    std::vector<uint32_t> result;
    if (first==last) return result;
    // Use the +200 Region index, not the narrower +240 AI eligibility set.
    if (!valid()) return {};
    auto winner=reinterpret_cast<Guid>(image+index.guid)(manager,8);
    if (!valid()) return {};
    if (!winner) return result;
    Sessions assets(image,layout);
    auto standard=reinterpret_cast<Property>(image+(steam?buildings::steam:buildings::ubisoft).standard);
    auto session=reinterpret_cast<Property>(image+layout.session);
    auto confirm=[&](uint32_t guid,uint16_t ordinal){return guid==winner && ordinal==8;};
    for (;first!=last;first+=sizeof(void*)) {
        const Byte* asset{};
        if (!valid() || !unique_types::read(reinterpret_cast<const void*>(first),&asset,sizeof asset)) return {};
        if (!asset) continue;
        if (!valid()) return {};
        auto info=standard(asset);
        if (!valid()) return {};
        if (!info) continue;
        auto source=session(asset);
        if (!valid()) return {};
        if (!source || read<uint32_t>(source,anno1800::game::RegionSessionProperty::regionGuid.offset)!=winner)
            continue;
        auto id=read<uint32_t>(info,anno1800::game::RegionBuildingStandard::guid.offset);
        if (!id) continue;
        // The enumerated asset must agree with the registry's GUID lookup.
        auto resolved=assets.resolve(id,confirm,valid);
        if (!valid()) return {};
        if (resolved==8) result.push_back(id);
    }
    if (!valid()) return {};
    std::sort(result.begin(),result.end());
    result.erase(std::unique(result.begin(),result.end()),result.end());
    return result;
} catch (const std::bad_alloc&) {
    return {};
}
}
