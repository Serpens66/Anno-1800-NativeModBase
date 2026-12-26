#pragma once
#include "enum_sources_api.h"
#include "unique_types.h"
#include <array>

namespace nmb::region {
struct RegionTable {
    static constexpr const char* fixed[]{"Meta","Moderate","Colony01","Arctic","Africa","Mod1","Mod2","Mod3"};
    std::array<NmbRegionAddition,24> rows{};
    uint32_t count{};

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
