#pragma once
#include "region_pool_xml.h"
#include "layouts/offsets.h"
#include <mutex>
#include <unordered_map>

namespace nmb::region {
// Private to one asset generation. Capture the eight native rows while the
// caller owns the property. The visitor never dereferences a retired vector.
class SpecialistCatalog {
    using Byte=unsigned char;
    using Rows=std::shared_ptr<const SpecialistRows>;
public:
    using Lease=std::shared_ptr<const SpecialistLists>;
private:
    struct Entry { Rows rows; Lease lists; uint64_t ticket; };
    mutable std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    Byte* image_;
    bool steam_,closed_{},published_{};
    RegionTable names_;
    uint64_t next_{};

    friend class SpecialistVisitors;
    // Publication consumes one fresh generation. A delayed close from a
    // preceding swap cannot affect a newly selected catalog at the same address.
    bool claim(const Byte* property) {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (closed_ || published_ || it==entries_.end() || !it->second.lists) return false;
        published_=true;
        return true;
    }

    static Lease retain(const Byte* property,const SpecialistRows& rows) {
        constexpr auto offset=anno1800::game::RegionTourismFeature::regionSpecialistPools.offset;
        std::array<SpecialistLists::List,8> stock{};
        for (size_t i=0;i<stock.size();++i) {
            PoolHeader h{};
            memcpy(&h,property+offset+sizeof(h)*i,sizeof h);
            auto first=reinterpret_cast<uintptr_t>(h.first),last=reinterpret_cast<uintptr_t>(h.last);
            auto end=reinterpret_cast<uintptr_t>(h.limit);
            if ((!first && end) || first>last || last>end || first%alignof(SpecialistPool) ||
                (end-first)%sizeof(SpecialistPool) || (last-first)%sizeof(SpecialistPool)) return {};
            if (first!=last) stock[i]={h.first,(last-first)/sizeof(SpecialistPool)};
        }
        auto snapshot=rows.snapshot(stock);
        return snapshot->forSelector()?std::move(snapshot):nullptr;
    }

public:
    SpecialistCatalog(Byte* image,bool steam,const RegionTable& names)
        :image_(image),steam_(steam),names_(names) {}

    // Slot +18 also runs on its own. The original has just assigned
    // all eight headers, independently of any later XML override.
    void reset(const Byte* target,const Byte* source) {
        std::lock_guard lock(mutex_);
        entries_.erase(target);
        if (!target || closed_ || !names_.count) return;
        Rows rows;
        if (source) {
            auto it=entries_.find(source);
            if (it==entries_.end() || !it->second.rows) return;
            rows=it->second.rows;
        } else rows=SpecialistRows::defaults(image_,steam_,names_);
        auto lists=retain(target,*rows);
        if (lists) entries_.emplace(target,Entry{std::move(rows),std::move(lists),++next_});
    }
    void overrideRows(const Byte* target,const Byte* source,Byte* reader) {
        // The second resolver matters only if this group exists.
        auto enter=reinterpret_cast<decltype(replacements::XmlColumns::enter)>(image_+0x8c250);
        if (!enter(reader,"RegionSpecialistPools",0)) return;
        if (!replacements::XmlColumns::leave(reader)) return retire(target);
        decode(target,source,reader,true);
    }

    bool decode(const Byte* target,const Byte* source,Byte* reader,bool initialized=false) {
        if (!target) return false;
        Rows inherited;
        uint64_t ticket;
        {
            std::lock_guard lock(mutex_);
            if (closed_) return false;
            if (auto it=entries_.find(source);it!=entries_.end()) inherited=it->second.rows;
            ticket=++next_;
            entries_.insert_or_assign(target,Entry{{},{},ticket});
        }
        // Never treat a missing parent as the game's default branch.
        if (source==target || (source && !inherited)) return false;
        if (initialized && !source) inherited=SpecialistRows::defaults(image_,steam_,names_);
        Rows rows=SpecialistRows::parse(image_,steam_,reader,names_,inherited.get());
        if (!rows) return false;
        // The native reader can reenter. Revalidate before touching the
        // property and serialize the copy with retirement before destruction.
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it==entries_.end() || it->second.ticket!=ticket) return false;
        auto lists=retain(target,*rows);
        if (!lists) return false;
        it->second={std::move(rows),std::move(lists),ticket};
        return true;
    }

    // Slot 8 constructs a new property and copies all eight lists. Bind
    // both ends of that single call. Do not select by address after reuse.
    template<class Invoke>
    Byte* clone(Byte* source,void* owner,Invoke original) {
        uint64_t ticket{};
        {
            std::lock_guard lock(mutex_);
            auto it=entries_.find(source);
            if (it!=entries_.end() && it->second.rows) ticket=it->second.ticket;
        }
        auto target=original(source,owner);
        if (!target) return nullptr;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(source);
        if (!ticket || target==source || it==entries_.end() || it->second.ticket!=ticket) {
            entries_.erase(target);
        } else {
            // Immutable until the next decode, shared even after source retirement.
            Entry copy{it->second.rows,it->second.lists,++next_};
            try {
                entries_.insert_or_assign(target,std::move(copy));
            } catch (const std::bad_alloc&) {
                // Allocation belongs to the game even if publication failed.
                entries_.erase(target);
            }
        }
        return target;
    }
    Lease pin(const Byte* target,uint64_t* ticket=nullptr) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (ticket) *ticket=it==entries_.end()?0:it->second.ticket;
        return it==entries_.end()?nullptr:it->second.lists;
    }
    bool current(const Byte* target,uint64_t ticket) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        return it!=entries_.end() && it->second.ticket==ticket && it->second.lists;
    }
    void retire(const Byte* target) {
        std::lock_guard lock(mutex_);
        entries_.erase(target);
    }
    void close() {
        decltype(entries_) old;
        std::lock_guard lock(mutex_);
        closed_=true;
        old.swap(entries_);
    }
};
}
