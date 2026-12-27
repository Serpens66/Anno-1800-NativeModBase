#pragma once
#include "region_pool_xml.h"
#include "enum_archive_api.h"
#include <mutex>
#include <optional>
#include <stdexcept>
#include <span>
#include <unordered_map>

namespace nmb::region::menu {
using Byte=unsigned char;
struct Assets { Byte **first,**last,**end; };
struct Ids { uint32_t *first,*last,*end; };
using Categories=std::array<Ids,4>;
static_assert(sizeof(Assets)==0x18 && sizeof(Categories)==0x60);

// The wheel owns one native asset vector per region. The bar owns two.
// Slot 7 can modify nested assets, so even clones require independent copies.
class Rows {
    template<bool> friend class Catalog;
    std::array<std::array<Assets,2>,24> rows_{};
    // The native asset copy constructor records its source at +40h.
    // Keep that chain alive through the last embedded asset destructor.
    std::shared_ptr<const Rows> parent_;
    const Byte* (*config_)(Byte*){};
    std::unique_ptr<Categories[]> categories_;
    void (*destroyCategories_)(Categories*){};
    unsigned count_{},sides_,categoryCount_{};
    void (*destroy_)(Assets*);
public:
    Rows(const Rows&)=delete;
    Rows(unsigned sides,void (*destroy)(Assets*)):sides_(sides),destroy_(destroy){}
    ~Rows() {
        while (count_) destroy_(rows_[--count_].data());
        while (categoryCount_) destroyCategories_(&categories_[--categoryCount_]);
    }
    std::span<const uint32_t> categories(unsigned region,unsigned mode) const {
        if (region<8 || region-8>=categoryCount_ || mode>=4) return {};
        const auto& list=categories_[region-8][mode];
        return list.first==list.last?std::span<const uint32_t>{}:std::span<const uint32_t>{list.first,list.last};
    }
    size_t size(unsigned region,unsigned side) const {
        if (region<8 || region-8>=count_ || side>=sides_) return 0;
        const auto& row=rows_[region-8][side];
        return row.first==row.last?0:static_cast<size_t>(row.last-row.first);
    }
    std::optional<uint32_t> building(unsigned region,unsigned side,size_t index) const {
        auto item=asset(region,side,index);
        auto config=item?config_(item):nullptr;
        if (!config) return {};
        uint32_t guid;
        memcpy(&guid,config+0x10,sizeof guid);
        return guid;
    }
    // The profile resolves each menu item separately. A failed getter
    // must not be collapsed into a valid property with building GUID 0.
    std::vector<NmbMenuButton> buttons(unsigned region,unsigned side) const {
        auto n=size(region,side);
        if (sides_==1 && n>9) n=9;
        if (n>NMB_ENUM_RECORD_LIMIT/5) throw std::length_error("regional pin list exceeds archive limit");
        std::vector<NmbMenuButton> out(n);
        for (size_t i=0;i<n;++i)
            if (auto guid=building(region,side,i)) out[i]={*guid,0,1,0};
        return out;
    }
    Byte* asset(unsigned region,unsigned side,size_t index) const {
        return index<size(region,side)?rows_[region-8][side].first[index]:nullptr;
    }
};

template<bool Bar>
class Catalog {
    using Lease=std::shared_ptr<const Rows>;
    struct Entry { Lease value; uint64_t serial; };
    static constexpr unsigned sides=Bar?2:1;
    Byte* const code_;
    const RegionTable& names_;
    decltype(replacements::XmlColumns::enter) enter_;
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t serial_{};

    // RegionMenu and PinButtonRegions share the outer property, but
    // an omitted group keeps the earlier reset result. The game resolves
    // the parent again between reset and decoding the two groups.
    bool categories(Rows& rows,const Lease& parent,Byte* xml,bool present) {
        auto init=reinterpret_cast<Categories*(*)(Categories*)>(code_+0x218f250);
        auto assign=reinterpret_cast<Categories*(*)(Categories*,const Categories*)>(code_+0x218f620);
        auto read=reinterpret_cast<void(*)(Categories*,Byte*,const Categories*)>(code_+0x218f310);
        auto defaults=parent?nullptr:reinterpret_cast<const Categories*(*)()>(code_+0x218f9b0)();
        rows.destroyCategories_=reinterpret_cast<void(*)(Categories*)>(code_+0x218f2c0);
        rows.categories_=std::make_unique<Categories[]>(names_.count);
        for (unsigned i=0;i<names_.count;++i) {
            auto dst=&rows.categories_[i];
            auto src=parent?&parent->categories_[i]:defaults;
            init(dst);
            ++rows.categoryCount_;
            assign(dst,src);
            if (present && enter_(xml,names_.rows[i].name,0)) {
                read(dst,xml,src);
                if (!replacements::XmlColumns::leave(xml)) return false;
            }
        }
        return !present || replacements::XmlColumns::leave(xml);
    }

    void capture(const Byte* target,const Byte* source,Byte* xml,const Lease* expected=nullptr) {
        if (!target || !names_.count || names_.count>24) return;
        std::optional<PoolCursor> cursor;
        if (xml) cursor.emplace(xml);
        if constexpr (!Bar) {
            if (xml && !enter_(xml,"RightClickMenuRegions",0)) return;
        }
        uint64_t serial;
        Lease retired,parent;
        {
            std::lock_guard lock(mutex_);
            auto& out=entries_[target];
            retired=std::move(out.value);
            serial=out.serial=++serial_;
            if (auto it=entries_.find(source);it!=entries_.end()) parent=it->second.value;
        }
        if (source && (!parent || (expected && *expected!=parent))) return;
        auto rows=std::make_shared<Rows>(sides,reinterpret_cast<void(*)(Assets*)>(
            code_+(Bar?0x2190780:0x2373460)));
        bool pins=xml!=nullptr;
        if constexpr (Bar) {
            const bool present=xml && enter_(xml,"RegionMenu",0);
            if (xml && !present && !retired) return;
            if (!categories(*rows,xml && !present?retired:parent,xml,present) ||
                (xml && !cursor->restored())) return;
            pins=xml && enter_(xml,"PinButtonRegions",0);
            if (xml && !pins) {
                if (!retired) return;
                parent=retired;
            }
        }
        rows->parent_=parent;
        rows->config_=reinterpret_cast<decltype(rows->config_)>(code_+0x20078e0);
        auto defaults=parent?nullptr:reinterpret_cast<const Assets*(*)()>(
            code_+(Bar?0x2191390:0x23739c0))();
        auto init=reinterpret_cast<void(*)(Assets*)>(code_+(Bar?0x21906d0:0x23733f0));
        auto assign=reinterpret_cast<void(*)(Assets*,Byte**,Byte**)>(code_+0x20a8b50);
        auto read=reinterpret_cast<void(*)(Assets*,Byte*,const Assets*)>(code_+(Bar?0x21907b0:0x2373480));
        for (unsigned i=0;i<names_.count;++i) {
            auto dst=rows->rows_[i].data();
            auto src=parent?parent->rows_[i].data():defaults;
            init(dst);
            ++rows->count_;
            for (unsigned j=0;j<sides;++j) assign(dst+j,src[j].first,src[j].last);
            if (pins && enter_(xml,names_.rows[i].name,0)) {
                read(dst,xml,src);
                if (!replacements::XmlColumns::leave(xml)) return;
            }
        }
        if (pins && (!replacements::XmlColumns::leave(xml) || !cursor->restored())) return;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it!=entries_.end() && it->second.serial==serial) it->second.value=std::move(rows);
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :code_(image+(steam?0x39b0:0)),names_(names),
         enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)) {}
    void reset(const Byte* target,const Byte* source) {capture(target,source,nullptr);}
    void decode(const Byte* target,const Byte* source,Byte* xml) {capture(target,source,xml);}
    Lease pin(const Byte* target) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        return it==entries_.end()?nullptr:it->second.value;
    }
    void retire(const Byte* target) {
        // Asset destructors may call other property hooks.
        Lease retired;
        std::lock_guard lock(mutex_);
        if (auto it=entries_.find(target);it!=entries_.end()) {
            retired=std::move(it->second.value);
            entries_.erase(it);
        }
    }
    template<class Invoke>
    Byte* clone(Byte* source,void* owner,Invoke invoke) {
        auto original=pin(source);
        auto target=invoke(source,owner);
        if (target && target!=source) {
            try {capture(target,source,nullptr,&original);}
            catch (const std::bad_alloc&) {retire(target);}
        }
        return target;
    }
    Byte process(const Byte* property) const {
        auto rows=pin(property);
        if (!rows) return 0;
        auto visit=reinterpret_cast<Byte(*)(Byte*)>(code_+0x1ff6570);
        Byte result{};
        for (unsigned i=0;i<rows->count_;++i) for (unsigned j=0;j<sides;++j) {
            const auto& list=rows->rows_[i][j];
            for (auto item=list.first;item!=list.last;++item)
                if (*item) result|=visit(*item);
        }
        return result;
    }
};
}
