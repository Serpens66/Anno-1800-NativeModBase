#pragma once
#include "participant_profiles.h"
#include "region_pool_xml.h"
#include <mutex>
#include <unordered_map>

namespace nmb::participant {
// Both tables hold one DWORD per participant. Keep separate types so
// their defaults and property lifetimes cannot be mixed.
template<bool Character>
class ParticipantDwords {
    std::array<uint32_t,candidates.count> choices_{};
public:
    static ParticipantDwords uniform(uint32_t value) noexcept {
        ParticipantDwords result;
        result.choices_.fill(value);
        return result;
    }

    uint32_t choice(uint16_t id) const noexcept {
        const auto index=id-candidates.firstOrdinal;
        return index<choices_.size()?choices_[index]:0;
    }

    uint32_t candidateBits() const noexcept {
        static_assert(candidates.firstOrdinal==170 && candidates.count<=32);
        uint32_t bits{};
        for(size_t i=0;i<choices_.size();++i)
            if(choices_[i])bits|=uint32_t{1}<<i;
        return bits;
    }

    // The manager inserts only nonzero choices. Iterate a snapshot so
    // callbacks cannot mix configurations during one map rebuild.
    template<class Insert>
    bool appendCandidates(Insert insert) const {
        for (size_t i=0;i<choices_.size();++i)
            if (choices_[i] && !insert(static_cast<uint16_t>(candidates.firstOrdinal+i))) return false;
        return true;
    }

    // CharacterInteractionConfig reads the group directly. MusicSoundConfig
    // first enters ThirdPartyMusic. Both start from resolved defaults.
    // Even an omitted group must replace stale choices on a second pass.
    bool readConfig(unsigned char* image,unsigned char* reader,const ParticipantDwords& inherited) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        region::PoolCursor cursor(reader);
        auto next=inherited;
        if constexpr (Character) {
            if (!next.read(image,reader,&inherited,0)) return false;
        } else if (enter(reader,"ThirdPartyMusic",0)) {
            if (!next.read(image,reader,&inherited,0) || !Xml::leave(reader)) return false;
        }
        if (!cursor.restored()) return false;
        *this=next;
        return true;
    }

    bool read(unsigned char* image,unsigned char* reader,const ParticipantDwords* parent,uint32_t fallback) {
        if (!image || !reader || !reader[0x91]) return false;
        using Xml=region::replacements::XmlColumns;
        auto enter=reinterpret_cast<decltype(Xml::enter)>(image+0x8c250);
        auto number=reinterpret_cast<decltype(Xml::number)>(image+0x90840);
        region::PoolCursor cursor(reader);
        // Missing group leaves the result of the outer reset unchanged.
        if (!enter(reader,Character?"MapParticipantArchetypeToPopulationLevel":"ThirdPartyStateMapping",0)) return cursor.restored();
        auto next=choices_;
        for (size_t i=0;i<next.size();++i) {
            next[i]=parent?parent->choices_[i]:fallback;
            char name[16]{};
            if (!candidates.name(i,name)) return false;
            if (enter(reader,name,0)) {
                number(reader,Character?"PopulationLevel":"ThirdParty_StateChoice",&next[i]);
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
template<class Rows>
class ParticipantCatalog {
    struct Entry {
        Rows rows;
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

    bool snapshot(const void* property,Rows& result) const {
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (it==entries_.end() || !it->second.ready) return false;
        result=it->second.rows;
        return true;
    }

    // Null source denotes the captured native default. A missing record
    // for a real parent is not equivalent to an empty default.
    template<class Read>
    bool capture(const void* property,const void* source,const Rows& defaults,Read read) {
        if (!property) return false;
        Rows prior=defaults;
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
        Rows next=prior;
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
    struct StableDefaults { bool operator()() const noexcept {return true;} };
    template<class Resolve,class Read,class Validate=StableDefaults>
    ReadResult readConfig(unsigned char* image,unsigned char* property,unsigned char* reader,
                          const Rows* defaults,Resolve resolve,Read original,Validate current={}) {
        const auto source=resolve(property);
        ReadResult result;
        if (!source && !defaults) {
            erase(property);
            result.native=original(property,reader);
            return result;
        }
        bool called=false;
        result.published=capture(property,source,defaults?*defaults:Rows{},
            [&](Rows& next,const Rows& prior){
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
                       resolve(property)==source && (source || current());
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
            Rows current;
            return snapshot(property,current);
        }
        bool called=false;
        bool ok=capture(property,source,{},[&](Rows&,const Rows&){
            called=true;
            assign();
            return true;
        });
        if (!called) assign();
        return ok;
    }
};

using MusicRows=ParticipantDwords<false>;
using CharacterRows=ParticipantDwords<true>;
// The static container survives warm XML passes. Accept its extra rows
// only while the same image, fallback and native choices are still present.
class MusicDefaults {
    using Byte=unsigned char;
    const Byte* slot_{};
    uint32_t fallback_{};
    std::array<uint32_t,169> stock_{};
    MusicRows rows_;
    static const Byte* slot(const Byte* image,bool steam) noexcept {
        return image+(steam?0x642bd50:0x6426b20);
    }
public:
    bool matches(const Byte* image,bool steam) const noexcept {
        return image && slot_==slot(image,steam) &&
               !memcmp(&fallback_,slot_,sizeof fallback_) &&
               !memcmp(stock_.data(),slot_+0x10,sizeof stock_);
    }
    const MusicRows* get(const Byte* image,bool steam) const noexcept {
        return matches(image,steam)?&rows_:nullptr;
    }
    // Called at the nested defaults reader, after native initialization
    // and before the caller leaves ThirdPartyMusic.
    bool capture(Byte* image,bool steam,const Byte* target,Byte* reader) {
        slot_=nullptr;
        if(!image || !reader || !reader[0x91])return false;
        auto native=slot(image,steam);
        if(target!=native+0x10)return false;
        memcpy(&fallback_,native,sizeof fallback_);
        memcpy(stock_.data(),target,sizeof stock_);
        rows_=MusicRows::uniform(fallback_);
        if(!rows_.read(image,reader,nullptr,fallback_))return false;
        slot_=native;
        if(matches(image,steam))return true;
        slot_=nullptr;
        return false;
    }
};

using MusicCatalog=ParticipantCatalog<MusicRows>;
using CharacterCatalog=ParticipantCatalog<CharacterRows>;
}
