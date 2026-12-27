#pragma once
#include "region_pool_xml.h"
#include "layouts/offsets.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::filters {
// The item scene uses the selected RegionGoodFilter. The two Kontor
// fields use the region of a session and can differ from that selection.
template<bool Kontor,unsigned Modes=1>
class Catalog final {
    using Byte=unsigned char;
    using Row=std::conditional_t<Kontor,std::array<uint32_t,2>,uint32_t>;
    static_assert(Modes==1 || (!Kontor && Modes==4));
    using Rows=std::array<Row,32*Modes>;
    // Keep the entire inline matrix contiguous for the native comparison.
    // Append the extra columns for each mode after the last stock row.
    static constexpr unsigned index(unsigned ordinal,unsigned mode) {
        return ordinal<8?8*mode+ordinal:8*Modes+24*mode+ordinal-8;
    }
    // A single GUID per region is also used for settlement articles
    // and sound states. Their group, member and common value differ.
    const char* group_=Modes==4?"GoodFilter":Kontor?"Regions":"RegionFilter";
    const char* member_="Filter";
    size_t offset=Modes==4?anno1800::game::RegionTradeRoutesScene::filterPerRegion.offset:
                                 Kontor?anno1800::game::RegionKontorScene::regions.offset:
                                       anno1800::game::RegionItemFiltersScene::regionFilter.offset;
    struct Entry { uint64_t id; std::optional<Rows> values; };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> records_;
    uint64_t serial_{};
    const RegionTable& names_;
    const Byte* common_;
    replacements::XmlColumns xml_;
    std::conditional_t<Modes==4,std::optional<std::array<uint32_t,32>>,std::nullptr_t> defaults_{};
    bool readColumns(Byte* input,Row* extra) {
        for (unsigned j=0;j<names_.count;++j) {
            if (!xml_.enter(input,names_.rows[j].name,0)) continue;
            if constexpr (Kontor) {
                xml_.number(input,"ProductFilter",&extra[j][0]);
                xml_.number(input,"ItemFilter",&extra[j][1]);
            } else xml_.number(input,member_,extra+j);
            if (!xml_.leave(input)) return false;
        }
        return true;
    }

    const Rows* find(const Byte* property) const {
        auto it=records_.find(property);
        if (it==records_.end() || !it->second.values) return nullptr;
        auto& rows=*it->second.values;
        return memcmp(property+offset,rows.data(),8*Modes*sizeof(Row))?nullptr:&rows;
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
                if constexpr (Modes==4) {
                    if (defaults_) for (unsigned k=0;k<Modes;++k)
                        std::copy_n(defaults_->data()+8,24,rows.data()+index(8,k));
                }
            }
            memcpy(rows.data(),p+offset,8*Modes*sizeof(Row));
        }
        if (input) {
            if constexpr (Modes==4) {
                constexpr const char* modes[]{"Normal","Charter","Oil","Mail"};
                for (unsigned k=0;k<Modes;++k) {
                    if (!xml_.enter(input,modes[k],0)) continue;
                    if (xml_.enter(input,"FilterPerRegion",0) &&
                        (!readColumns(input,rows.data()+index(8,k)) || !xml_.leave(input))) return;
                    if (!xml_.leave(input)) return;
                }
            } else if (!readColumns(input,rows.data()+8)) return;
            if (!xml_.leave(input) || !cursor->restored()) return;
        }
        std::lock_guard lock(mutex_);
        auto it=records_.find(p);
        if (it!=records_.end() && it->second.id==id) it->second.values=rows;
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :names_(names),common_(image+(Modes==4?(steam?0x6423294:0x641e064):Kontor?(steam?0x642c520:0x64272f0):(steam?0x642acec:0x6425abc))),
         xml_{reinterpret_cast<decltype(xml_.enter)>(image+0x8c250),
              reinterpret_cast<decltype(xml_.number)>(image+0x90840)} {}
    Catalog(Byte* image,bool steam,const RegionTable& names,size_t field,const char* group,
            const char* member,unsigned common) requires (!Kontor && Modes==1)
        :Catalog(image,steam,names) {
        group_=group;
        member_=member;
        offset=field;
        common_=image+common;
    }
    // GoodFilter has a common row shared by all four modes. The game
    // resets it from the scalar before applying FilterPerRegion overrides.
    void resetDefaults() requires (Modes==4) {
        std::lock_guard lock(mutex_);
        defaults_.reset();
    }
    void defaults(Byte* input) requires (Modes==4) {
        std::array<uint32_t,32> row{};
        uint32_t common;
        memcpy(&common,common_,sizeof common);
        row.fill(common);
        PoolCursor cursor(input);
        if (xml_.enter(input,"FilterPerRegion",0) &&
            (!readColumns(input,row.data()+8) || !xml_.leave(input) || !cursor.restored())) return;
        std::lock_guard lock(mutex_);
        defaults_=row;
    }
    void reset(const Byte* p,const Byte* parent) { capture(p,parent,nullptr,nullptr); }
    void decode(const Byte* p,const Byte* parent,Byte* input) {
        PoolCursor cursor(input);
        // An omitted group retains the result of the earlier reset.
        if (xml_.enter(input,group_,0)) capture(p,parent,input,&cursor);
    }
    void retire(const Byte* p) {
        std::lock_guard lock(mutex_);
        records_.erase(p);
    }
    std::optional<Row> get(const Byte* p,unsigned ordinal,unsigned mode=0) const {
        if (mode>=Modes || ordinal>=32 || ordinal>=8+names_.count) return {};
        std::lock_guard lock(mutex_);
        auto rows=find(p);
        if (!rows) return {};
        return (*rows)[index(ordinal,mode)];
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
            if (rows && !memcmp(copy+offset,rows->data(),8*Modes*sizeof(Row))) {
                try { records_.emplace(copy,Entry{++serial_,*rows}); }
                catch (const std::bad_alloc&) {}
            }
        }
        return copy;
    }
};
}
