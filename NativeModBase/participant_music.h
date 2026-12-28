#pragma once
#include "participant_profiles.h"
#include "region_pool_xml.h"
#include <mutex>
#include <unordered_map>

namespace nmb::participant {
// Private companion for the nested ThirdPartyStateMapping. The caller
// supplies the matching parent or a snapshot of the native row default.
class MusicRows {
    std::array<uint32_t,candidates.count> choices_{};
public:
    uint32_t choice(uint16_t id) const noexcept {
        const auto index=id-candidates.firstOrdinal;
        return index<choices_.size()?choices_[index]:0;
    }

    // The manager inserts only nonzero choices. Iterate a snapshot so
    // callbacks cannot mix configurations during one map rebuild.
    template<class Insert>
    bool appendCandidates(Insert insert) const {
        for (size_t i=0;i<choices_.size();++i)
            if (choices_[i] && !insert(static_cast<uint16_t>(candidates.firstOrdinal+i))) return false;
        return true;
    }

    // Start at MusicSoundConfig. The native reader copies the resolved
    // parent or the complete ThirdPartyMusic default before entering XML.
    // Even an omitted group must replace stale choices on a second pass.
    bool readConfig(unsigned char* image,unsigned char* reader,const MusicRows& inherited) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        region::PoolCursor cursor(reader);
        auto next=inherited;
        if (enter(reader,"ThirdPartyMusic",0)) {
            if (!next.read(image,reader,&inherited,0) || !Xml::leave(reader)) return false;
        }
        if (!cursor.restored()) return false;
        *this=next;
        return true;
    }

    bool read(unsigned char* image,unsigned char* reader,const MusicRows* parent,uint32_t fallback) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        auto number=reinterpret_cast<decltype(Xml::number)>(image+0x90840);
        region::PoolCursor cursor(reader);
        // Missing group leaves the result of the outer reset unchanged.
        if (!enter(reader,"ThirdPartyStateMapping",0)) return cursor.restored();
        auto next=choices_;
        for (size_t i=0;i<next.size();++i) {
            next[i]=parent?parent->choices_[i]:fallback;
            char name[16]{};
            if (!candidates.name(i,name)) return false;
            if (enter(reader,name,0)) {
                number(reader,"ThirdParty_StateChoice",&next[i]);
                if (!Xml::leave(reader)) return false;
            }
        }
        if (!Xml::leave(reader) || !cursor.restored()) return false;
        choices_=next;
        return true;
    }
};

// One directory per XML generation. Invalidate destinations before native
// mutation and remove entries before destruction or reuse. A pending read
// may only publish if both its destination and source are still current.
class MusicCatalog {
    struct Entry {
        MusicRows rows;
        uint64_t revision;
        bool ready;
    };
    mutable std::mutex mutex_;
    std::unordered_map<const void*,Entry> entries_;
    uint64_t revision_{};

public:
    void erase(const void* property) {
        std::lock_guard lock(mutex_);
        entries_.erase(property);
    }

    bool snapshot(const void* property,MusicRows& result) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (it==entries_.end() || !it->second.ready) return false;
        result=it->second.rows;
        return true;
    }

    // Null source denotes the captured native default. A missing record
    // for a real parent is not equivalent to an empty default.
    template<class Read>
    bool capture(const void* property,const void* source,const MusicRows& defaults,Read read) {
        if (!property) return false;
        MusicRows prior=defaults;
        uint64_t ticket,origin{};
        {
            std::lock_guard lock(mutex_);
            entries_.erase(property);
            if (source) {
                auto from=entries_.find(source);
                if (from==entries_.end() || !from->second.ready) return false;
                prior=from->second.rows;
                origin=from->second.revision;
            }
            ticket=++revision_;
            try { entries_.emplace(property,Entry{{},ticket,false}); }
            catch (const std::bad_alloc&) { return false; }
        }
        // Native XML helpers can reenter. Never hold the lock across them.
        MusicRows next=prior;
        bool ok;
        try { ok=read(next,prior); }
        catch (...) {
            std::lock_guard lock(mutex_);
            auto to=entries_.find(property);
            if (to!=entries_.end() && to->second.revision==ticket) entries_.erase(to);
            throw;
        }
        std::lock_guard lock(mutex_);
        auto to=entries_.find(property);
        if (to==entries_.end() || to->second.revision!=ticket) return false;
        if (source) {
            auto from=entries_.find(source);
            ok=ok && from!=entries_.end() && from->second.revision==origin;
        }
        if (!ok) {
            entries_.erase(to);
            return false;
        }
        to->second.rows=next;
        to->second.ready=true;
        return true;
    }

    // The outer reader resets the property and resolves its parent again.
    // Preserve its own success flag even when the companion cannot publish.
    struct ReadResult { bool native{},published{}; };
    template<class Resolve,class Read>
    ReadResult readConfig(unsigned char* image,unsigned char* property,unsigned char* reader,
                          const MusicRows* defaults,Resolve resolve,Read original) {
        const auto source=resolve(property);
        ReadResult result;
        if (!source && !defaults) {
            erase(property);
            result.native=original(property,reader);
            return result;
        }
        bool called=false;
        result.published=capture(property,source,defaults?*defaults:MusicRows{},
            [&](MusicRows& next,const MusicRows& prior){
                called=true;
                if (!reader || !reader[0x91]) {
                    result.native=original(property,reader);
                    return false;
                }
                // Observe the native cursor without unwinding its stack.
                auto at=[reader](size_t offset){
                    uintptr_t value;
                    memcpy(&value,reader+offset,sizeof value);
                    return value;
                };
                const auto node=at(0x20),depth=at(16)-at(8);
                result.native=original(property,reader);
                return result.native && node==at(0x20) && depth==at(16)-at(8) &&
                       resolve(property)==source && next.readConfig(image,reader,prior) &&
                       resolve(property)==source;
            });
        if (!called) result.native=original(property,reader);
        return result;
    }

    // Call the original assignment once even when the source has no
    // companion or allocation fails. Cover the native call with the ticket.
    template<class Assign>
    bool copy(const void* property,const void* source,Assign assign) {
        if (!property || !source) return false;
        if (property==source) {
            assign();
            MusicRows current;
            return snapshot(property,current);
        }
        bool called=false;
        bool ok=capture(property,source,{},[&](MusicRows&,const MusicRows&){
            called=true;
            assign();
            return true;
        });
        if (!called) assign();
        return ok;
    }
};
}
