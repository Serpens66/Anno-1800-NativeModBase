#pragma once
#include "region_reward_pool.h"
#ifdef NMB_ENUM_CANDIDATES_TRIAL
#include "participant_music.h"
#endif
#ifdef NMB_ENUM_REGION_TRIAL
#include "region_generation.h"
#include "region_street_rows.h"
#include "region_ornament_catalog.h"
#include "region_priority_xml.h"
#include "region_defense_xml.h"
#include "region_supplement.h"
#include "region_pool_selection.h"
#include "region_workforce_xml.h"
#include "region_festival_xml.h"
#include "region_happiness_xml.h"
#include "region_harbor_rows.h"
#include "region_overlay_rows.h"
#include "region_filter_xml.h"
#include "region_guid_lists.h"
#include "region_general_incident.h"
#include "region_menu_xml.h"
#include "region_sessions.h"
#endif
#include <mutex>
#include <unordered_map>

namespace nmb::region {
// One builder per cache pass. The native caller owns the source and
// destination until the corresponding read or clone returns.
class RewardCatalog final {
    using Byte=unsigned char;
    using Rows=std::shared_ptr<const RegionalRewards>;
#ifdef NMB_ENUM_REGION_TRIAL
    using Roads=std::shared_ptr<const children::StreetRows>;
#endif
    struct Entry {
        uint64_t ticket;
        Rows rows;
#ifdef NMB_ENUM_REGION_TRIAL
        std::shared_ptr<const generation::Columns> map{};
        Roads streets{};
#endif
    };
#ifdef NMB_ENUM_REGION_TRIAL
    std::array<generation::Columns::Defaults,2> defaults_{};
    std::array<uint64_t,2> defaultRevision_{};
#endif
    Byte* const image_;
    const bool steam_;
    const RegionTable names_;
    const bool fixedRegions_=names_.isFixed();
    std::mutex mutex_;
    std::unordered_map<const Byte*,Entry> entries_;
    uint64_t next_{};
    bool closed_{};
    size_t pending_{};
    struct Pending {
        RewardCatalog& builder;
        ~Pending() {
            std::lock_guard lock(builder.mutex_);
            --builder.pending_;
        }
    };

    Rows find(const Byte* property) const {
        auto it=entries_.find(property);
        return it==entries_.end()?nullptr:it->second.rows;
    }

public:
#ifdef NMB_ENUM_REGION_TRIAL
    children::OrnamentCatalog ornaments;
    priorities::Catalog priorities;
    defense::Catalog defenses;
    supplement::Catalog supplements;
    SpecialistCatalog specialists;
    workforce::Catalog workforce;
    festivals::Catalog festivals;
    happiness::Catalog happiness;
    harbor::Catalog harborProps;
    overlay::Catalog overlay;
    filters::Catalog<false> itemFilters,articles,states,setBuffs,transferShips,craftFilters;
    lists::Catalog craftItems,commuters;
    filters::Colors colors;
    filters::Catalog<true> kontorFilters;
    filters::Catalog<false,4> tradeFilters;
    incidents::Catalog incidents;
    general::Catalog general;
#ifdef NMB_ENUM_CANDIDATES_TRIAL
    participant::MusicCatalog music;
#endif
    menu::Catalog<false> wheel;
    menu::Catalog<true> bar;
#endif
    RewardCatalog(Byte* image,bool steam,const RegionTable& names)
        :image_(image),steam_(steam),names_(names)
#ifdef NMB_ENUM_REGION_TRIAL
        ,ornaments(image,steam,names),priorities(image,steam,names_),defenses(image,steam,names_),supplements(image,steam,names_),
         specialists(image,steam,names_),workforce(image,steam,names_),festivals(image,steam,names_),
         happiness(image,steam,names_),harborProps(image,steam,names_),overlay(image,steam,names_),
         itemFilters(image,steam,names_),
         articles(image,steam,names_,anno1800::game::RegionIslandSettledNewsTracker::regionSettledArticles.offset,
                  "RegionSettledArticles","Article",steam?0x642ac24:0x64259f4),
         states(image,steam,names_,anno1800::game::RegionMetaSoundConfig::stRegionConfig.offset,
                "STRegionConfig","State",steam?0x642b00c:0x6425ddc),
         setBuffs(image,steam,names_,anno1800::game::RegionItemSocketSet::regionSetBuff.offset,
                  "RegionSetBuff","SetBuff",steam?0x642adb4:0x6425b84),
         transferShips(image,steam,names_,anno1800::game::RegionWorkforceTransferFeature::transferShipForRegion.offset,
                       "TransferShipForRegion","WorkforceTransferShip",steam?0x6424d3c:0x641fb0c),
         craftFilters(image,steam,names_,anno1800::game::RegionCraftingPopup::itemFilterPerRegion.offset,
                      "ItemFilterPerRegion","CraftingItemFilter",steam?0x642746c:0x642223c),
         craftItems(image,steam,names_,anno1800::game::RegionItemCrafter::craftableItemsInRegion.offset,
                    "CraftableItemsInRegion",steam?0x642aca0:0x6425a70,0x2296d30),
         commuters(image,steam,names_,anno1800::game::RegionCommuterHarbourScene::workforceToRegion.offset,
                   "WorkforceToRegion",steam?0x642c478:0x6427248,0x22fff20),
         colors(image,steam,names_),
         kontorFilters(image,steam,names_),tradeFilters(image,steam,names_),
         incidents(image,steam,names_),general(image,steam,names_),
         wheel(image,steam,names_),bar(image,steam,names_)
#endif
    {}

    bool fixedRegions() const noexcept { return fixedRegions_; }
    const RegionTable& regions() const noexcept { return names_; }

    // Decode after the original property reader. Resolve the parent
    // through the game, including its second-level fallback.
    bool decode(const Byte* property,Byte* reader) {
        if (!image_ || !property) return false;
        uint64_t ticket;
        {
            std::lock_guard lock(mutex_);
            if (closed_) return false;
            ticket=++next_;
            entries_.insert_or_assign(property,Entry{ticket,{}});
            // Retirement or a nested read can remove this placeholder
            // before the native XML call returns.
            ++pending_;
        }
        Pending pending{*this};
        auto resolve=reinterpret_cast<const Byte*(*)(const Byte*)>(image_+(steam_?0x2368a20:0x2365070));
        auto source=resolve(property);
        Rows inherited;
        if (source) {
            std::lock_guard lock(mutex_);
            inherited=find(source);
            if (!inherited) return false;
        }
        // Neither the resolver nor XML traversal runs under a host lock.
        Rows rows=RegionalRewards::decode(image_,steam_,reader,names_,property,inherited.get());
        if (!rows) return false;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (closed_ || it==entries_.end() || it->second.ticket!=ticket ||
            (source && find(source)!=inherited)) return false;
        it->second.rows=std::move(rows);
        return true;
    }

#ifdef NMB_ENUM_REGION_TRIAL
    using Map=std::shared_ptr<const generation::Columns>;
    using Seed=generation::Columns::Seed;
    std::shared_ptr<const Seed> refresh(generation::Source source,const Byte* matrix,Byte* xml) {
        auto seed=std::make_shared<Seed>();
        auto rows=generation::Columns::defaults(source,names_,xml,image_,steam_,seed->common);
        if (!rows) return {};
        seed->image=image_;
        seed->matrix=matrix;
        memcpy(seed->stock.data(),matrix,sizeof seed->stock);
        seed->names=names_;
        seed->rows=*rows;
        auto index=static_cast<size_t>(source);
        std::lock_guard lock(mutex_);
        if (closed_) return {};
        defaults_[index]=*rows;
        ++defaultRevision_[index];
        return seed;
    }
    void withdrawDefaults(generation::Source source) {
        auto index=static_cast<size_t>(source);
        std::lock_guard lock(mutex_);
        defaults_[index]={};
        ++defaultRevision_[index];
    }
    void restoreDefaults(const std::array<std::shared_ptr<const Seed>,2>& saved) noexcept {
        // Called only during construction, before the first worker.
        for (size_t i=0;i<saved.size();++i)
            if (saved[i]) saved[i]->restore(image_,names_,defaults_[i]);
    }
private:
    Roads findRoads(const Byte* property) const {
        auto it=entries_.find(property);
        return it==entries_.end()?nullptr:it->second.streets;
    }
    Map findMap(const Byte* property) const {
        auto it=entries_.find(property);
        return it==entries_.end()?nullptr:it->second.map;
    }
public:
    template<class Current>
    bool decodeMap(const std::shared_ptr<RewardCatalog>& pass,children::StreetSource,
                   const Byte* property,const Byte* parent,Byte* reader,Current current) {
        if (pass.get()!=this || !property || property==parent || current()!=&names_) return false;
        Roads inherited;
        uint64_t serial;
        {
            std::lock_guard lock(mutex_);
            if (closed_ || (parent && !(inherited=findRoads(parent)))) return false;
            serial=++next_;
            entries_.insert_or_assign(property,Entry{serial,{}});
            ++pending_;
        }
        Pending pending{*this};
        auto value=std::make_shared<children::StreetRows>();
        if (!value->decode(image_,steam_,reader,names_,inherited.get()) || current()!=&names_) return false;
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (closed_ || it==entries_.end() || it->second.ticket!=serial ||
            (parent && findRoads(parent)!=inherited)) return false;
        it->second.streets=std::move(value);
        return true;
    }
    template<class Current>
    bool decodeMap(const std::shared_ptr<RewardCatalog>& pass,generation::Source kind,
                   const Byte* property,const Byte* parent,Byte* reader,Current current) {
        if (pass.get()!=this || !image_ || !property || current()!=&names_) return false;
        uint64_t serial;
        {
            std::lock_guard lock(mutex_);
            if (closed_) return false;
            serial=++next_;
            entries_.insert_or_assign(property,Entry{serial,{}});
            ++pending_;
        }
        Pending pending{*this};
        Map inherited;
        if (parent) {
            std::lock_guard lock(mutex_);
            inherited=findMap(parent);
            if (!inherited || !inherited->matches({kind,parent,&names_})) return false;
        }
        generation::Columns defaults(kind,pass);
        auto index=static_cast<size_t>(kind);
        uint64_t revision{};
        if (!parent) {
            generation::Columns::Defaults seed;
            {
                std::lock_guard lock(mutex_);
                revision=defaultRevision_[index];
                seed=defaults_[index];
            }
            defaults.initialize(seed,image_,steam_);
        }
        auto value=(inherited?*inherited:defaults).read(property,parent,reader,image_,steam_,current);
        if (!value) return false;
        auto rows=std::make_shared<const generation::Columns>(std::move(*value));
        std::lock_guard lock(mutex_);
        auto it=entries_.find(property);
        if (closed_ || it==entries_.end() || it->second.ticket!=serial ||
            (parent?findMap(parent)!=inherited:revision!=defaultRevision_[index])) return false;
        it->second.map=std::move(rows);
        return true;
    }
#endif

    template<class Invoke>
    Byte* clone(Byte* source,void* owner,Invoke original) {
        Rows before;
#ifdef NMB_ENUM_REGION_TRIAL
        Map beforeMap;
        Roads roads;
#endif
        {
            std::lock_guard lock(mutex_);
            before=find(source);
#ifdef NMB_ENUM_REGION_TRIAL
            beforeMap=findMap(source);
            roads=findRoads(source);
#endif
            ++pending_;
        }
        Pending pending{*this};
        Byte* result=original(source,owner);
        if (!result || result==source) return result;
        std::lock_guard lock(mutex_);
        if (closed_) return result;
        // An address recycled by the game cannot retain a previous mapping.
        entries_.erase(result);
        try {
            auto& entry=entries_.emplace(result,Entry{++next_,{}}).first->second;
            if (before && find(source)==before) entry.rows=before->copyTo(source,result,owner);
#ifdef NMB_ENUM_REGION_TRIAL
            if (roads && findRoads(source)==roads && children::read<void*>(result,8)==owner &&
                !memcmp(source,result,sizeof(void*))) entry.streets=roads;
            if (beforeMap && findMap(source)==beforeMap) entry.map=beforeMap->copyTo(source,result,owner);
#endif
        } catch (const std::bad_alloc&) {
            // The game still owns its clone. Never publish a partial pass.
            closed_=true;
        }
        return result;
    }

    bool populated(const Byte* property) {
        std::lock_guard lock(mutex_);
#ifdef NMB_ENUM_REGION_TRIAL
        if (!closed_ && (findMap(property) || findRoads(property))) return true;
#endif
        return !closed_ && bool(find(property));
    }

    void retire(const Byte* property) {
        std::lock_guard lock(mutex_);
        entries_.erase(property);
    }

    class Snapshot {
        friend class RewardCatalog;
        std::unordered_map<const Byte*,RegionalRewards::Walk> rows_;
#ifdef NMB_ENUM_REGION_TRIAL
        std::unordered_map<const void*,Map> maps_;
        std::unordered_map<const void*,Roads> streets_;
    public:
        Roads streets(const void* property) const noexcept {
            auto it=streets_.find(property);
            return it==streets_.end()?nullptr:it->second;
        }
        Map columns(const void* property) const noexcept {
            auto it=maps_.find(property);
            return it==maps_.end()?nullptr:it->second;
        }
#endif
    public:
        const Byte* walk(const Byte* property,RegionalRewards::Walk& scratch,uint32_t mask) const noexcept {
            auto it=rows_.find(property);
            return it==rows_.end()?nullptr:it->second.enumerate(property,scratch,mask);
        }
        const Byte* lookup(const Byte* property) const noexcept {
            auto it=rows_.find(property);
            return it==rows_.end()?nullptr:it->second.project(property);
        }
    };
    using Lease=std::shared_ptr<const Snapshot>;
    Lease finish() {
        std::lock_guard lock(mutex_);
        if (closed_ || pending_) return {};
        auto result=std::make_shared<Snapshot>();
        for (auto& [property,entry]:entries_) {
#ifdef NMB_ENUM_REGION_TRIAL
            if (entry.streets) {
                result->streets_.emplace(property,entry.streets);
                continue;
            }
            if (entry.map) {
                result->maps_.emplace(property,entry.map);
                continue;
            }
#endif
            if (!entry.rows) return {};
            result->rows_.try_emplace(property,*entry.rows);
        }
        closed_=true;
        entries_.clear();
        return result;
    }

    // One lease covers the complete native call, including recursive
    // validation. A snapshot never dereferences a stored property.
    // Only the fallback copies cells from the current native getter.
    class Scope final {
        inline static thread_local Scope* top_{};
        Scope* prior_;
        Lease rows_;
        bool missed_{};
        Byte* request_{};
        bool pendingIndex_{};
    public:
        using Resolver=void(*)(Byte*,uint32_t,Byte,Byte,Byte,Byte,Byte,Byte);
        // F6941E/F6CDBE recurses with the same output vector. A nested
        // independent request gets its own lease and its own fallback.
        static bool inherits(bool fromSelf,const Byte* output) noexcept {
            return fromSelf && top_ && output && top_->request_==output;
        }
        static bool resolve(Lease rows,bool fromSelf,Resolver original,Byte* output,uint32_t guid,
                            Byte a,Byte b,Byte c,Byte d,Byte e,Byte f) {
            auto parent=top_;
            const bool recursive=inherits(fromSelf,output);
            bool missed;
            DWORD error;
            {
                Scope frame(recursive?parent->rows_:std::move(rows));
                frame.request_=output;
                original(output,guid,a,b,c,d,e,f);
                error=GetLastError();
                missed=frame.missed_;
                if (recursive && missed) parent->missed_=true;
            }
            // Either lease can be the last reference after a nested reload.
            rows.reset();
            SetLastError(error);
            return !missed;
        }
        // Only the two audited call sites may use these views. A native
        // eight-cell property must never receive the synthetic index 32.
        static bool resolving() noexcept {return top_ && top_->request_;}
        static const Byte* pool(const Byte* property) noexcept {
            if (!top_ || !top_->request_) return nullptr;
            auto view=select(property);
            top_->pendingIndex_=view!=nullptr;
            return view;
        }
        static const Byte* region(const Byte* property) noexcept {
            if (!top_ || !top_->request_) return nullptr;
            if (!top_->pendingIndex_) {
                top_->missed_=true;
                return nullptr;
            }
            top_->pendingIndex_=false;
            return RegionalRewards::selectionRegion(property);
        }
        explicit Scope(Lease rows):prior_(top_),rows_(std::move(rows)) {top_=this;}
        Scope(const Scope&)=delete;
        ~Scope(){top_=prior_;}
        bool valid() const noexcept {return rows_ && !missed_;}
        static const Byte* project(const Byte* property) noexcept {
            auto scope=top_;
            if (!scope || !property) return nullptr;
            auto view=scope->rows_?scope->rows_->lookup(property):nullptr;
            if (!view) scope->missed_=true;
            return view;
        }
        // One frame per resolver call, including recursion. Only use
        // alongside selectionRegion at the paired region getter.
        static const Byte* select(const Byte* property) noexcept {
            auto view=project(property);
            if (view || !top_ || !property) return view;
            return top_->fallback_.stock(property);
        }
    private:
        RegionalRewards::Walk fallback_;
    };
};
}
