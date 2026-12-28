#pragma once
#include "region_happiness.h"
#include "region_pool_xml.h"
#include "layouts/offsets.h"
#include <mutex>
#include <unordered_map>
#include <vector>

namespace nmb::region::happiness {
using Byte=unsigned char;
struct Row {
    bool enabled{};
    std::vector<CitySize> sizes;
    float factor{};
};
using Lease=std::shared_ptr<const Row>;

class Catalog {
    using Fields=anno1800::game::RegionAttractivenessRow;
    static constexpr size_t offset=anno1800::game::RegionHappinessFeature::attractivenessRegions.offset;
    struct Native {
        Byte enabled;
        const CitySize *first,*last,*limit;
        float factor;
    };
    static_assert(sizeof(Native)==40 && offsetof(Native,enabled)==Fields::featureEnabled.offset &&
        offsetof(Native,first)==Fields::citySizesBegin.offset && offsetof(Native,last)==Fields::citySizesEnd.offset &&
        offsetof(Native,limit)==Fields::citySizesCapacity.offset &&
        offsetof(Native,factor)==Fields::happinessPerAttractivenessLevelDif.offset);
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
    void (*assign_)(const CitySize**,const CitySize*,const CitySize*);
    void (*destroy_)(Native*);

    const Entry* find(const Byte* property) const {
        auto it=records_.find(property);
        if (it==records_.end() || !it->second.rows[0]) return nullptr;
        auto& e=it->second;
        return memcmp(property+offset,e.stock.data(),e.stock.size())?nullptr:&e;
    }
    static Lease copy(const Native& source) {
        auto row=std::make_shared<Row>();
        row->enabled=source.enabled!=0;
        row->factor=source.factor;
        if (source.first!=source.last) row->sizes.assign(source.first,source.last);
        return row;
    }
    bool overrideRows(Entry& next,Byte* input) const {
        using Xml=replacements::XmlColumns;
        PoolCursor cursor(input);
        if (!enter_(input,"AttractivenessConfig",0)) return cursor.restored();
        if (enter_(input,"Region",0)) {
            for (unsigned j=0;j<names_.count;++j) {
                if (!enter_(input,names_.rows[j].name,0)) continue;
                // InheritedIndex borrows the unmodified list. Only the temporary
                // destination owns a game allocation and uses its destructor.
                auto prior=next.rows[j];
                auto first=prior->sizes.data();
                auto last=prior->sizes.empty()?first:first+prior->sizes.size();
                Native source{Byte(prior->enabled),first,last,last,prior->factor};
                struct Temp {
                    Native row{};
                    void (*destroy)(Native*);
                    ~Temp() { destroy(&row); }
                } temp{{},destroy_};
                temp.row.enabled=source.enabled;
                temp.row.factor=source.factor;
                if (first!=last) assign_(&temp.row.first,first,last);
                // The native return only reports the final optional factor.
                read_(&temp.row,input,&source);
                if (!Xml::leave(input)) return false;
                next.rows[j]=copy(temp.row);
            }
            if (!Xml::leave(input)) return false;
        }
        return Xml::leave(input) && cursor.restored();
    }
    void capture(const Byte* p,const Byte* parent,Byte* input) {
        if (!p || !names_.count || names_.count>24) return;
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
        if (!parent) next.rows.fill(copy(*common_));
        if (input && !overrideRows(next,input)) return;
        std::lock_guard lock(mutex_);
        auto it=records_.find(p);
        if (it!=records_.end() && it->second.serial==next.serial) it->second=std::move(next);
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names):names_(names),
        common_(reinterpret_cast<const Native*>(image+(steam?0x6429fe8:0x6424db8))),
        enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)),
        read_(reinterpret_cast<decltype(read_)>(image+(steam?0x2269800:0x2265e50))),
        assign_(reinterpret_cast<decltype(assign_)>(image+(steam?0x22f2d70:0x22ef3c0))),
        destroy_(reinterpret_cast<decltype(destroy_)>(image+(steam?0x1d01670:0x1cfdcb0))) {}
    void reset(const Byte* p,const Byte* parent) {
        // With no parent the native reset touches only States. A full
        // read always replaces the regions, even if the group is absent.
        if (parent) capture(p,parent,nullptr);
    }
    void decode(const Byte* p,const Byte* parent,Byte* input) { capture(p,parent,input); }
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
