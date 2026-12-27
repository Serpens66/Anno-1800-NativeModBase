#pragma once
#include "region_pool_xml.h"
#include <mutex>
#include <unordered_map>
#include <vector>

namespace nmb::region::lists {
using Byte=unsigned char;
using Values=std::vector<uint32_t>;
using Lease=std::shared_ptr<const Values>;

// Both properties hold eight native vectors. Retain immutable copies for
// extra regions so rebuilding a property cannot invalidate an active walk.
class Catalog {
    struct Ids { const uint32_t *first,*last,*end; };
    static_assert(sizeof(Ids)==0x18);
    using Rows=std::array<Lease,24>;
    struct Entry {
        Rows rows;
        std::array<Ids,8> stock;
        uint64_t serial;
        bool ready;
    };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> records_;
    uint64_t serial_{};
    const RegionTable& names_;
    const size_t offset_;
    const char* group_;
    const Ids* defaults_;
    decltype(replacements::XmlColumns::enter) enter_;
    void (*read_)(Ids*,Byte*,const Ids*);
    void (*assign_)(Ids*,const uint32_t*,const uint32_t*);
    void (*destroy_)(Ids*);

    const Entry* find(const Byte* property) const {
        auto it=records_.find(property);
        if (it==records_.end() || !it->second.ready) return nullptr;
        auto& e=it->second;
        return memcmp(property+offset_,e.stock.data(),sizeof e.stock)?nullptr:&e;
    }
    static Lease copy(const Ids& source) {
        if (source.first==source.last) return std::make_shared<Values>();
        return std::make_shared<Values>(source.first,source.last);
    }
    void capture(const Byte* p,const Byte* parent,Byte* input,PoolCursor* cursor) {
        if (!p || !names_.count || names_.count>24) return;
        Entry next{};
        {
            std::lock_guard lock(mutex_);
            auto& out=records_[p];
            out.ready=false;
            out.serial=next.serial=++serial_;
            if (parent) {
                auto source=find(parent);
                if (!source) return;
                next.rows=source->rows;
            }
            memcpy(next.stock.data(),p+offset_,sizeof next.stock);
        }
        if (!parent) next.rows.fill(copy(*defaults_));
        if (input) {
            for (unsigned j=0;j<names_.count;++j) {
                if (!enter_(input,names_.rows[j].name,0)) continue;
                // The row reader clears only an explicitly present list.
                // Keep its InheritedIndex source separate from the destination.
                auto prior=next.rows[j];
                auto first=prior->data();
                auto last=prior->empty()?first:first+prior->size();
                Ids source{first,last,last};
                struct Temp {
                    Ids ids{};
                    void (*destroy)(Ids*);
                    ~Temp() { destroy(&ids); }
                } temp{{},destroy_};
                if (!prior->empty()) assign_(&temp.ids,first,last);
                read_(&temp.ids,input,&source);
                if (!replacements::XmlColumns::leave(input)) return;
                next.rows[j]=copy(temp.ids);
            }
            if (!replacements::XmlColumns::leave(input) || !cursor->restored()) return;
        }
        std::lock_guard lock(mutex_);
        auto it=records_.find(p);
        if (it==records_.end() || it->second.serial!=next.serial) return;
        next.ready=true;
        it->second=std::move(next);
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names,size_t offset,const char* group,
            unsigned defaults,unsigned reader):names_(names),offset_(offset),group_(group),
        defaults_(reinterpret_cast<const Ids*>(image+defaults)),
        enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)),
        read_(reinterpret_cast<decltype(read_)>(image+reader+(steam?0x39b0:0))),
        assign_(reinterpret_cast<decltype(assign_)>(image+(steam?0x20a9d50:0x20a63a0))),
        destroy_(reinterpret_cast<decltype(destroy_)>(image+(steam?0x20d5150:0x20d17a0))) {}
    void reset(const Byte* p,const Byte* parent) {capture(p,parent,nullptr,nullptr);}
    void decode(const Byte* p,const Byte* parent,Byte* input) {
        PoolCursor cursor(input);
        if (enter_(input,group_,0)) capture(p,parent,input,&cursor);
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
            memcpy(next.stock.data(),dest+offset_,sizeof next.stock);
            next.serial=++serial_;
            try { records_.emplace(dest,std::move(next)); }
            catch (const std::bad_alloc&) {}
        }
        return dest;
    }
};
}
