#pragma once
#include "region_workforce.h"
#include "region_pool_xml.h"
#include <bit>
#include <mutex>
#include <unordered_map>

namespace nmb::region::workforce {
// GoodValueBalancing has eight owning vectors. Only a temporary row
// passed to the game's XML reader may contain game-allocated storage.
class Catalog final {
    using Byte=unsigned char;
    using Lease=std::shared_ptr<const Projection>;
    struct Entry { Lease value; uint64_t id; };
    std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t serial_{};
    Byte *const image_,*const code_;
    const RegionTable& names_;
    struct Temporary {
        Row row{};
        void (*destroy)(Row*);
        ~Temporary(){ destroy(&row); }
    };

    static bool input(const Row& row,Projection::Input& dst) {
        auto a=reinterpret_cast<uintptr_t>(row.begin),b=reinterpret_cast<uintptr_t>(row.end);
        auto c=reinterpret_cast<uintptr_t>(row.limit);
        if ((!a && c) || a>b || b>c || a%alignof(Tier) || (b-a)%sizeof(Tier) || (c-a)%sizeof(Tier)) return false;
        dst={{row.begin,(b-a)/sizeof(Tier)},row.modifier};
        return true;
    }
    void capture(const Byte* target,const Byte* source,Byte* xml,const PoolCursor* cursor=nullptr) {
        if (!target || !names_.count || names_.count>24) return;
        uint64_t id;
        Lease resetRows,parent;
        {
            std::lock_guard lock(mutex_);
            auto& out=entries_[target];
            resetRows=std::move(out.value);
            id=out.id=++serial_;
            if (auto it=entries_.find(source);it!=entries_.end()) parent=it->second.value;
        }
        std::array<Projection::Input,32> inputs{};
        using Columns=replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Columns::enter)>(image_+0x8c250);
        bool group=xml && enter(xml,"WorkforceData",0);
        // Missing XML retains slot +18's rows but can still change all
        // four scalar factors. A present group uses the second parent.
        if (xml && !group) {
            if (!resetRows) return;
            parent=resetRows;
        } else if (source && !parent) return;
        auto view=parent?parent->select(1u<<8):nullptr;
        if (parent && !view) return;
        auto common=view?nullptr:reinterpret_cast<const Row*(*)()>(code_+0x225e250)();
        std::array<std::vector<Tier>,24> decoded;
        for (unsigned i=0;i<names_.count;++i) {
            auto src=view?&view->rows[8+i]:common;
            auto& dst=inputs[8+i];
            if (!src || !input(*src,dst)) return;
            if (!group || !enter(xml,names_.rows[i].name,0)) continue;
            Temporary temp{{},reinterpret_cast<void(*)(Row*)>(image_+0xc89b0)};
            if (!dst.tiers.empty())
                reinterpret_cast<void(*)(Row*,const Tier*,const Tier*)>(code_+0x2133930)(
                    &temp.row,src->begin,src->end);
            temp.row.modifier=src->modifier;
            reinterpret_cast<void(*)(Row*,Byte*,const Row*)>(code_+0x225dd20)(&temp.row,xml,src);
            if (!Columns::leave(xml) || !input(temp.row,dst)) return;
            if (!dst.tiers.empty()) decoded[i].assign(dst.tiers.begin(),dst.tiers.end());
            dst.tiers=decoded[i];
        }
        if (group && !Columns::leave(xml)) return;
        if (cursor && !cursor->restored()) return;
        // A native call can retire the property. Read its vectors only
        // after checking the entry and keep retirement out until copied.
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it==entries_.end() || it->second.id!=id) return;
        Factors factors;
        memcpy(&factors,target+0x10,sizeof factors);
        for (unsigned i=0;i<8;++i) {
            Row row;
            memcpy(&row,target+0x20+i*sizeof(Row),sizeof row);
            if (!input(row,inputs[i])) return;
        }
        it->second.value=std::make_shared<Projection>(factors,std::span(inputs).first(8+names_.count));
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :image_(image),code_(image+(steam?0x39b0:0)),names_(names) {}
    void reset(const Byte* target,const Byte* source) { capture(target,source,nullptr); }
    void decode(const Byte* target,const Byte* source,Byte* xml) {
        PoolCursor cursor(xml);
        capture(target,source,xml,&cursor);
    }
    Lease pin(const Byte* target) {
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
}
