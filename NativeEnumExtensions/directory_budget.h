#pragma once
#include "enum_archive_api.h"
#include "source_registration.h"
#include <algorithm>
#include <set>

namespace nee::saved {
// NEE6/7 use actual wire sizes. The directory reserves the 20-byte world
// wrapper even without menus. A decoded world already includes its menus.
class DirectoryBudget {
    size_t left_;
    SourceRegistration::Log log_;
    static size_t BytesFor(const Definition& row) {
        return 3+row.modId.size()+row.category.size()+row.name.size()+16;
    }
public:
    explicit DirectoryBudget(SourceRegistration::Log log,size_t encoded=0,bool menus=false)
        : left_(NMB_ENUM_RECORD_LIMIT-(menus?0:20)-(encoded?encoded:16)),log_(log) {}

    // Fixed-width categories retain their existing priority and validation.
    void Reserve(std::span<const Definition> active) {
        for (const auto& row:active) left_-=std::min(left_,BytesFor(row));
    }
    void ReserveTail(const Directory& rows,size_t existing) {
        for (size_t i=existing;i<rows.size();++i) left_-=std::min(left_,BytesFor(rows[i].definition));
    }
    void RejectAdditions(std::vector<Definition>& active) const {
        auto exhausted=*this;
        exhausted.left_=0;
        exhausted.Filter(active);
    }
    void Filter(std::vector<Definition>& active,const Directory& prior={}) {
        if (active.empty()) return;
        std::set<std::string> recorded;
        for (const auto& row:prior) recorded.insert(registration::NameKey(row.definition.name));
        // CollectCategories already sorted by folded name. Existing entries
        // cost nothing extra and must still reach the owner conflict checks.
        std::erase_if(active,[&](const Definition& row) {
            if (recorded.contains(registration::NameKey(row.name))) return false;
            const auto cost=BytesFor(row);
            if (cost<=left_) {
                left_-=cost;
                return false;
            }
            auto owner=row.modId;
            for (char& ch:owner) if (ch=='"' || static_cast<unsigned char>(ch)<32 || ch==127) ch='?';
            log_(("ERROR enum archive ModID=\""+owner+"\" category="+row.category+
                  " name=\""+row.name+"\" reason=record budget exceeded").c_str());
            return true;
        });
    }
};
}
