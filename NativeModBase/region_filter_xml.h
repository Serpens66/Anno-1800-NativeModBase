#pragma once
#include "region_pool_xml.h"
#include "layouts/offsets.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::filters {
// The item scene uses the selected RegionGoodFilter. The two Kontor
// fields use the region of a session and can differ from that selection.
template<bool Kontor>
class Catalog final {
    using Byte=unsigned char;
    using Row=std::conditional_t<Kontor,std::array<uint32_t,2>,uint32_t>;
    using Rows=std::array<Row,32>;
    static constexpr auto offset=Kontor?anno1800::game::RegionKontorScene::regions.offset:
                                       anno1800::game::RegionItemFiltersScene::regionFilter.offset;
    struct Entry { uint64_t id; std::optional<Rows> values; };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> records_;
    uint64_t serial_{};
    const RegionTable& names_;
    const Byte* common_;
    replacements::XmlColumns xml_;

    const Rows* find(const Byte* property) const {
        auto it=records_.find(property);
        if (it==records_.end() || !it->second.values) return nullptr;
        auto& rows=*it->second.values;
        return memcmp(property+offset,rows.data(),8*sizeof(Row))?nullptr:&rows;
    }
    void capture(const Byte* p,const Byte* source,Byte* input,PoolCursor* cursor) {
        if (!p || !names_.count || names_.count>24) return;
        Rows rows{};
        uint64_t id{};
        {
            std::lock_guard lock(mutex_);
            auto& out=records_[p];
            out={++serial_,{}};
            id=out.id;
            if (source) {
                auto parent=find(source);
                if (!parent) return;
                rows=*parent;
            } else {
                Row common;
                memcpy(&common,common_,sizeof common);
                rows.fill(common);
            }
            memcpy(rows.data(),p+offset,8*sizeof(Row));
        }
        if (input) {
            for (unsigned j=0;j<names_.count;++j) {
                if (!xml_.enter(input,names_.rows[j].name,0)) continue;
                auto& row=rows[8+j];
                if constexpr (Kontor) {
                    xml_.number(input,"ProductFilter",&row[0]);
                    xml_.number(input,"ItemFilter",&row[1]);
                } else xml_.number(input,"Filter",&row);
                if (!xml_.leave(input)) return;
            }
            if (!xml_.leave(input) || !cursor->restored()) return;
        }
        std::lock_guard lock(mutex_);
        auto it=records_.find(p);
        if (it!=records_.end() && it->second.id==id) it->second.values=rows;
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :names_(names),common_(image+(Kontor?(steam?0x642c520:0x64272f0):(steam?0x642acec:0x6425abc))),
         xml_{reinterpret_cast<decltype(xml_.enter)>(image+0x8c250),
              reinterpret_cast<decltype(xml_.number)>(image+0x90840)} {}
    void reset(const Byte* p,const Byte* parent) { capture(p,parent,nullptr,nullptr); }
    void decode(const Byte* p,const Byte* parent,Byte* input) {
        PoolCursor cursor(input);
        // An omitted group retains the result of the earlier reset.
        if (xml_.enter(input,Kontor?"Regions":"RegionFilter",0)) capture(p,parent,input,&cursor);
    }
    void retire(const Byte* p) {
        std::lock_guard lock(mutex_);
        records_.erase(p);
    }
    std::optional<Row> get(const Byte* p,unsigned ordinal) const {
        if (ordinal>=32 || ordinal>=8+names_.count) return {};
        std::lock_guard lock(mutex_);
        auto rows=find(p);
        if (!rows) return {};
        return (*rows)[ordinal];
    }
    template<class Invoke>
    Byte* clone(Byte* p,void* owner,Invoke invoke) {
        uint64_t id{};
        {
            std::lock_guard lock(mutex_);
            auto it=records_.find(p);
            if (it!=records_.end()) id=it->second.id;
        }
        auto copy=invoke(p,owner);
        if (!copy || copy==p) return copy;
        std::lock_guard lock(mutex_);
        records_.erase(copy);
        auto it=records_.find(p);
        if (it!=records_.end() && it->second.id==id) {
            auto rows=find(p);
            if (rows && !memcmp(copy+offset,rows->data(),8*sizeof(Row))) {
                try { records_.emplace(copy,Entry{++serial_,*rows}); }
                catch (const std::bad_alloc&) {}
            }
        }
        return copy;
    }
};
}
