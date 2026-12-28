#pragma once
#include "region_incident_xml.h"
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
#include "participant_incidents.h"
#endif

namespace nmb::region::general {
using Byte=unsigned char;
struct Requirement { uint32_t population,amount; };
struct Unlock {
    uint32_t guid,pad;
    const Requirement *first,*last,*end;
};
using Unlocks=std::array<Unlock,5>;
using Communication=std::array<uint32_t,24>;
static_assert(sizeof(Unlocks)==0xa0 && offsetof(Unlock,first)==8 && sizeof(Communication)==0x60);

// Only the temporary row passed to the game may own native allocations.
struct Owned {
    std::array<std::vector<Requirement>,5> storage;
    Unlocks cells{};
    Owned(const Owned&)=delete;
    explicit Owned(const Unlocks& row) {
        for (size_t j=0;j<row.size();++j) {
            const auto& src=row[j];
            cells[j].guid=src.guid;
            if (src.first==src.last) continue;
            auto& out=storage[j];
            out.assign(src.first,src.last);
            cells[j].first=out.data();
            cells[j].last=cells[j].end=out.data()+out.size();
        }
    }
};

class Rows {
    friend class Catalog;
    std::array<std::shared_ptr<const Owned>,24> unlocks_{};
    std::array<Communication,24> messages_{};
    unsigned count_{};
public:
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
    participant::IncidentPermissions permissions;
#endif
    const Byte* data(unsigned region) const {
        return region>=8 && region-8<count_ && unlocks_[region-8]?
            reinterpret_cast<const Byte*>(&unlocks_[region-8]->cells):nullptr;
    }
    uint32_t unlock(unsigned region,unsigned type) const {
        return type<5 && data(region)?unlocks_[region-8]->cells[type].guid:0;
    }
    uint32_t communication(unsigned region,unsigned type) const {
        return type<24 && region>=8 && region-8<count_?messages_[region-8][type]:0;
    }
};

class Catalog : public incidents::CatalogBase<Rows> {
    struct Temporary {
        Unlocks cells{};
        void (*destroy)(Unlocks*);
        ~Temporary(){destroy(&cells);}
    };
    void readUnlocks(Rows& rows,unsigned i,Byte* xml) {
        const auto& src=rows.unlocks_[i]->cells;
        Temporary temp{{},reinterpret_cast<void(*)(Unlocks*)>(code_+0x224ee60)};
        reinterpret_cast<void(*)(Unlocks*)>(code_+0x224ede0)(&temp.cells);
        auto copy=reinterpret_cast<void(*)(const Requirement**,const Requirement*,const Requirement*)>(code_+0x20a8350);
        for (size_t j=0;j<src.size();++j) {
            temp.cells[j].guid=src[j].guid;
            copy(&temp.cells[j].first,src[j].first,src[j].last);
        }
        reinterpret_cast<void(*)(Unlocks*,Byte*,const Unlocks*)>(code_+0x224ee90)(&temp.cells,xml,&src);
        rows.unlocks_[i]=std::make_shared<Owned>(temp.cells);
    }
    void capture(const Byte* target,const Byte* source,Byte* xml,const PoolCursor* cursor) {
        if (!target || !names_.count || names_.count>24) return;
        uint64_t id;
        Lease prior,parent;
        {
            std::lock_guard lock(mutex_);
            auto& out=entries_[target];
            prior=std::move(out.value);
            id=out.id=++serial_;
            if (auto it=entries_.find(source);it!=entries_.end()) parent=it->second.value;
        }
        auto rows=std::make_shared<Rows>();
        rows->count_=names_.count;
        if (xml && prior) *rows=*prior;
        for (bool message:{false,true}) {
            if (xml && !enter_(xml,message?"IncidentCommunication":"PerRegionUnlocks",0)) {
                if (!prior) return;
                continue;
            }
            if (source && !parent) return;
            if (message) {
                if (parent) rows->messages_=parent->messages_;
                else rows->messages_.fill(*reinterpret_cast<const Communication*(*)()>(code_+0x224f760)());
            } else {
                if (parent) rows->unlocks_=parent->unlocks_;
                else rows->unlocks_.fill(std::make_shared<Owned>(
                    *reinterpret_cast<const Unlocks*(*)()>(code_+0x224f230)()));
            }
            if (!xml) continue;
            for (unsigned i=0;i<names_.count;++i) {
                if (!enter_(xml,names_.rows[i].name,0)) continue;
                if (message) {
                    auto src=rows->messages_[i];
                    reinterpret_cast<void(*)(Communication*,Byte*,const Communication*)>(code_+0x224f480)(
                        &rows->messages_[i],xml,&src);
                } else readUnlocks(*rows,i,xml);
                if (!replacements::XmlColumns::leave(xml)) return;
            }
            if (!replacements::XmlColumns::leave(xml)) return;
        }
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
        if (source && !parent) return;
        auto read=reinterpret_cast<Byte(*)(Byte*,const char*,Byte*,uint32_t)>(image_+0x77d90);
        if (!rows->permissions.capture(parent?&parent->permissions:nullptr,xml,enter_,read,
                                       replacements::XmlColumns::leave)) return;
#endif
        if (cursor && !cursor->restored()) return;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it!=entries_.end() && it->second.id==id) it->second.value=std::move(rows);
    }
public:
#ifdef NMB_ENUM_PARTICIPANT_TRIAL
private:
    Byte* const image_;
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :CatalogBase(image,steam,names),image_(image) {}
#else
    using CatalogBase::CatalogBase;
#endif
    void reset(const Byte* target,const Byte* source) {capture(target,source,nullptr,nullptr);}
    void decode(const Byte* target,const Byte* source,Byte* xml) {
        PoolCursor cursor(xml);
        capture(target,source,xml,&cursor);
    }
};
}
