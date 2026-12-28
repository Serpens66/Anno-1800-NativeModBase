#pragma once
#include "enum_sources_api.h"
#include "unique_types.h"
#include <array>
#include <charconv>

namespace nmb::region {
struct RegionTable {
    static constexpr const char* fixed[]{"Meta","Moderate","Colony01","Arctic","Africa","Mod1","Mod2","Mod3"};
    std::array<NmbRegionAddition,fixed_slots::regions.count> rows{};
    static_assert(std::size(fixed)==fixed_slots::regions.firstOrdinal);
    uint32_t count{};

    // Fixed catalog. Only a verified stock prefix may precede the
    // extra 24 mask bits. FileDB IDs skip 5 through 8, XML ordinals do not.
    static bool makeFixed(const unsigned char* image,bool steam,RegionTable& output) noexcept {
        if (!image || output.count) return false;
        constexpr uint16_t stockIds[]{0,1,2,3,4,9,10,11};
        static_assert(std::size(fixed)==std::size(stockIds) && std::size(fixed)+std::tuple_size_v<decltype(rows)> == 32);
        uint16_t ids[std::size(stockIds)]{};
        if (!unique_types::read(image+(steam?0x5109160:0x5105ad0),ids,sizeof ids) ||
            memcmp(ids,stockIds,sizeof ids)) return false;
        auto table=image+(steam?0x519ced0:0x5199830);
        for (size_t i=0;i<std::size(fixed);++i) {
            const char* text{};
            char actual[16]{};
            const auto length=strlen(fixed[i])+1;
            if (length>sizeof actual || !unique_types::read(table+i*sizeof text,&text,sizeof text) ||
                !unique_types::read(text,actual,length) || memcmp(actual,fixed[i],length)) return false;
        }
        const auto& catalog=canonicalFixed();
        if (catalog.count!=catalog.rows.size()) return false;
        output=catalog;
        return true;
    }

private:
    static const RegionTable& canonicalFixed() noexcept {
        // Only these generated entries are ownerless. Keep append strict
        // for data supplied by a historical registration callback.
        static const RegionTable catalog=[] {
            RegionTable next{};
            for (auto& row:next.rows) {
                if (!fixed_slots::regions.name(next.count,row.name)) return RegionTable{};
                row.ordinal=static_cast<uint16_t>(fixed_slots::regions.firstOrdinal+next.count);
                row.id=static_cast<uint16_t>(fixed_slots::firstRegionId+next.count);
                ++next.count;
            }
            return next;
        }();
        return catalog;
    }

public:
    // Recheck the immutable XML snapshot without rereading the stock
    // image for every property. Never infer fixed mode from a single row.
    bool isFixed() const noexcept {
        const auto& catalog=canonicalFixed();
        return count==rows.size() && count==catalog.count &&
            !memcmp(rows.data(),catalog.rows.data(),rows.size()*sizeof rows[0]);
    }

    bool validForXml() const noexcept {
        if (!count) return false;
        if (!rows[0].owner[0]) return isFixed();
        RegionTable checked;
        return checked.append(rows.data(),count);
    }

    bool matchesPrefix(const RegionTable& prefix) const noexcept {
        if (count>rows.size() || prefix.count>count) return false;
        for (uint32_t i=0;i<prefix.count;++i) {
            const auto& a=rows[i];
            const auto& b=prefix.rows[i];
            if (a.id!=b.id || a.ordinal!=b.ordinal || strncmp(a.owner,b.owner,sizeof a.owner) ||
                strncmp(a.name,b.name,sizeof a.name)) return false;
        }
        return true;
    }

    // Only call for a field known to carry an ordinal. Vanilla also
    // formats the numeric value eight as the enumeration count.
    struct Conversion {
        uint16_t (*parse)(const void*,uint16_t);
        int (*compare)(const void*,const char*);
        void* (*format)(void*,uint16_t);
        void* (*construct)(void*,const char*);
    };
    uint16_t parseOrdinal(const Conversion& game,const void* text,uint16_t fallback) const {
        for (uint32_t i=0;i<count;++i)
            if (!game.compare(text,rows[i].name)) return rows[i].ordinal;
        return game.parse(text,fallback);
    }
    void* formatOrdinal(const Conversion& game,void* out,uint16_t ordinal) const {
        if (ordinal>=8 && ordinal<8+count)
            return game.construct(out,rows[ordinal-8].name);
        return game.format(out,ordinal);
    }

    // Work on a private copy. Publish only after both source proposals
    // and the physical UniqueType preflight have succeeded.
    bool append(const NmbRegionAddition* tail,uint32_t size) noexcept {
        if (count>rows.size() || size>rows.size()-count || bool(tail)!=bool(size)) return false;
        for (uint32_t i=0;i<size;++i) {
            auto& row=rows[count+i];
            if (!unique_types::read(tail+i,&row,sizeof row) || row.ordinal!=8+count+i ||
                row.id!=12+count+i || !row.owner[0] || !memchr(row.owner,0,sizeof row.owner) ||
                !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,row.owner,-1,nullptr,0) ||
                !row.name[0] || !memchr(row.name,0,sizeof row.name)) return false;
            for (const unsigned char* p=reinterpret_cast<const unsigned char*>(row.owner);*p;++p)
                if (*p<32 || *p==127) return false;
            for (auto p=row.name;*p;++p)
                if (!(*p=='_' || (*p>='a' && *p<='z') || (*p>='A' && *p<='Z') ||
                    (p!=row.name && *p>='0' && *p<='9'))) return false;
            using unique_types::sameName;
            if (sameName(row.name,"invalid") || sameName(row.name,"count")) return false;
            for (auto name:fixed) if (sameName(row.name,name)) return false;
            for (uint32_t j=0;j<count+i;++j) if (sameName(row.name,rows[j].name)) return false;
        }
        count+=size;
        return true;
    }
};
}
