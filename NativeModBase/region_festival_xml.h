#pragma once
#include "region_pool_xml.h"
#ifdef NMB_ENUM_FESTIVAL_TRIAL
#include "festival_rows.h"
#endif
#include <mutex>
#include <unordered_map>

namespace nmb::region::festivals {
// FestivalsPerRegion is the final 32 bytes of IncidentFestival. A row is
// the game's complete AllowedFestivals mask, not a FestivalType ordinal.
class Catalog final {
    using Byte=unsigned char;
    using Masks=std::array<uint32_t,32>;
    struct Entry {
        uint64_t id;
        std::optional<Masks> masks;
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        std::shared_ptr<const nmb::festivals::Rows> rows{};
#endif
    };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t serial_{};
    Byte *const code_,*const common_;
#ifdef NMB_ENUM_FESTIVAL_TRIAL
    Byte* const image_;
    const bool steam_;
#endif
    const RegionTable& names_;
    decltype(replacements::XmlColumns::enter) enter_;

    static bool matches(const Byte* property,const Masks& masks) {
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        if (!nmb::festivals::staged) return !memcmp(property+0xcc0,masks.data(),32);
        // The extra bits live only in the companion. Retain the identity
        // check against all eight untouched original words.
        uint32_t stock[8]{};
        constexpr auto low=(uint32_t{1}<<nmb::festivals::candidates.firstOrdinal)-1;
        for (unsigned i=0;i<8;++i) stock[i]=masks[i]&low;
        return !memcmp(property+0xcc0,stock,sizeof stock);
#else
        return !memcmp(property+0xcc0,masks.data(),32);
#endif
    }
    std::optional<Masks> find(const Byte* property) const {
        auto it=entries_.find(property);
        if (it==entries_.end() || !it->second.masks ||
            !matches(property,*it->second.masks)) return {};
        return it->second.masks;
    }
    void capture(const Byte* target,const Byte* source,Byte* xml,const PoolCursor* cursor=nullptr) {
        if (!target || names_.count>24) return;
#ifndef NMB_ENUM_FESTIVAL_TRIAL
        if (!names_.count) return;
#endif
        uint64_t id{};
        Masks masks{};
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        std::shared_ptr<const nmb::festivals::Rows> inherited;
#endif
        {
            std::lock_guard lock(mutex_);
            auto& out=entries_[target];
            out={++serial_,{}};
            id=out.id;
            if (source) {
                auto parent=find(source);
                if (!parent) return;
                masks=*parent;
#ifdef NMB_ENUM_FESTIVAL_TRIAL
                inherited=entries_.at(source).rows;
                if (nmb::festivals::staged && !inherited) return;
#endif
            } else {
                // Both native branches have already initialized this cell.
                uint32_t common;
                memcpy(&common,common_,4);
                masks.fill(common);
            }
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            if (!nmb::festivals::staged)
#endif
                memcpy(masks.data(),target+0xcc0,32);
        }
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        std::shared_ptr<const nmb::festivals::Rows> rows;
        if (nmb::festivals::staged) {
            rows=nmb::festivals::Rows::read(image_,steam_,xml,inherited);
            if (!rows || (xml && !cursor->restored())) return;
            if (xml && enter_(xml,"FestivalsPerRegion",0)) {
                for (unsigned j=0;j<8+names_.count;++j) {
                    auto name=j<8?RegionTable::fixed[j]:names_.rows[j-8].name;
                    if (!enter_(xml,name,0)) continue;
                    if (!nmb::festivals::MaskRead::decode(image_,steam_,masks[j],xml) ||
                        !replacements::XmlColumns::leave(xml)) return;
                }
                if (!replacements::XmlColumns::leave(xml) || !cursor->restored()) return;
            }
        } else
#endif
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
        if (it!=entries_.end() && it->second.id==id) {
#ifdef NMB_ENUM_FESTIVAL_TRIAL
            it->second.rows=std::move(rows);
#endif
            it->second.masks=masks;
        }
    }
public:
    Catalog(Byte* image,bool steam,const RegionTable& names)
        :code_(image+(steam?0x39b0:0)),common_(image+(steam?0x642a6c4:0x6425494)),
#ifdef NMB_ENUM_FESTIVAL_TRIAL
         image_(image),steam_(steam),
#endif
         names_(names),
         enter_(reinterpret_cast<decltype(enter_)>(image+0x8c250)) {}
    void reset(const Byte* target,const Byte* parent) { capture(target,parent,nullptr); }
    void decode(const Byte* target,const Byte* parent,Byte* xml) {
        PoolCursor cursor(xml);
#ifdef NMB_ENUM_FESTIVAL_TRIAL
        if (nmb::festivals::staged) return capture(target,parent,xml,&cursor);
#endif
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
#ifdef NMB_ENUM_FESTIVAL_TRIAL
    // Return -2 to resume the unmodified stock loops. No lock spans a game call.
    int choose(const Byte* property,unsigned ordinal,Byte* manager,const Byte* generator) const {
        if (ordinal>=32) return -2;
        uint32_t mask{};
        std::shared_ptr<const nmb::festivals::Rows> pinned;
        {
            std::lock_guard lock(mutex_);
            auto masks=find(property);
            if (!masks) return -2;
            mask=(*masks)[ordinal];
            if (!(mask>>nmb::festivals::candidates.firstOrdinal)) return -2;
            pinned=entries_.at(property).rows;
        }
        return pinned?pinned->choose(image_,steam_,manager,property,mask,generator):-2;
    }
    std::shared_ptr<const nmb::festivals::Rows> rows(const Byte* target) const {
        std::lock_guard lock(mutex_);
        if (!find(target)) return {};
        return entries_.at(target).rows;
    }
#endif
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
            if (masks && matches(target,*masks)) {
                try {
                    auto entry=it->second;
                    entry.id=++serial_;
                    entries_.emplace(target,std::move(entry));
                }
                catch (const std::bad_alloc&) {}
            }
        }
        return target;
    }
};
}
