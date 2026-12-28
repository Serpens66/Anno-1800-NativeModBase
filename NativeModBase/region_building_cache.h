#pragma once
#include "layouts/offsets.h"
#include "region_children.h"
#include "region_sessions.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace nmb::region::buildings {
struct Layout {
    uint32_t build,query,select,cache,registry,standard,filter,building;
};
inline constexpr Layout ubisoft{0x2039c00,0x2039dc0,0xc67d00,0x62d5050,0x62d5060,0x1ff6c00,0x200d3e0,0x2007ce0};
inline constexpr Layout steam{0x203d5b0,0x203d770,0xc6b6a0,0x62da320,0x62da330,0x1ffa5b0,0x2010d90,0x200b690};
// The manager builds its +200 index before the Building lists. The
// separate +240 set only covers AI-enabled Sessions and is too narrow.
template<class Current>
uint32_t indexedMask(const unsigned char* image,bool isSteam,const void* manager,Current current) {
    using Guid=uint32_t(*)(const void*,uint16_t);
    auto guid=reinterpret_cast<Guid>(image+(isSteam?children::steam:children::ubisoft).guid);
    sessions::Sessions assets(image,isSteam?sessions::steamLayout:sessions::ubisoftLayout);
    uint32_t mask{};
    for (uint16_t ordinal=8;ordinal<32;++ordinal) {
        if (!current()) return 0;
        auto id=guid(manager,ordinal);
        if (id && assets.matchesRegion(id,ordinal,current)) mask|=1u<<ordinal;
    }
    return current()?mask:0;
}
using Select=uint32_t(*)(uint16_t,const void*,uint8_t);
using Query=uint32_t(*)(const void*,uint16_t,uint64_t,uint8_t,uint8_t,uint8_t,uint8_t);
struct Source {
    const void* cache;
    const void* registry;
    uint64_t generation;
    uint32_t eligible;
    bool operator==(const Source&) const = default;
};

// The next native field already starts at +C0. Mirror the first eight
// headers and own only the additional row arrays. Like the game these
// rows borrow filters, so invalidate before any asset or list teardown.
class Snapshot {
    using F=anno1800::game::RegionBuildingFilter;
    using Entry=anno1800::game::RegionBuildingEntry;
    using List=anno1800::game::RegionBuildingList;
    struct Row {
        uint32_t guid,padding;
        const void* filter;
    };
    struct Header {
        const Row* first;
        const Row* last;
        const Row* limit;
    };
    static_assert(sizeof(Row)==16 && offsetof(Row,guid)==Entry::guid.offset &&
                  offsetof(Row,filter)==Entry::filter.offset);
    static_assert(sizeof(Header)==24 && offsetof(Header,first)==List::first.offset &&
                  offsetof(Header,last)==List::last.offset && offsetof(Header,limit)==List::limit.offset);
    std::array<Header,32> headers_{};
    Source source_;
    std::array<std::vector<Row>,24> extra_;
    explicit Snapshot(Source source):source_(source) {}
    Snapshot(const Snapshot&)=delete;
    static bool firstEight(const void* cache,Header* target) {
        memcpy(target,cache,8*sizeof(Header));
        for (unsigned i=0;i<8;++i) {
            const auto& h=target[i];
            const auto a=reinterpret_cast<uintptr_t>(h.first);
            const auto b=reinterpret_cast<uintptr_t>(h.last);
            const auto c=reinterpret_cast<uintptr_t>(h.limit);
            if (a>b || b>c || (!a && c) || a%alignof(Row) || (b-a)%sizeof(Row) || (c-a)%sizeof(Row))
                return false;
        }
        return true;
    }
    bool link() {
        if (!firstEight(source_.cache,headers_.data())) return false;
        for (unsigned i=0;i<extra_.size();++i) {
            const auto& v=extra_[i];
            if (v.empty()) continue;
            const auto* end=v.data()+v.size();
            headers_[i+8]={v.data(),end,end};
        }
        return true;
    }
    template<class T> static T read(const void* p,size_t offset=0) {
        T value;
        memcpy(&value,static_cast<const unsigned char*>(p)+offset,sizeof value);
        return value;
    }
    static bool matches(const unsigned char* image,const Layout& profile,Source source) {
        return read<const void*>(image,profile.registry)==source.registry &&
               read<const void*>(image,profile.cache)==source.cache;
    }
    // Called only during a stable registry pass. Discard any previous
    // snapshot before refresh, including on an unsuccessful rebuild.
    static std::unique_ptr<const Snapshot> capture(const unsigned char* image,const Layout& profile,
                                                    Source source,const uint64_t* revision) {
        const auto initial=revision?*revision:0;
        auto canceled=[&]{ return revision && *revision!=initial; };
        using namespace anno1800::game;
        using Enumerate=const void*(*)(const void*,uint32_t);
        using Property=const void*(*)(const void*);
        const auto eligible=source.eligible & 0xffffff00u;
        if (!eligible || !source.generation || !source.cache || !source.registry ||
            !matches(image,profile,source)) return {};
        const auto* table=read<const void*>(source.registry);
        if (!table) return {};
        auto enumerate=read<Enumerate>(table,RegionBuildingRegistryTable::enumerate.offset);
        if (!enumerate) return {};
        auto* range=enumerate(source.registry,0x16b);
        // A synchronous callback may have retired the entire asset pass.
        // Never consume a returned pointer after that notification.
        if (canceled() || !range) return {};
        auto first=read<uintptr_t>(range,RegionBuildingRange::first.offset);
        auto last=read<uintptr_t>(range,RegionBuildingRange::last.offset);
        if (last<first || (last && !first) || (first|last)%sizeof(void*)) return {};
        std::unique_ptr<Snapshot> result(new Snapshot(source));
        for (;first!=last;first+=sizeof(void*)) {
            // A new-handler during construction or vector growth can reenter teardown.
            if (canceled()) return {};
            auto* asset=read<const void*>(reinterpret_cast<const void*>(first));
            if (!asset) return {};
            auto* standard=reinterpret_cast<Property>(image+profile.standard)(asset);
            if (canceled()) return {};
            auto* filter=reinterpret_cast<Property>(image+profile.filter)(asset);
            if (canceled()) return {};
            auto* building=reinterpret_cast<Property>(image+profile.building)(asset);
            if (canceled()) return {};
            if (!standard || !filter || !building) continue;
            const auto mask=read<uint32_t>(building,RegionBuilding::associatedRegions.offset)&eligible;
            if (!mask || read<uint8_t>(filter,F::excluded.offset)) continue;
            if (!(read<uint8_t>(filter,F::flag4.offset) || read<uint8_t>(filter,F::tag.offset) ||
                  read<uint8_t>(filter,F::flag5.offset) || read<uint8_t>(filter,F::flag6.offset) ||
                  read<uint8_t>(filter,F::flag7.offset))) continue;
            Row row{read<uint32_t>(standard,RegionBuildingStandard::guid.offset),0,filter};
            for (unsigned i=8;i<32;++i)
                if (mask & (uint32_t{1}<<i)) result->extra_[i-8].push_back(row);
        }
        if (canceled() || !matches(image,profile,source) || !result->link()) return {};
        return result;
    }
public:
    static bool vanilla(unsigned char (&target)[32*24],const unsigned char* image,
                        const Layout& profile,Source source) noexcept {
        Header list[8]{};
        if (!source.cache || read<const void*>(image,profile.cache)!=source.cache ||
            !firstEight(source.cache,list)) return false;
        memcpy(target,list,sizeof list);
        return true;
    }
    // The owner serializes rebuild and access during an asset pass.
    // Invalidate before any game call, including failure or reentry.
    static bool rebuild(std::unique_ptr<const Snapshot>& active,const unsigned char* image,
                        const Layout& profile,Source source,const uint64_t* revision=nullptr) noexcept {
        active.reset();
        try { active=capture(image,profile,source,revision); }
        catch (...) { return false; }
        return active!=nullptr;
    }
    // Borrow only for a synchronous search during this exact asset pass.
    const void* headers(Source current) const noexcept {
        return source_==current ? headers_.data() : nullptr;
    }
    // One thread-local result for the native inline loop. Read only the
    // consumed fields, with the live filter protected until the copy ends.
    struct Match {
        Header lists[32];
        Row item;
        unsigned char filter[F::flag5.offset+1];
        void set(uint16_t ordinal,const Row& row,bool path) noexcept {
            item={row.guid,0,filter};
            auto copy=[&](size_t offset,size_t size) {
                memcpy(filter+offset,static_cast<const unsigned char*>(row.filter)+offset,size);
            };
            for (auto off:{F::tag.offset,F::flag4.offset,F::flag5.offset,F::flag6.offset,F::flag7.offset})
                copy(off,1);
            if (filter[F::tag.offset]) copy(F::key.offset,4);
            if (path) copy(F::pathComparison.offset,4);
            lists[ordinal]={&item,&item+1,&item+1};
        }
    };
    static uint32_t query(const Snapshot* snapshot,Source current,Query original,uint16_t ordinal,
                          uint64_t token,uint8_t f4,uint8_t f5,uint8_t f6,uint8_t f7,
                          Match* match=nullptr,bool path=false) {
        if (ordinal<8) return original(current.cache,ordinal,token,f4,f5,f6,f7);
        if (ordinal>=32 || !snapshot || snapshot->source_!=current) return 0;
        for (const auto& row:snapshot->extra_[ordinal-8]) {
            const auto* p=row.filter;
            const auto tag=read<uint8_t>(p,F::tag.offset);
            if (tag!=static_cast<uint8_t>(token>>32) || read<uint8_t>(p,F::flag4.offset)!=f4 ||
                read<uint8_t>(p,F::flag5.offset)!=f5 || read<uint8_t>(p,F::flag6.offset)!=f6 ||
                read<uint8_t>(p,F::flag7.offset)!=f7) continue;
            // Both executables compare R8D, not R8, and only for a nonzero tag.
            if (!tag || read<uint32_t>(p,F::key.offset)==static_cast<uint32_t>(token)) {
                if (match) match->set(ordinal,row,path);
                return row.guid;
            }
        }
        return 0;
    }
    static uint32_t select(const Snapshot* snapshot,Source current,Select original,uint16_t ordinal,
                           const void* criteria,uint8_t suppress) {
        if (ordinal<8) return original(ordinal,criteria,suppress);
        if (!criteria || ordinal>=32 || !snapshot || snapshot->source_!=current) return 0;
        using Input=anno1800::game::RegionBuildingCriteria;
        const auto first=read<uint8_t>(criteria,Input::firstPair.offset);
        const auto second=read<uint8_t>(criteria,Input::secondPair.offset);
        const uint64_t token=read<uint8_t>(criteria,Input::key.offset) |
                             (uint64_t{!(suppress&1)}<<32);
        return query(snapshot,current,nullptr,ordinal,token,
                     !(suppress&2) && (first&2),!(suppress&4) && (first&64),
                     !(suppress&8) && (second&1),!(suppress&16) && (second&2));
    }
};
}
