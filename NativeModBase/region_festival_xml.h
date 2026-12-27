#pragma once
#include "region_pool_xml.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region::festivals {
// FestivalsPerRegion is the final 32 bytes of IncidentFestival. A row is
// the game's complete AllowedFestivals mask, not a FestivalType ordinal.
class Catalog final {
    using Byte=unsigned char;
    using Masks=std::array<uint32_t,32>;
    struct Entry { uint64_t id; std::optional<Masks> masks; };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t serial_{};
    Byte *const code_,*const common_;
    const RegionTable& names_;
    decltype(replacements::XmlColumns::enter) enter_;

    std::optional<Masks> find(const Byte* property) const {
        auto it=entries_.find(property);
        if (it==entries_.end() || !it->second.masks ||
            memcmp(property+0xcc0,it->second.masks->data(),32)) return {};
        return it->second.masks;
    }
    void capture(const Byte* target,const Byte* source,Byte* xml,const PoolCursor* cursor=nullptr) {
        if (!target || !names_.count || names_.count>24) return;
        uint64_t id{};
        Masks masks{};
        {
            std::lock_guard lock(mutex_);
            auto& out=entries_[target];
            out={++serial_,{}};
            id=out.id;
            if (source) {
                auto parent=find(source);
                if (!parent) return;
                masks=*parent;
            } else {
                // Both native branches have already initialized this cell.
                uint32_t common;
                memcpy(&common,common_,4);
                masks.fill(common);
            }
            memcpy(masks.data(),target+0xcc0,32);
        }
        if (xml) {
            for (unsigned j=0;j<names_.count;++j) {
                if (!enter_(xml,names_.rows[j].name,0)) continue;
                reinterpret_cast<void(*)(uint32_t*,Byte*)>(code_+0x2278960)(&masks[8+j],xml);
                if (!replacements::XmlColumns::leave(xml)) return;
            }
            if (!replacements::XmlColumns::leave(xml) || !cursor->restored()) return;
        }
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it!=entries_.end() && it->second.id==id) it->second.masks=masks;
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :code_(image+(steam?0x39b0:0)),common_(image+(steam?0x642a6c4:0x6425494)),names_(names),
         enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)) {}
    void reset(const Byte* target,const Byte* parent) { capture(target,parent,nullptr); }
    void decode(const Byte* target,const Byte* parent,Byte* xml) {
        PoolCursor cursor(xml);
        if (enter_(xml,"FestivalsPerRegion",0)) capture(target,parent,xml,&cursor);
    }
    void retire(const Byte* target) {
        std::lock_guard lock(mutex_);
        entries_.erase(target);
    }
    std::optional<uint32_t> get(const Byte* target,unsigned ordinal) const {
        if (ordinal>=8+names_.count || ordinal>=32) return {};
        std::lock_guard lock(mutex_);
        auto masks=find(target);
        if (!masks) return {};
        return (*masks)[ordinal];
    }
    template<class Invoke>
    Byte* clone(Byte* source,void* owner,Invoke invoke) {
        uint64_t id{};
        {
            std::lock_guard lock(mutex_);
            auto it=entries_.find(source);
            if (it!=entries_.end()) id=it->second.id;
        }
        auto target=invoke(source,owner);
        if (!target || target==source) return target;
        std::lock_guard lock(mutex_);
        entries_.erase(target);
        auto it=entries_.find(source);
        if (it!=entries_.end() && it->second.id==id) {
            auto masks=find(source);
            if (masks && !memcmp(target+0xcc0,masks->data(),32)) {
                try { entries_.emplace(target,Entry{++serial_,masks}); }
                catch (const std::bad_alloc&) {}
            }
        }
        return target;
    }
};
}
