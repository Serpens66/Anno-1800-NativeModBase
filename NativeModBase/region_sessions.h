#pragma once
#include "layouts/offsets.h"
#include <cstdint>
#include <cstring>
#include <optional>

namespace nmb::region::sessions {
struct Layout { uint32_t registry,session,region,street,bridge,balancing,incident,communication,constructionMenu,rightClickMenu; };
inline constexpr Layout ubisoftLayout{0x62d5060,0x20228e0,0x20227e0,0x200d3e0,0x2007be0,0x202d7e0,0x20287e0,0x2028ae0,0x20191e0,0x2019ce0};
inline constexpr Layout steamLayout{0x62da330,0x2026290,0x2026190,0x2010d90,0x200b590,0x2031190,0x202c190,0x202c490,0x201cb90,0x201d690};

// Used within an externally pinned registry generation only. Missing
// assets must be recognized before the native resolver returns its 8.
class Sessions final {
    using Lookup=void*(*)(void*,uint32_t);
    using Property=const void*(*)(void*);
    const unsigned char* image_;
    Layout layout_;
    template<class T> static T read(const void* p,size_t offset) {
        T result;
        memcpy(&result,static_cast<const unsigned char*>(p)+offset,sizeof result);
        return result;
    }
    template<class Current>
    const void* property(uint32_t guid,uint32_t getter,Current current) const {
        auto registry=read<void*>(image_,layout_.registry);
        if (!registry) return nullptr;
        auto table=read<const void*>(registry,0);
        if (!table) return nullptr;
        auto lookup=read<Lookup>(table,anno1800::game::RegionBuildingRegistryTable::lookup.offset);
        auto asset=lookup?lookup(registry,guid):nullptr;
        if (!asset || !current()) return nullptr;
        auto result=reinterpret_cast<Property>(image_+getter)(asset);
        return current()?result:nullptr;
    }
    const void* property(uint32_t guid,uint32_t getter) const {
        return property(guid,getter,[]{return true;});
    }
public:
    Sessions(const unsigned char* image,Layout layout):image_(image),layout_(layout) {}
    const unsigned char* constructionMenu() const {
        return static_cast<const unsigned char*>(property(25000035,layout_.constructionMenu));
    }
    const unsigned char* rightClickMenu() const {
        return static_cast<const unsigned char*>(property(500107,layout_.rightClickMenu));
    }
    const unsigned char* generalIncident() const {
        return static_cast<const unsigned char*>(property(0x1e887f,layout_.incident));
    }
    const unsigned char* communication(uint32_t guid) const {
        return static_cast<const unsigned char*>(property(guid,layout_.communication));
    }
    std::optional<uint16_t> regionOrdinal(uint32_t guid) const {
        auto region=guid?property(guid,layout_.region):nullptr;
        if (!region) return {};
        return read<uint16_t>(region,anno1800::game::RegionAsset::regionId.offset);
    }
    template<class Current>
    bool matchesRegion(uint32_t guid,uint16_t ordinal,Current current) const {
        auto region=guid && ordinal<32?property(guid,layout_.region,current):nullptr;
        return region && read<uint16_t>(region,anno1800::game::RegionAsset::regionId.offset)==ordinal;
    }
    bool matchesRegion(uint32_t guid,uint16_t ordinal) const {
        return ordinal<32 && regionOrdinal(guid)==ordinal;
    }
    const unsigned char* balancing() const {
        return static_cast<const unsigned char*>(property(141032,layout_.balancing));
    }
    const unsigned char* street(uint32_t guid) const {
        return static_cast<const unsigned char*>(property(guid,layout_.street));
    }
    const unsigned char* bridge(uint32_t guid) const {
        return static_cast<const unsigned char*>(property(guid,layout_.bridge));
    }
    template<class Confirm,class Current>
    std::optional<uint16_t> resolve(uint32_t session,Confirm confirm,Current valid) const {
        auto source=property(session,layout_.session,valid);
        if (!source) return {};
        auto guid=read<uint32_t>(source,anno1800::game::RegionSessionProperty::regionGuid.offset);
        auto region=property(guid,layout_.region,valid);
        if (!region) return {};
        auto index=read<uint16_t>(region,anno1800::game::RegionAsset::regionId.offset);
        if (index>=32 || (index>=8 && !confirm(guid,index))) return {};
        return index;
    }

    template<class Confirm>
    std::optional<uint16_t> resolve(uint32_t session,Confirm confirm) const {
        return resolve(session,confirm,[]{return true;});
    }

    // The AI's cached WORD can also be the missing-link sentinel.
    // Recheck the session and refuse a changed pair after callbacks.
    template<class Confirm,class Current>
    std::optional<uint16_t> cached(const void* context,Confirm confirm,Current valid) const {
        using C=anno1800::game::RegionConstructionContext;
        if (!context) return {};
        auto guid=read<uint32_t>(context,C::sessionGuid.offset);
        auto index=read<uint16_t>(context,C::cachedRegion.offset);
        if (index>=32) return {};
        auto current=resolve(guid,confirm,valid);
        if (!current || !valid() || *current!=index || read<uint32_t>(context,C::sessionGuid.offset)!=guid ||
            read<uint16_t>(context,C::cachedRegion.offset)!=index) return {};
        return index;
    }
    template<class Confirm>
    std::optional<uint16_t> cached(const void* context,Confirm confirm) const {
        return cached(context,confirm,[]{return true;});
    }
};
}
