#pragma once
#include "region_pools.h"
#include "region_replacements.h"
#include <algorithm>

namespace nmb::region {
// A host allocation can fail while native XML groups are still open.
// Remember the byte depth, since a nested push may relocate the stack.
class PoolCursor {
    unsigned char* reader_;
    uintptr_t at(size_t offset) const noexcept {
        uintptr_t p;
        memcpy(&p,reader_+offset,sizeof p);
        return p;
    }
    uintptr_t node_,depth_;
public:
    explicit PoolCursor(unsigned char* reader) noexcept
        :reader_(reader),node_(at(0x20)),depth_(at(16)-at(8)) {}
    PoolCursor(const PoolCursor&)=delete;
    bool restored() const noexcept {return at(0x20)==node_ && at(16)-at(8)==depth_;}
    ~PoolCursor() {
        auto first=at(8),top=at(16);
        if (top<first || top>at(24) || top-first<=depth_ || (top-first-depth_)%sizeof(void*)) return;
        while (at(16)-first>depth_) if (!replacements::XmlColumns::leave(reader_)) break;
    }
};

// Private companion to the eight inline TourismFeature lists. The caller
// pins the same validated table for the entire asset inheritance pass.
class SpecialistRows {
    RegionTable names_;
    const unsigned char* code_;
    std::array<std::vector<SpecialistPool>,24> rows_;
    SpecialistRows(const RegionTable& names,const unsigned char* code):names_(names),code_(code) {}
    using Copy=void(*)(PoolHeader*,const SpecialistPool*,const SpecialistPool*);
    using Decode=void(*)(PoolHeader*,void*,const PoolHeader*);
    struct Temporary {
        PoolHeader header{};
        void (*destroy)(PoolHeader*);
        ~Temporary(){destroy(&header);}
    };
public:
    // Call only after native reset or group entry has initialized the
    // shared row. A mod may populate its SpecialistPools list.
    static std::shared_ptr<const SpecialistRows> defaults(unsigned char* image,bool steam,const RegionTable& names) {
        auto code=image+(steam?0x39b0:0);
        auto native=reinterpret_cast<const PoolHeader*(*)()>(code+0x20fee10)();
        auto result=std::shared_ptr<SpecialistRows>(new SpecialistRows(names,code));
        if (native->first!=native->last)
            for (size_t i=0;i<names.count;++i) result->rows_[i].assign(native->first,native->last);
        return result;
    }
    // Start on TourismFeature in stack mode. The game allocates and
    // releases the temporary vector. Only the two meaningful fields escape.
    static std::unique_ptr<SpecialistRows> parse(unsigned char* image,bool steam,unsigned char* reader,
        const RegionTable& names,const SpecialistRows* parent=nullptr) {
        if (!image || !reader || !reader[0x91]) return {};
        RegionTable checked;
        if (!names.count || !checked.append(names.rows.data(),names.count)) return {};
        auto code=image+(steam?0x39b0:0);
        if (parent) {
            if (parent->code_!=code || parent->names_.count!=names.count) return {};
            for (size_t i=0;i<names.count;++i) {
                auto& a=names.rows[i];
                auto& b=parent->names_.rows[i];
                if (a.id!=b.id || a.ordinal!=b.ordinal || strcmp(a.name,b.name) || strcmp(a.owner,b.owner)) return {};
            }
        }
        auto result=std::unique_ptr<SpecialistRows>(new SpecialistRows(names,code));
        auto enter=reinterpret_cast<decltype(replacements::XmlColumns::enter)>(image+0x8c250);
        auto leave=replacements::XmlColumns::leave;
        PoolCursor cursor(reader);
        if (!enter(reader,"RegionSpecialistPools",0)) {
            if (parent) result->rows_=parent->rows_;
        } else {
            for (size_t i=0;i<names.count;++i) {
                PoolHeader inherited{};
                if (parent && !parent->rows_[i].empty()) {
                    auto& src=parent->rows_[i];
                    inherited.first=src.data();
                    inherited.last=inherited.limit=src.data()+src.size();
                }
                Temporary row{{},reinterpret_cast<void(*)(PoolHeader*)>(image+0xc89b0)};
                if (inherited.first) reinterpret_cast<Copy>(code+0x20a7710)(
                    &row.header,inherited.first,inherited.last);
                if (enter(reader,names.rows[i].name,0)) {
                    reinterpret_cast<Decode>(code+0x20fe910)(&row.header,reader,&inherited);
                    if (!leave(reader)) return {};
                }
                auto& dst=result->rows_[i];
                for (auto p=row.header.first;p!=row.header.last;++p)
                    dst.push_back({p->level,0,p->guid});
            }
            if (!leave(reader)) return {};
        }
        if (!cursor.restored()) return {};
        return result;
    }

    std::unique_ptr<SpecialistLists> snapshot(std::span<const SpecialistLists::List,8> stock) const {
        std::array<SpecialistLists::List,32> all{};
        std::copy(stock.begin(),stock.end(),all.begin());
        for (size_t i=0;i<names_.count;++i) all[i+8]=rows_[i];
        return std::make_unique<SpecialistLists>(std::span(all).first(8+names_.count));
    }
};
}
