#pragma once
#include "region_priorities.h"
#include "region_replacements.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::priorities {
// MultiSession starts with the mode byte. Its eight priorities occupy
// exactly the space before ScholarConfiguration. Keep extra values outside.
class Catalog final {
    using Byte=unsigned char;
    using Values=std::array<int32_t,32>;
    const RegionTable& names_;
    const Byte* scalar_;
    replacements::XmlColumns xml_;
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Values> rows_;

    std::optional<Values> find(const Byte* field) const {
        auto it=rows_.find(field);
        if (it==rows_.end() || memcmp(field+4,it->second.data(),32)) return {};
        return it->second;
    }
public:
    static constexpr auto offset=anno1800::game::RegionConstructionAI::regionPriorities.offset-4;
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :names_(names),scalar_(image+(steam?0x6427064:0x6421e34)),
         xml_{reinterpret_cast<decltype(xml_.enter)>(image+0x8c250),
              reinterpret_cast<decltype(xml_.number)>(image+0x90840)} {}

    void retire(const Byte* field) {
        std::lock_guard lock(mutex_);
        rows_.erase(field);
    }
    void assign(const Byte* target,const Byte* source) {
        std::lock_guard lock(mutex_);
        auto prior=find(source);
        if (prior && !memcmp(target+4,prior->data(),32)) rows_.insert_or_assign(target,*prior);
        else rows_.erase(target);
    }
    // Like the generated reader, use the scalar only for the container
    // default. Missing parents and unknown fields do not own any values.
    void decode(const Byte* target,const Byte* source,Byte* reader) {
        Values values{};
        {
            std::lock_guard lock(mutex_);
            auto prior=find(source);
            rows_.erase(target);
            if (source && !prior) return;
            if (prior) values=*prior;
            else {
                int32_t scalar{};
                memcpy(&scalar,scalar_,4);
                values.fill(scalar);
            }
        }
        if (!names_.count || names_.count>names_.rows.size()) return;
        memcpy(values.data(),target+4,32);
        if (xml_.enter(reader,"RegionPriorities",0)) {
            for (size_t j=0;j<names_.count;++j) {
                auto& row=names_.rows[j];
                if (row.ordinal!=8+j || !row.name[0] || !memchr(row.name,0,sizeof row.name)) return;
                if (!xml_.enter(reader,row.name,0)) continue;
                auto& value=values[8+j];
                auto bits=std::bit_cast<uint32_t>(value);
                xml_.number(reader,"Priority",&bits);
                value=std::bit_cast<int32_t>(bits);
                if (!xml_.leave(reader)) return;
            }
            if (!xml_.leave(reader)) return;
        }
        // Requires serialized construction, copy and destruction per field.
        std::lock_guard lock(mutex_);
        rows_.insert_or_assign(target,values);
    }
    std::optional<Table> get(const Byte* field) const {
        std::lock_guard lock(mutex_);
        auto values=find(field);
        if (!values || names_.count>names_.rows.size()) return {};
        return Table({values->data(),size_t(8)+names_.count});
    }
};
}
