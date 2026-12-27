#pragma once
#include "region_pool_xml.h"
#include <mutex>
#include <string>
#include <unordered_map>

namespace nmb::region::incidents {
using Byte=unsigned char;
struct Unit { const wchar_t* file; float weight; uint16_t type,pad; };
struct Row {
    const Unit *first,*last,*end;
    std::array<uint32_t,6> values;
    const wchar_t *right,*left;
};
static_assert(sizeof(Unit)==16 && sizeof(Row)==0x40 && offsetof(Row,right)==0x30);

// All pointers consumed by the resolver must remain stable after the source
// property is gone, including the per-unit filename and both side filenames.
class OwnedRow final {
    std::vector<Unit> units_;
    std::vector<std::wstring> strings_;
    Row data_{};
    static const wchar_t* copy(const wchar_t* src,std::wstring& storage) {
        if (!src) return nullptr;
        storage=src;
        return storage.c_str();
    }
public:
    OwnedRow(const OwnedRow&)=delete;
    explicit OwnedRow(const Row& row) {
        if (row.first!=row.last) units_.assign(row.first,row.last);
        strings_.resize(2+units_.size());
        data_.values=row.values;
        data_.right=copy(row.right,strings_[0]);
        data_.left=copy(row.left,strings_[1]);
        for (size_t j=0;j<units_.size();++j)
            units_[j].file=copy(units_[j].file,strings_[j+2]);
        if (!units_.empty()) {
            data_.first=units_.data();
            data_.last=data_.end=data_.first+units_.size();
        }
    }
    const Row* data() const { return &data_; }
};

class Rows {
    friend class Catalog;
    std::array<std::shared_ptr<const OwnedRow>,24> units_{};
    std::array<uint16_t,24> sounds_{};
    unsigned count_{};
public:
    const Byte* resolver(unsigned region) const {
        if (region<8 || region-8>=count_ || !units_[region-8]) return nullptr;
        return reinterpret_cast<const Byte*>(units_[region-8]->data());
    }
    uint16_t murmur(unsigned region) const {
        return region>=8 && region-8<count_?sounds_[region-8]:0;
    }
};

template<class Snapshot>
class CatalogBase {
protected:
    using Lease=std::shared_ptr<const Snapshot>;
    struct Entry { Lease value; uint64_t id; };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t serial_{};
    Byte* const code_;
    const RegionTable& names_;
    decltype(replacements::XmlColumns::enter) enter_;
public:
    CatalogBase(Byte* image,bool steam,const RegionTable& names)
        :code_(image+(steam?0x39b0:0)),names_(names),
         enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)) {}
    Lease pin(const Byte* target) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        return it==entries_.end()?nullptr:it->second.value;
    }
    void retire(const Byte* target) {
        std::lock_guard lock(mutex_);
        entries_.erase(target);
    }
    template<class Invoke>
    Byte* clone(Byte* source,void* owner,Invoke invoke) {
        auto original=pin(source);
        auto target=invoke(source,owner);
        if (!target || target==source) return target;
        std::lock_guard lock(mutex_);
        entries_.erase(target);
        auto it=entries_.find(source);
        if (original && it!=entries_.end() && it->second.value==original) {
            try { entries_.emplace(target,Entry{std::move(original),++serial_}); }
            catch (const std::bad_alloc&) {}
        }
        return target;
    }
};

class Catalog : public CatalogBase<Rows> {
    struct Temporary {
        Row row{};
        void (*destroy)(Row*);
        ~Temporary(){destroy(&row);}
    };
    void readRow(Rows& rows,unsigned i,Byte* cursor) {
        auto src=rows.units_[i]->data();
        Temporary temp{{},reinterpret_cast<void(*)(Row*)>(code_+0x22712d0)};
        reinterpret_cast<void(*)(Row*)>(code_+0x2271210)(&temp.row);
        if (src->first!=src->last)
            reinterpret_cast<void(*)(Row*,const Unit*,const Unit*)>(code_+0x22ef170)(&temp.row,src->first,src->last);
        temp.row.values=src->values;
        auto assign=reinterpret_cast<void(*)(const wchar_t**,const wchar_t* const*)>(code_+0x209b780);
        assign(&temp.row.right,&src->right);
        assign(&temp.row.left,&src->left);
        reinterpret_cast<void(*)(Row*,Byte*,const Row*)>(code_+0x2271320)(&temp.row,cursor,src);
        rows.units_[i]=std::make_shared<OwnedRow>(temp.row);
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
        // Each group independently keeps the reset row when omitted.
        auto rows=std::make_shared<Rows>();
        rows->count_=names_.count;
        if (xml && prior) *rows=*prior;
        for (bool sound:{false,true}) {
            if (xml && !enter_(xml,sound?"IncidentMurmur":"ResolverConfigurationPerRegion",0)) {
                if (!prior) return;
                continue;
            }
            if (source && !parent) return;
            if (sound) {
                if (parent) rows->sounds_=parent->sounds_;
                else rows->sounds_.fill(*reinterpret_cast<const uint16_t*(*)()>(code_+0x2271c40)());
            } else {
                if (parent) rows->units_=parent->units_;
                else rows->units_.fill(std::make_shared<OwnedRow>(
                    *reinterpret_cast<const Row*(*)()>(code_+0x2271ad0)()));
            }
            if (!xml) continue;
            for (unsigned i=0;i<names_.count;++i) {
                if (!enter_(xml,names_.rows[i].name,0)) continue;
                if (sound) reinterpret_cast<void(*)(uint16_t*,Byte*)>(code_+0x205fb90)(&rows->sounds_[i],xml);
                else readRow(*rows,i,xml);
                if (!replacements::XmlColumns::leave(xml)) return;
            }
            if (!replacements::XmlColumns::leave(xml)) return;
        }
        if (cursor && !cursor->restored()) return;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it!=entries_.end() && it->second.id==id) it->second.value=std::move(rows);
    }
public:
    using CatalogBase::CatalogBase;
    void reset(const Byte* target,const Byte* source) {capture(target,source,nullptr,nullptr);}
    void decode(const Byte* target,const Byte* source,Byte* xml) {
        PoolCursor cursor(xml);
        capture(target,source,xml,&cursor);
    }
};
}
