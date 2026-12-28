#pragma once
#include "region_pool_xml.h"
#include "layouts/offsets.h"
#include <array>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace nmb::region::harbor {
using Byte=unsigned char;
using Values=std::vector<uint32_t>;
struct Row {
    Values regular,flat;
};
using Lease=std::shared_ptr<const Row>;

// The area manager consumes both lists. A takeover compares only the regular
// list. Keep the two together even if one of them is explicitly empty.
class Catalog {
    static constexpr size_t offset=anno1800::game::RegionHarborPropFeature::autoSpawnProps.offset;
    struct Ids { const uint32_t *first,*last,*limit; };
    struct Native { Ids regular,flat; };
    static_assert(sizeof(Ids)==0x18 && sizeof(Native)==0x30 && offsetof(Native,flat)==0x18);
    struct Entry {
        std::array<Lease,24> rows;
        std::array<Byte,8*sizeof(Native)> stock;
        uint64_t serial;
    };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> records_;
    uint64_t serial_{};
    const RegionTable& names_;
    const Native* common_;
    decltype(replacements::XmlColumns::enter) enter_;
    void (*read_)(Native*,Byte*,const Native*);
    void (*assign_)(Ids*,const uint32_t*,const uint32_t*);
    void (*destroy_)(Native*);

    const Entry* find(const Byte* property) const {
        auto it=records_.find(property);
        if (it==records_.end() || !it->second.rows[0]) return nullptr;
        const auto& e=it->second;
        return memcmp(property+offset,e.stock.data(),e.stock.size())?nullptr:&e;
    }
    static Lease copy(const Native& source) {
        auto row=std::make_shared<Row>();
        const auto& a=source.regular;
        const auto& b=source.flat;
        if (a.first!=a.last) row->regular.assign(a.first,a.last);
        if (b.first!=b.last) row->flat.assign(b.first,b.last);
        return row;
    }
    static Ids borrow(const Values& values) {
        auto first=values.data();
        auto last=values.empty()?first:first+values.size();
        return {first,last,last};
    }
    Lease readRow(const Row& prior,Byte* input) const {
        // The native reader clears each present list independently. Its
        // InheritedIndex source must survive both clears and any growth.
        Native source{borrow(prior.regular),borrow(prior.flat)};
        struct Temp {
            Native row{};
            void (*destroy)(Native*);
            ~Temp() { destroy(&row); }
        } temp{{},destroy_};
        if (!prior.regular.empty()) assign_(&temp.row.regular,source.regular.first,source.regular.last);
        if (!prior.flat.empty()) assign_(&temp.row.flat,source.flat.first,source.flat.last);
        read_(&temp.row,input,&source);
        return copy(temp.row);
    }
    void capture(const Byte* p,const Byte* parent,Byte* input,PoolCursor* cursor) {
        if (!p || !names_.count || names_.count>names_.rows.size()) return;
        Entry next{};
        {
            std::lock_guard lock(mutex_);
            auto& out=records_[p];
            out.rows={};
            out.serial=next.serial=++serial_;
            if (parent) {
                auto source=find(parent);
                if (!source) return;
                next.rows=source->rows;
            }
            memcpy(next.stock.data(),p+offset,next.stock.size());
        }
        // Native allocation, decoding and destruction can reenter the host.
        // Publish only if the destination still belongs to this operation.
        if (!parent) next.rows.fill(copy(*common_));
        if (input) {
            using Xml=replacements::XmlColumns;
            for (unsigned j=0;j<names_.count;++j) {
                if (!enter_(input,names_.rows[j].name,0)) continue;
                next.rows[j]=readRow(*next.rows[j],input);
                if (!Xml::leave(input)) return;
            }
            if (!Xml::leave(input) || !cursor->restored()) return;
        }
        std::lock_guard lock(mutex_);
        auto it=records_.find(p);
        if (it!=records_.end() && it->second.serial==next.serial) it->second=std::move(next);
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names):names_(names),
        common_(reinterpret_cast<const Native*>(image+(steam?0x642a178:0x6424f48))),
        enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)),
        read_(reinterpret_cast<decltype(read_)>(image+(steam?0x226add0:0x2267420))),
        assign_(reinterpret_cast<decltype(assign_)>(image+(steam?0x20a9d50:0x20a63a0))),
        destroy_(reinterpret_cast<decltype(destroy_)>(image+(steam?0x20d4600:0x20d0c50))) {}
    void reset(const Byte* p,const Byte* parent) { capture(p,parent,nullptr,nullptr); }
    void decode(const Byte* p,const Byte* parent,Byte* input) {
        // Vanilla has already performed the virtual reset. The second parent
        // lookup affects the rows only when the outer group is present.
        PoolCursor cursor(input);
        if (enter_(input,"AutoSpawnProps",0)) capture(p,parent,input,&cursor);
    }
    void retire(const Byte* p) {
        std::lock_guard lock(mutex_);
        records_.erase(p);
    }
    Lease get(const Byte* p,unsigned region) const {
        if (region<8 || region>=32 || region-8>=names_.count) return {};
        std::lock_guard lock(mutex_);
        auto record=find(p);
        return record?record->rows[region-8]:Lease{};
    }
    template<class Invoke>
    Byte* clone(Byte* p,void* owner,Invoke invoke) {
        uint64_t serial{};
        {
            std::lock_guard lock(mutex_);
            if (auto source=find(p)) serial=source->serial;
        }
        auto dest=invoke(p,owner);
        if (!dest || dest==p) return dest;
        std::lock_guard lock(mutex_);
        records_.erase(dest);
        auto source=find(p);
        if (source && source->serial==serial) {
            auto next=*source;
            memcpy(next.stock.data(),dest+offset,next.stock.size());
            next.serial=++serial_;
            try { records_.emplace(dest,std::move(next)); }
            catch (const std::bad_alloc&) {}
        }
        return dest;
    }
};
}
