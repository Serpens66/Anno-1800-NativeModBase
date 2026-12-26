#pragma once
#include "item_allocation_xml.h"
#include <mutex>
#include <unordered_map>

namespace nmb::item_allocation {
// One instance per property family and asset pass. Callers hold the
// native property owners alive for the duration of the original calls.
template<class Family>
class Catalog {
public:
    using Lease=std::shared_ptr<const Family>;
private:
    struct Entry { uint64_t generation; Lease rows; };
    const std::shared_ptr<const Names> names_;
    std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t generation_{};
    bool closed_{};

    Lease find(const Byte* property,uint64_t limit) const {
        auto it=entries_.find(property);
        if (closed_ || it==entries_.end() || it->second.generation>limit) return {};
        return it->second.rows;
    }
public:
    explicit Catalog(std::shared_ptr<const Names> names):names_(std::move(names)) {}
    Lease lookup(const Byte* property) {
        std::lock_guard lock(mutex_);
        return find(property,generation_);
    }
    bool retire(const Byte* property) {
        std::lock_guard lock(mutex_);
        return entries_.erase(property)!=0;
    }
    void close() {
        std::lock_guard lock(mutex_);
        closed_=true;
        entries_.clear();
    }

    // Never hold the catalog lock across native XML, reset or lookup.
    // The game's return value must survive a failed companion allocation.
    template<class Invoke>
    Byte read(Byte* property,Byte* reader,Invoke original,bool* retained=nullptr) {
        if (retained) *retained=false;
        uint64_t ticket{};
        try {
            std::lock_guard lock(mutex_);
            if (!closed_ && property && names_) {
                ticket=++generation_;
                entries_.insert_or_assign(property,Entry{ticket,{}});
            }
        } catch (const std::bad_alloc&) {
            // Insertion can allocate only for a previously absent key.
            // A retrying reader may already own it by the time we catch.
            ticket=0;
        }
        if (!ticket) return original(property,reader);
        typename Family::Read frame(property);
        Byte result=original(property,reader);
        if (!result) return result;
        try {
            auto source=frame.inherited();
            Lease parent;
            if (source) {
                std::lock_guard lock(mutex_);
                parent=find(source,ticket);
                if (!parent) return result;
            }
            Lease rows=frame.afterRead(true,names_,reader,parent.get());
            if (!rows) return result;
            std::lock_guard lock(mutex_);
            auto it=entries_.find(property);
            if (!closed_ && it!=entries_.end() && it->second.generation==ticket &&
                (!source || find(source,ticket)==parent)) {
                it->second={++generation_,std::move(rows)};
                if (retained) *retained=true;
            }
        } catch (const std::bad_alloc&) {
            // The empty entry already invalidated any prior read.
        }
        return result;
    }

    template<class Invoke>
    Byte* clone(Byte* source,Byte* owner,Invoke original,bool* retained=nullptr) {
        if (retained) *retained=false;
        Lease before;
        uint64_t start;
        {
            std::lock_guard lock(mutex_);
            start=generation_;
            before=find(source,start);
        }
        auto target=original(source,owner);
        if (!target || target==source) return target;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(target);
        if (it!=entries_.end()) {
            if (it->second.generation>start) return target;
            entries_.erase(it);
        }
        if (before && find(source,generation_)==before) {
            try {
                Lease copied=before->copyTo(source,target,owner);
                if (copied) {
                    const bool added=entries_.emplace(target,Entry{++generation_,std::move(copied)}).second;
                    if (retained) *retained=added;
                }
            } catch (const std::bad_alloc&) {
                // Leave the native clone intact and unmapped.
            }
        }
        return target;
    }
};
}
