#pragma once
#include "enum_cache_scheduler.h"
#include "region_child_bindings.h"
#include "region_ai_callers.h"
#include "region_child_graph.h"
#include "region_child_selection.h"
#include "region_requests.h"
#include "region_replacement_config.h"

namespace nmb::enum_sources::ai {
namespace c=region::children;
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Ticket=scheduler::Ticket;
inline void (*reset)(Byte*){};

// Trial only. A pointer is usable only during the caller's serialized
// owner operation. An unqualified WORD of 8 can still mean a miss.
struct Owner {
    Ticket ticket;
    c::Source source;
    c::Bindings bindings;
    c::Group group;
    bool available{true}; // Protected by mutex, like the owner map.
    Owner(Ticket t,c::Source s,c::Bindings b)
        :ticket(std::move(t)),source(s),bindings(std::move(b)),
         group(scheduler::base,scheduler::steam?c::steam:c::ubisoft) {}
};
inline std::mutex mutex;
inline std::unordered_map<Byte*,std::shared_ptr<Owner>> owners;
inline std::atomic<uint64_t> serial{};
inline Ticket pin(Byte* manager) {
    auto worker=scheduler::propertyOwner();
    auto ticket=worker?worker->lookupTicket():Ticket{};
    return ticket && manager && worker->pin(ticket,scheduler::sample(manager))?ticket:Ticket{};
}
inline Byte* manager() {
    return scheduler::field<Byte*>(scheduler::base,(scheduler::steam?c::steam:c::ubisoft).manager);
}
inline std::shared_ptr<Owner> findOwner(Byte* parent,bool configuring=false) {
    std::lock_guard lock(mutex);
    auto it=owners.find(parent);
    return it==owners.end() || (!configuring && !it->second->available)?nullptr:it->second;
}

// The original loop has already processed its eight slots. Keep the
// extra rows separate from parent+48, the start of the building map.
inline void configureChildren(Byte* parent) {
    auto owner=findOwner(parent,true);
    if (!owner) return;
    // The setup pass can leave partially written children. Keep the
    // allocation for reset or retry, but hide it from all runtime queries.
    {
        std::lock_guard lock(mutex);
        owner->available=false;
    }
    if (pin(manager())!=owner->ticket) return;
    auto config=c::read<Byte*>(parent,anno1800::game::RegionConstructionRuntime::config.offset);
    if (!config) return;
    using Config=anno1800::game::RegionConstructionAI;
    const auto first=c::read<uintptr_t>(config,Config::limitsBegin.offset);
    const auto end=c::read<uintptr_t>(config,Config::limitsEnd.offset);
    if ((!first && end) || first%alignof(c::Limit) || end<first || (end-first)%sizeof(c::Limit)) return;
    std::span<const c::Limit> limits{reinterpret_cast<const c::Limit*>(first),(end-first)/sizeof(c::Limit)};
    c::BuildingSelection selection(scheduler::base,scheduler::steam);
    c::Ornaments ornaments(scheduler::base,scheduler::steam);
    c::ProductionGraph graph(scheduler::base,scheduler::steam);
    auto insert=c::insertion(scheduler::base,scheduler::steam);
    namespace sessions=region::sessions;
    sessions::Sessions registry(scheduler::base,scheduler::steam?sessions::steamLayout:sessions::ubisoftLayout);
    auto property=registry.balancing();
    auto worker=scheduler::propertyOwner();
    auto snapshot=worker?worker->pin(owner->ticket,scheduler::sample(manager())):nullptr;
    if (!snapshot) return;
    auto rows=snapshot->streets(property);
    if (property && !rows) return;
    for (auto id:owner->bindings.identities()) {
        if (!registry.matchesRegion(id.guid,id.ordinal) || findOwner(parent,true)!=owner ||
            pin(manager())!=owner->ticket) return;
        auto prepare=[&](Byte* child) {
            if (!selection.initialize(owner->group,owner->source,id)) return false;
            c::streets(child,rows?rows->get(id.ordinal):nullptr,registry);
            return findOwner(parent,true)==owner && pin(manager())==owner->ticket;
        };
        if (!graph.build(owner->group,owner->source,id,prepare)) return;
        auto child=owner->group.get(owner->source,id);
        auto row=owner->ticket->ornaments.get(config+Config::ornaments.offset,id.ordinal);
        if (!row) ornaments.clear(child);
        else if (!ornaments.build(owner->group,owner->source,id,row->view())) return;
        if (!c::limits(child,limits,insert)) return;
    }
    if (pin(manager())!=owner->ticket) return;
    std::lock_guard lock(mutex);
    owner->available=true;
}
inline void (*afterChildren)(Byte*){};
__declspec(noinline) inline void Configure(Byte* parent) {
    region::RewardPass::NativeError error;
    if (_ReturnAddress()==scheduler::base+(scheduler::steam?0x18c6c44:0x18c3284))
        configureChildren(parent);
    SetLastError(error.value);
    afterChildren(parent);
    error.value=GetLastError();
}
inline Byte* lookup(const Byte* context) {
    if (!context) return nullptr;
    auto parent=c::read<Byte*>(context,anno1800::game::RegionConstructionContext::runtime.offset);
    auto row=findOwner(parent);
    if (!row || pin(manager())!=row->ticket) return nullptr;
    auto id=row->bindings.resolve(row->group,row->source,context);
    if (!id || pin(manager())!=row->ticket) return nullptr;
    std::lock_guard lock(mutex);
    auto it=owners.find(parent);
    return it!=owners.end() && it->second==row && row->available?row->group.get(row->source,*id):nullptr;
}

inline bool confirmed(const Ticket&,const Byte*,uint32_t,uint16_t);
// These callers do not have the adjacent owner-query sequence. Check
// each guarded source independently, including the resolver's missing 8.
inline Byte* otherChild(unsigned at,Byte* parent,uint16_t ordinal,const Byte* const* registers) {
    using namespace anno1800::game;
    auto steamProfile=scheduler::steam;
    auto code=steamProfile?0x39c0u:0;
    if (at==0x147cd33+code) {
        auto context=registers[raxContext];
        if (context && c::read<Byte*>(context,RegionConstructionContext::runtime.offset)==parent &&
            c::read<uint16_t>(context,RegionConstructionContext::cachedRegion.offset)==ordinal)
            return lookup(context);
        return nullptr;
    }
    auto owner=findOwner(parent);
    if (!owner || pin(manager())!=owner->ticket) return nullptr;
    namespace sessions=region::sessions;
    sessions::Sessions registry(scheduler::base,steamProfile?sessions::steamLayout:sessions::ubisoftLayout);
    c::Identity id{};
    if (at==0x18bb0fe+code) {
        using Job=RegionRequirementJob;
        auto job=registers[r14],data=registers[rdi];
        if (!job || !data) return nullptr;
        auto root=c::read<const Byte*>(job,Job::owner.offset);
        auto first=c::read<uintptr_t>(job,Job::first.offset);
        auto last=c::read<uintptr_t>(job,Job::last.offset);
        auto address=reinterpret_cast<uintptr_t>(data);
        if (!root || c::read<const Byte*>(root,RegionSessionOwner::requirementJob.offset)!=job ||
            c::read<const Byte*>(root,RegionSessionOwner::runtime.offset)!=parent ||
            !first || address<first || address>=last || last-address<sizeof(c::UnlockRequirement) ||
            (address-first)%sizeof(c::UnlockRequirement)) return nullptr;
        auto row=c::read<c::UnlockRequirement>(data,0);
        if (row.ordinal!=ordinal) return nullptr;
        auto requirement=owner->bindings.unlock(owner->group,owner->source,row);
        if (!requirement) return nullptr;
        id=requirement->region;
    } else if (at==0x1a3f8f6+code) {
        using Resolve=region::replacements::SessionOrdinal;
        auto active=reinterpret_cast<decltype(Resolve::manager)>(scheduler::base+(steamProfile?0xea2a0:0xe9320));
        auto regionId=reinterpret_cast<decltype(Resolve::regionGuid)>(scheduler::base+(steamProfile?0x894470:0x890b20));
        auto context=active();
        if (!context) return nullptr;
        id={regionId(context),ordinal};
        if (!registry.matchesRegion(id.guid,ordinal) || active()!=context) return nullptr;
    } else {
        uint32_t session{};
        if (at==0x18aaa69+code)
            session=static_cast<uint32_t>(reinterpret_cast<uintptr_t>(registers[rbx]));
        else if (at==(steamProfile?0xf7d2860u:0x6ea7260u) && registers[rsi])
            session=c::read<uint32_t>(registers[rsi],RegionConstructionProductRequest::sessionGuid.offset);
        else return nullptr;
        auto resolved=registry.resolve(session,[&](uint32_t guid,uint16_t value){
            id={guid,value};
            return value==ordinal;
        });
        if (resolved!=ordinal) return nullptr;
    }
    if (!confirmed(owner->ticket,owner->source.manager,id.guid,ordinal) || findOwner(parent)!=owner) return nullptr;
    return owner->group.get(owner->source,id);
}

extern "C" void AiChild();
inline Byte* (*stock)(Byte*,uint16_t){};
extern "C" Byte* SelectAiChild(Byte* parent,uint16_t ordinal,const Byte* pc,const Byte* const* registers) {
    if (ordinal>=8 && ordinal<32 && scheduler::propertyOwner()) {
        region::RewardPass::NativeError error;
        auto at=reinterpret_cast<uintptr_t>(pc)-reinterpret_cast<uintptr_t>(scheduler::base)-5;
        auto it=std::lower_bound(std::begin(pairs),std::end(pairs),at,
            [](auto site,auto target){return site.call(scheduler::steam)<target;});
        if (it!=std::end(pairs) && it->call(scheduler::steam)==at) {
            using C=anno1800::game::RegionConstructionContext;
            auto context=registers[it->context];
            if (context && c::read<Byte*>(context,C::runtime.offset)==parent &&
                c::read<uint16_t>(context,C::cachedRegion.offset)==ordinal)
                if (auto child=lookup(context)) return child;
        } else if (at<=UINT32_MAX) {
            if (auto child=otherChild(static_cast<unsigned>(at),parent,ordinal,registers)) return child;
        }
    }
    return stock(parent,ordinal);
}

__declspec(noinline) inline void Reset(Byte* parent) {
    auto site=_ReturnAddress();
    region::RewardPass::NativeError error;
    std::shared_ptr<Owner> row;
    {
        std::lock_guard lock(mutex);
        auto node=owners.extract(parent);
        if (node) row=std::move(node.mapped());
    }
    SetLastError(error.value);
    reset(parent);
    error.value=GetLastError();
    if (!scheduler::propertyOwner()) return;
    auto code=scheduler::base+(scheduler::steam?0x39c0:0);
    if (site==code+0x18c24b1) {
        // On registry replacement the manager address can repeat.
        // Destroy old storage but do not reset it through a new pass.
        if (row && pin(manager())==row->ticket) row->group.closing(row->source);
        return;
    }
    try {
        if (site==code+0x18c238c) {
            auto cache=manager();
            auto ticket=pin(cache);
            if (!ticket || !ticket->regions().count) return;
            c::Source source{parent,cache,++serial};
            auto bindings=c::Bindings::collect(scheduler::base,scheduler::steam,source,ticket->regions());
            if (!bindings || pin(cache)!=ticket) return;
            row=std::make_shared<Owner>(ticket,source,std::move(*bindings));
            // The original owner reset also resets each just-created
            // child once more after its constructor's own reset.
            if (!row->bindings.build(row->group,source) || !row->group.reset(source)) return;
        } else if (!row || pin(manager())!=row->ticket || !row->group.reset(row->source)) return;
        if (pin(manager())!=row->ticket) return;
        std::lock_guard lock(mutex);
        row->available=true;
        owners.try_emplace(parent,row);
    } catch (const std::bad_alloc&) {
        // The native reset has already completed. Drop incomplete extras.
    }
}

namespace pr=region::priorities;
inline bool confirmed(const Ticket& ticket,const Byte* cache,uint32_t guid,uint16_t ordinal) {
    if (ordinal>=8+ticket->regions().count || manager()!=cache ||
        c::eligible(cache,ordinal)!=true) return false;
    using Guid=uint32_t(*)(const Byte*,uint16_t);
    auto resolve=reinterpret_cast<Guid>(scheduler::base+(scheduler::steam?c::steam:c::ubisoft).guid);
    return resolve(cache,ordinal)==guid && pin(manager())==ticket;
}
inline pr::Sort sortOriginal{};
__declspec(noinline) inline void Sort(pr::Record* first,pr::Record* last,ptrdiff_t count,const void* config) {
    auto site=_ReturnAddress();
    auto pc=scheduler::base+(scheduler::steam?0x18ae574:0x18aabb4);
    // Recursive partitions and heap fallback stay inside the original.
    if (site==pc && config && count>1 && scheduler::propertyOwner()) {
        region::RewardPass::NativeError error;
        auto cache=manager();
        auto ticket=pin(cache);
        if (ticket) {
            auto field=static_cast<const Byte*>(config)+pr::Catalog::offset;
            if (auto table=ticket->priorities.get(field)) {
                namespace sessions=region::sessions;
                sessions::Sessions registry(scheduler::base,scheduler::steam?sessions::steamLayout:sessions::ubisoftLayout);
                auto confirm=[&](uint32_t guid,uint16_t ordinal) {
                    return confirmed(ticket,cache,guid,ordinal);
                };
                // The ticket already matched this exact config field and all eight stock values.
                pr::dispatch(*table,registry,confirm,sortOriginal,site,pc,config,
                             first,last,count,config);
                return;
            }
        }
    }
    sortOriginal(first,last,count,config);
}

inline pr::Table stockPriorities(const Byte* config) {
    int32_t values[8];
    memcpy(values,config+anno1800::game::RegionConstructionAI::regionPriorities.offset,sizeof values);
    return pr::Table(values);
}
using Selector=uint32_t*(*)(Byte*,uint32_t*,const uint32_t*);
inline Selector selectOriginal{};
inline uint32_t* Select(Byte* list,uint32_t* output,const uint32_t* mask) {
    if (!scheduler::propertyOwner()) return selectOriginal(list,output,mask);
    region::RewardPass::NativeError error;
    using namespace anno1800::game;
    if (!output) return nullptr;
    auto requested=mask?*mask:0u;
    *output=0;
    if (!list || !mask) return output;
    auto root=c::read<Byte*>(list,RegionSessionList::owner.offset);
    if (!root) return output;
    auto parent=c::read<Byte*>(root,RegionSessionOwner::runtime.offset);
    if (!parent) return output;
    auto config=c::read<Byte*>(parent,RegionConstructionRuntime::config.offset);
    auto owner=findOwner(parent);
    if (!config) return output;
    // The original checks even rejected candidates against 8. Never
    // hand an unconfirmed extra to it, even for a stock-only request.
    auto ticket=pin(manager());
    auto table=owner && ticket && owner->ticket==ticket?
        ticket->priorities.get(config+pr::Catalog::offset):std::nullopt;
    bool extended=table.has_value();
    if (!extended) table=stockPriorities(config);
    auto confirm=[&](uint32_t guid,uint16_t ordinal) {
        return extended && owner->group.get(owner->source,{guid,ordinal}) &&
               confirmed(ticket,owner->source.manager,guid,ordinal);
    };
    pr::Selection selection(scheduler::base,scheduler::steam);
    try {
        auto result=selection.select(list,*table,requested,confirm,pr::Selection::Invalid::Skip);
        if (result && (!extended || (pin(manager())==ticket && findOwner(parent)==owner))) *output=*result;
    } catch (const std::bad_alloc&) {
        // Do not invoke the stateful candidate producer a second time.
    }
    return output;
}

// Let the native processor enter and restore its participant scope.
// The merge can reallocate the vector, so inspect it only on return.
struct RequirementPass {
    using Job=anno1800::game::RegionRequirementJob;
    using Row=c::UnlockRequirement;
    using Invoke=void(*)(Byte*);
    inline static Invoke process{},merge{};
    inline static thread_local RequirementPass* current{};
    RequirementPass* previous=current;
    Byte* job;
    Row* restore{};
    explicit RequirementPass(Byte* p):job(p) { current=this; }
    ~RequirementPass() {
        if (restore) memcpy(job+Job::last.offset,&restore,sizeof restore);
        current=previous;
    }
    static void Process(Byte* p) {
        RequirementPass frame(p);
        process(p);
    }
    void run() {
        auto first=c::read<Row*>(job,Job::first.offset);
        auto last=c::read<Row*>(job,Job::last.offset);
        if (first==last) return;
        auto limit=c::read<Row*>(job,Job::limit.offset);
        auto start=reinterpret_cast<uintptr_t>(first),end=reinterpret_cast<uintptr_t>(last);
        if (!first || end<start || end>reinterpret_cast<uintptr_t>(limit) ||
            start%alignof(Row) || (end-start)%sizeof(Row)) return;
        std::span<Row> rows(first,(end-start)/sizeof(Row));
        if (std::none_of(rows.begin(),rows.end(),[](auto& row){return row.ordinal>=8;})) return;

        auto root=c::read<Byte*>(job,Job::owner.offset);
        auto parent=c::read<Byte*>(root,anno1800::game::RegionSessionOwner::runtime.offset);
        auto owner=findOwner(parent);
        auto valid=[&]{return owner && pin(manager())==owner->ticket && findOwner(parent)==owner;};
        if (valid()) {
            auto config=c::read<Byte*>(parent,anno1800::game::RegionConstructionRuntime::config.offset);
            auto table=config?owner->ticket->priorities.get(config+pr::Catalog::offset):std::nullopt;
            if (!table && config) table=stockPriorities(config);
            if (table) try {
                auto pending=owner->bindings.retain(owner->group,owner->source,rows,last,c::Bindings::Unbound::Keep);
                if (pending) {
                    memcpy(job+Job::last.offset,&last,sizeof last);
                    c::Requests requests(scheduler::base,scheduler::steam);
                    for (auto& item:*pending) {
                        if (!valid()) break;
                        if (!table->contains(item.row.ordinal) || (item.row.ordinal>=8 && !item.regionGuid)) continue;
                        requests.offer(owner->bindings,owner->group,owner->source,root,item,*table);
                    }
                }
            } catch (const std::bad_alloc&) {
                // Keep unresolved rows for a later pass.
            }
        }
        // The remaining original loop would index the eight stock slots.
        // Equal iterators take the two empty branches directly to TLS
        // restoration, with no callbacks. Restore the survivors on return.
        restore=last;
        memcpy(job+Job::last.offset,&first,sizeof first);
    }
    __declspec(noinline) static void Merge(Byte* p) {
        auto pc=_ReturnAddress();
        merge(p);
        region::RewardPass::NativeError error;
        if (current && current->job==p && scheduler::propertyOwner() &&
            pc==scheduler::base+(scheduler::steam?0x18bf205:0x18bb845)) current->run();
    }
};

// The BP <= 7 branch bypasses the getter. Extend only the outer search,
// leaving the recursive checks and their definition lifetimes native.
struct Eligibility {
    using Check=bool(*)(Byte*,uint16_t,uint32_t,bool,const Byte*,uint16_t);
    inline static Check original{};
    struct Scope {
        uint16_t& slot;
        uint16_t previous;
        explicit Scope(uint16_t participant)
            :slot(*reinterpret_cast<uint16_t*>(*reinterpret_cast<Byte**>(__readgsqword(0x58))+
                anno1800::game::GameThreadBlock::participant.offset)),previous(slot) { slot=participant; }
        ~Scope() { if (previous!=169) slot=previous; }
    };
    __declspec(noinline) static bool CheckBuilding(Byte* parent,uint16_t participant,uint32_t building,
                                                  bool search,const Byte* flags,uint16_t ordinal) {
        auto site=_ReturnAddress();
        region::RewardPass::NativeError error;
        auto native=[&] {
            SetLastError(error.value);
            bool result=original(parent,participant,building,search,flags,ordinal);
            error.value=GetLastError();
            return result;
        };
        if (!search || ordinal<8 || (ordinal>=32 && ordinal!=0xffff) ||
            !scheduler::propertyOwner()) return native();
        auto owner=findOwner(parent);
        if (!owner || pin(manager())!=owner->ticket || owner->bindings.identities().empty()) return native();
        auto base=scheduler::base;
        bool steamProfile=scheduler::steam;
        Byte* preferred{};
        if (ordinal!=0xffff) {
            using C=anno1800::game::RegionConstructionContext;
            if (site!=base+(steamProfile?0x148cce9:0x1489329) || !flags) return native();
            auto context=flags-C::eligibilityFlags.offset;
            if (c::read<uint16_t>(context,C::participant.offset)!=participant ||
                c::read<uint16_t>(context,C::cachedRegion.offset)!=ordinal ||
                c::read<Byte*>(context,C::runtime.offset)!=parent ||
                !(preferred=lookup(context))) return native();
        }
        using Flag=bool(*)(const Byte*,uint8_t);
        using Map=uint32_t*(*)(Byte*,uint32_t*,const uint32_t*);
        using Allowed=bool(*)(Byte*,uint32_t,bool,bool);
        using ChildKey=uint32_t*(*)(Byte*,uint32_t*,uint32_t);
        auto flag=reinterpret_cast<Flag>(base+(steamProfile?0xe1cb00:0xe19160));
        auto map=reinterpret_cast<Map>(base+(steamProfile?0x18c73b0:0x18c39f0));
        auto allowed=reinterpret_cast<Allowed>(base+(steamProfile?0x783790:0x77fe20));
        auto key=reinterpret_cast<ChildKey>(base+(steamProfile?0x18d1370:0x18cd9b0));
        if (flag(flags,3)) return true;
        Scope scope(participant);
        uint32_t mapped{};
        map(parent,&mapped,&building);
        if (!allowed(nullptr,mapped,false,false)) return false;
        auto accepts=[&](uint32_t guid) {
            return original(parent,participant,guid,false,flags,ordinal);
        };
        uint32_t guid{};
        if (preferred) {
            key(preferred,&guid,building);
            // Even a zero result must pass the native check before fallback.
            if (!accepts(guid)) return false;
            if (guid) return true;
        }
        auto candidate=[&](Byte* child) {
            if (!child) return false;
            key(child,&guid,building);
            return guid && accepts(guid);
        };
        constexpr auto first=anno1800::game::RegionConstructionRuntime::firstChild.offset;
        for (unsigned i=0;i<8;++i)
            if (candidate(c::read<Byte*>(parent,first+i*sizeof(Byte*)))) return true;
        for (auto id:owner->bindings.identities()) {
            if (findOwner(parent)!=owner || pin(manager())!=owner->ticket) return false;
            if (confirmed(owner->ticket,owner->source.manager,id.guid,id.ordinal) &&
                candidate(owner->group.get(owner->source,id))) return true;
        }
        return false;
    }
};

// The first lookup in the demand calculation reads the indexed list
// and three hash fields. Nested definition lookups need the full owner.
struct DefenseDemand {
    using Calculate=Byte*(*)(Byte*,Byte*,int32_t,uint32_t,const Byte*);
    using Count=Byte*(*)(Byte*,Byte*,uint32_t,uint32_t,int32_t*);
    inline static Calculate original{};
    inline static Count actual{};
    inline static const void* (*runtime)(const void*){};
    __declspec(noinline) static const void* Runtime(const void* context) {
        auto site=_ReturnAddress();
        auto result=runtime(context);
        return region::defense::DemandScope::owner(site,context,result);
    }
    // Actual counts precede demand. Keep the area key, integer total and
    // native area lookup separate from the desired-count calculation.
    static Byte* Actual(Byte* self,Byte* out,uint32_t area,uint32_t mode,int32_t* total) {
        const auto pc=scheduler::base+(scheduler::steam?0x146b7d6:0x1467e16);
        return Project<true>(self,out,mode,pc,[&] { return actual(self,out,area,mode,total); });
    }
    static Byte* Run(Byte* self,Byte* out,int32_t amount,uint32_t mode,const Byte* counts) {
        const auto pc=scheduler::base+(scheduler::steam?0x146ae33:0x1467473);
        return Project<false>(self,out,mode,pc,[&] { return original(self,out,amount,mode,counts); });
    }
    template<bool IsCount,class Invoke>
    static Byte* Project(Byte* self,Byte* out,uint32_t mode,const void* pc,Invoke invoke) {
        using namespace anno1800::game;
        auto layer=c::read<Byte*>(self,RegionDefenseDemand::layer.offset);
        auto context=c::read<Byte*>(layer,RegionDefenseLayer::context.offset);
        auto ordinal=c::read<uint16_t>(context,RegionConstructionContext::cachedRegion.offset);
        if (ordinal<8) return invoke();
        // This is a new output vector, initialized before the signed index.
        // Only the count result has a trailing byte. Leave the caller's
        // total alone on a declined lookup, as for a missing area.
        memset(out,0,3*sizeof(void*)+(IsCount?1:0));
        if (ordinal>=32) return out;
        if (mode>1) {
            // Count still looks up the area and clears total on a hit.
            // Select a valid view only. The original still receives the
            // unchanged family from Actual and reads neither list.
            if constexpr (IsCount) mode=0;
            else return out;
        }
        region::RewardPass::NativeError error;
        auto parent=c::read<Byte*>(context,RegionConstructionContext::runtime.offset);
        auto owner=findOwner(parent);
        if (!owner || pin(manager())!=owner->ticket) return out;
        auto config=c::read<Byte*>(parent,RegionConstructionRuntime::config.offset);
        auto view=owner->ticket->defenses.get(config);
        if (!view) return out;
        namespace sessions=region::sessions;
        sessions::Sessions registry(scheduler::base,scheduler::steam?sessions::steamLayout:sessions::ubisoftLayout);
        auto confirm=[&](uint32_t guid,uint16_t index) {
            return index==ordinal && confirmed(owner->ticket,owner->source.manager,guid,index) &&
                findOwner(parent)==owner && owner->group.get(owner->source,{guid,index}) &&
                c::read<Byte*>(context,RegionConstructionContext::runtime.offset)==parent &&
                owner->ticket->defenses.get(config)==view;
        };
        view->demand(registry,context,mode,confirm,pc,config,[&] {
            SetLastError(error.value);
            invoke();
            error.value=GetLastError();
        });
        return out;
    }
};

using Property=const Byte*(*)(const Byte*);
inline Property nextProperty{};
extern "C" void DefenseScan();
inline void extendScan(const Byte* asset,Byte* record,const Byte* config,const Byte* defense) {
    using Building=anno1800::game::RegionConstructionBuilding;
    using Detail=anno1800::game::RegionDefenseProperty;
    if (!defense) return;
    auto mask=c::read<uint32_t>(record,Building::regions.offset);
    if (!(mask>>8)) return;
    auto ticket=pin(manager());
    if (!ticket) return;
    auto view=ticket->defenses.get(config);
    if (!view) return;
    // Without property 30B the game jumps directly to the second scan.
    // Recheck the presence under the same serialized asset lifetime.
    auto costs=reinterpret_cast<Property>(scheduler::base+(scheduler::steam?0x202ad90:0x20273e0));
    bool maintenance=costs(asset)!=nullptr;
    if (pin(manager())!=ticket || ticket->defenses.get(config)!=view) return;
    if (maintenance) {
        auto adjusted=view->continueScan(mask,c::read<uint32_t>(record,Building::assetGuid.offset),
                                         c::read<float>(record,Building::maintenance.offset));
        if (adjusted) memcpy(record+Building::maintenance.offset,&*adjusted,sizeof(float));
    }
    // Any native bit already supplied the lowest set bit and its scale.
    if (!(mask&0xff)) {
        auto selected=view->select(mask,c::read<uint16_t>(defense,Detail::kind.offset),
                                   c::read<float>(defense,Detail::base.offset));
        if (selected) record[Building::radius.offset]=selected->amount;
    }
}
extern "C" const Byte* FinishDefenseScan(const Byte* asset,const Byte* pc,Byte* record,
                                         const Byte* config,const Byte* defense) {
    if (pc==scheduler::base+(scheduler::steam?0x18cd3d7:0x18c9a17)) {
        region::RewardPass::NativeError error;
        extendScan(asset,record,config,defense);
    }
    return nextProperty(asset);
}

inline void (*materialsOriginal)(Byte*){};
inline void Materials(Byte* self) {
    using Producer=anno1800::game::RegionSupplementProducer;
    using Context=anno1800::game::RegionConstructionContext;
    auto context=c::read<Byte*>(self,Producer::context.offset);
    auto ordinal=c::read<uint16_t>(context,Context::cachedRegion.offset);
    if (ordinal<8) return materialsOriginal(self);
    // Mirror the original reset on a rejected link. No foreign session
    // should borrow Moderate's product list.
    auto first=c::read<Byte*>(self,Producer::first.offset);
    memcpy(self+Producer::last.offset,&first,sizeof first);
    if (ordinal>=32) return;
    region::RewardPass::NativeError error;
    auto parent=c::read<Byte*>(context,Context::runtime.offset);
    auto owner=findOwner(parent);
    if (!owner || pin(manager())!=owner->ticket || !lookup(context) ||
        findOwner(parent)!=owner || c::read<Byte*>(context,Context::runtime.offset)!=parent ||
        c::read<uint16_t>(context,Context::cachedRegion.offset)!=ordinal) return;
    auto config=c::read<Byte*>(parent,anno1800::game::RegionConstructionRuntime::config.offset);
    auto rows=owner->ticket->supplements.get(config);
    if (!rows) return;
    auto pc=scheduler::base+(scheduler::steam?0x147375e:0x146fd9e);
    rows->run(pc,context,config,ordinal,[&] {
        SetLastError(error.value);
        materialsOriginal(self);
        error.value=GetLastError();
    });
}

struct Site { unsigned u,s,nu,ns; const char *hu,*hs; };
inline constexpr Site sites[]{
    // The existing RDI pair covers the intervening 20 bytes.
    {0x146ff20,0x14738e0,0x31,0x31,
     "2bb202a6412648d6a5ccb073cb7c9abe78af8b0cad3d174d98c7b5436babcd66",
     "2bb202a6412648d6a5ccb073cb7c9abe78af8b0cad3d174d98c7b5436babcd66"},
    {0x146ff65,0x1473925,0x244,0x244,
     "a3833e4f1c47c0d52730374339a45365bba4536f6d1fc22e4e6190530321188b",
     "be075f4530d9416362839ccb82332491357a9c7bb50b31d96b371404b1e21985"},
    {0x18c3330,0x18c6cf0,0x107,0x107,
     "9ce34c45f36b302da88e1b227c4fd216ca244436e0fa7c180ec7ce230bd8e8d5",
     "5181433649fdfacb33b19ffddbf9fe25fc14ed35763887eadae7241acd133627"},
    {0x18c9db8,0x18cd778,0x18,0x18,
     "d5db39449730ed5781c6f86dcbe4247ef9daca58acc70436ae4005d2f69adeba",
     "7f0403eb8f6ab1b5bbc09374bb06febfd6d7d609f58b8a186ee0bda1616750ca"},
    {0x18c9110,0x18ccad0,0x907,0x907,
     "f4667f418a7199cc9573f93631b5a7425ef49aa0bafec6526a5933e936504016",
     "0ab949cac39be99f80a605556a4e5a93e3a8cd3e3812599147252d3378a8345a"},
    {0x200a4e0,0x200de90,0xfd,0xfd,
     "e296a6674c635d516ade6abdf66fb0121493986888e4077fcbff797c1cc97cdd",
     "41bf9099b8a8c74943306289ed37292af0cff54d5f6b35f643e9a337bab8de5e"},
    {0x20273e0,0x202ad90,0xfd,0xfd,
     "3da192197e68438e9bb01a983de8e957ed616a83596334b53900b5114a288aba",
     "035a32d97e7736d9ca619a675051df4ad9ade113b71fe9d97c570812bf5818dd"},
    {0x14892d0,0x148cc90,0x74,0x74,
     "6e34a5a5a08ce2ad36159d8e83f1f624d7d38784b4c8a7656d0bea4bc13f52d8",
     "6e34a5a5a08ce2ad36159d8e83f1f624d7d38784b4c8a7656d0bea4bc13f52d8"},
    {0xe19160,0xe1cb00,0x82,0x82,
     "254373be0ba36fb6ea10fdedf6623d8b8a0b6e9b6be3540e2b59e33ae4537cc3",
     "38a231c531255ceb91434dcc9ae68f6e979f839ec45f8be0d674fa166ce29e0b"},
    {0x18c39f0,0x18c73b0,0xb9,0xb9,
     "ceedc54fa759e5626dcc388e46f0510d7bf028ccc5b2da3b3750150b63008b50",
     "ceedc54fa759e5626dcc388e46f0510d7bf028ccc5b2da3b3750150b63008b50"},
    {0x77fe20,0x783790,0x314,0x314,
     "849dfde98fc2eabb9e73bd358b2b5745e99ac23c513eea6f6290db9d847dd1a9",
     "034f05a1f62c2bdf6a70fbaae24221de96512550e5035cf4974f16808bf982a7"},
    {0x18cd9b0,0x18d1370,0x11d,0x11d,
     "8a1e11164eea0c54a545b0d72cae7dcbdcd29d619c7beef40f7ed36a54e01476",
     "355d2609d95cf119a0e769c4056cd0da74f3009052700de80f64d747a96d5396"},
    {0x203bf60,0x203f910,0xa5,0xa5,
     "905b6ea284de5cdd115f441ac37e8b161be80c658b0998c90fa1883165763007",
     "905b6ea284de5cdd115f441ac37e8b161be80c658b0998c90fa1883165763007"},
    {0x203bc70,0x203f620,0xa5,0xa5,
     "55bfeabdfbe97d364ef676594797c5618013b635f84bff79499ac1735988185a",
     "55bfeabdfbe97d364ef676594797c5618013b635f84bff79499ac1735988185a"},
    {0x18bfb00,0x18c34c0,0x64,0x64,
     "462996ce4051a11d7188bc1a72785d1a3d95d6799cb1e2579b2b1048d278a2d1",
     "462996ce4051a11d7188bc1a72785d1a3d95d6799cb1e2579b2b1048d278a2d1"},
    {0x18bfb70,0x18c3530,0x172,0x172,
     "6aba0ae1ea00da31b01e59ef7ab33e8fec12bc10aa3f457f41ce2c88f736d443",
     "413af0ba3b7f9afc004a1beed7aa2859e95565b67ecf149f383f80025729c4e8"},
    {0x99af30,0x99e880,0xa7,0xa7,
     "54a25e2d91c08b056b0f6f56c08fd12d04d75cb72a4ae0068d2c49b8ce650f93",
     "54a25e2d91c08b056b0f6f56c08fd12d04d75cb72a4ae0068d2c49b8ce650f93"},
    {0x18aaa48,0x18ae408,0x26,0x26,
     "237d2d9d1aef487bdcc32795569c999d490d6bdb1191fcd44aa5d5e487085716",
     "237d2d9d1aef487bdcc32795569c999d490d6bdb1191fcd44aa5d5e487085716"},
    {0x6ea7244,0xf7d2844,0x21,0x21,
     "0b9caffa62bd1f1a360eeaa68467962b45a91bbe85cff7ef950ad05bf3b0a29c",
     "749ca6822692b21809d6159268379ea697eaf9f985b802baec3050c7d4eb75ba"},
    {0x147cd25,0x14806e5,0x13,0x13,
     "e707549ec146f3ba0f14f45ac2eccdf82dbdf3839b46acc4580f37462be7eebc",
     "e707549ec146f3ba0f14f45ac2eccdf82dbdf3839b46acc4580f37462be7eebc"},
    {0x18bb0f1,0x18beab1,0x12,0x12,
     "d6acbfa00b78f5045cc516db2e79d1b6619bfdf1fc0eec977a177175b8ab062d",
     "d6acbfa00b78f5045cc516db2e79d1b6619bfdf1fc0eec977a177175b8ab062d"},
    {0x1a3f8d7,0x1a43297,0x24,0x24,
     "ce15c761b614db296aeb04765c76c89d94b547bbf47b2307192ce048355bcde5",
     "d3d9b9fa08646801750c1cbdbcadb828e76b6e47787ce913780a88d104429ec1"},
    {0x18bfd40,0x18c3700,0x9,0x9,
     "a7a67e008da97eeed7bf0a42f32075e10f60e1202f22359419facd80202ff1bd",
     "4ab4f7dd752b6f93fc3cc9f8fcee1428936bdc7bcad5d7b570bae3800f85f8a6"},
    {0x6eaabf0,0xf7d5130,0x60,0x60,
     "52fe3a901cee7ad523ea787588fd3b07d6980cf0af40683d86d355a57768cd4c",
     "e604e960f23fd54b939ac0a9c2fcc27d16a9b33f4bc08e29ac6c350097eb694a"},
    {0x890d30,0x894680,0x41,0x41,
     "9f0a92112a39cc41b2d58b5075da6cdda1ca46ef788e819f40c06dee0d3754d0",
     "532edc147a7332c0ef4e88d1451daddf5799889e36579fec8f087c7382f4bd94"},
    {0x890b20,0x894470,0x209,0x209,
     "eb796ea9afc360987a323c11686e3c28bef3d2db513cb38ff0bd664474e0211d",
     "8099cd4a4c3395e113582a829be03ef4539fbce74c56b3132173f9c90807622e"},
    {0xe9320,0xea2a0,0x5d,0x5d,
     "a7e28441efb1f061e3201ba90fef19859081bb51bc21e0fbd3876f05eaa66d07",
     "c79e1e97058a4427a05df2d7b588a5806b2a3af0d6a3707ba5728fe0e12cfe44"},
    {0x18bf320,0x18c2ce0,0x406,0x406,
     "d98ab332a07ba09f9402bc2ecc051fbdddd3d39e8e2ed02b702e05d275b652f4",
     "df99c32052ee3a9edd80a8eade9f89dbbef3c7b0e8cebdae89616de15e79f103"},
    {0x18bf730,0x18c30f0,0x3c5,0x3c5,
     "3d5310ec09daded23a0c15b8d71686aaefee1ec48a44d5e3a28cf23a1d191e68",
     "6bd62a32c4188a8ae9ab1b36bf3affee2f506c75ace557947ab96b1bb3ca9454"},
    {0x18bfcf0,0x18c36b0,0x4a,0x4a,
     "c683713058d9fd1b0aecd3bc379d591189322f1d25265fb491fe5f37be65cb6f",
     "ba81e7baa6b89aecc4a7cd94114c7df8cb8ffec7ff2a4e2253b5caf0b9c26ff1"},
    {0x18aab4d,0x18ae50d,0x67,0x67,
     "50e4969457c1e22940095fecc038ca0e1b53de8934346b3cfced3ab8d7c218c9",
     "50e4969457c1e22940095fecc038ca0e1b53de8934346b3cfced3ab8d7c218c9"},
    {0x18c2020,0x18c59e0,0x37f,0x37f,
     "6378c690259afb655e4e58bc6776d42eb4471ed6e76f869da79e0e82c4755c8a",
     "4791815bdb42050c749a62cec7b218cf1d21e1c207f4c99fec03fc5a5832b4dc"},
    {0x18c2490,0x18c5e50,0x26e,0x26e,
     "a11657d5d167d368a40f00bb63db805a375bb087e598a285ba8555b1087aa2fe",
     "4ff25b47caea94ff83587efc032606402ddd66db10051a69af0de344f51d3a8d"},
    {0x18ca3b0,0x18cdd70,0x4d6,0x4d6,
     "034ca7fcfd9cda6a1f6332ecfd2fec705e92385329390e8028e93b39c8ecd9fa",
     "1bd7bcc8fd8d8bdc46a3d8a04fc4ff42db13811595c8b3f4421cf5ccc5e5c741"},
    {0x18ca900,0x18ce2c0,0x646,0x646,
     "234795a6962fd7767488e75f562a54e9ae6da08c59c06ac4e3f9c9605d273b2d",
     "73cc6581e1d4f19cd98a40a2fc34adfc3c564220287d83a2b35fb1394607699e"},
    {0x18c2700,0x18c60c0,0x282,0x282,
     "d22b62d1dbff5481ab0719189f2776fbf634d54133d1340986b916937b463d34",
     "d01633f277e64b56c01cd2ceaf1efa143c50aebf2d403a3200b58e55ea4d304a"},
    {0x2039b70,0x203d520,0x9,0x9,
     "f4631182b8fd5eba1c82bb53041fc1429103aac957ae0c228761fab785c68b14",
     "b3865a35e0b6c13ee6007afc8677f047e2cbd048cf2a8102b5cf9f5166a3baa0"},
    {0x72d51e0,0xfb4b580,0x84,0x84,
     "d2ec5977e6e6e1a9a940ed939751d14093d3b9d68c47002dcefd0ac03cae6880",
     "d2ec5977e6e6e1a9a940ed939751d14093d3b9d68c47002dcefd0ac03cae6880"},
    {0x6eabc10,0xf7d8f50,0x237,0x22e,
     "bc4dd2a1885c521296755e5f7d0dc745b26264a1e29133f008281d2329478b7b",
     "5ee39d53130f093a9833c5614e89ee8c3dba9b16d1d980f6093c1ef43cbd3d40"},
    {0x20228e0,0x2026290,0xfd,0xfd,
     "1ede257f54077f68f0fb9d86ebf3c3f19832a9fb2de992b302b398b844f01119",
     "c797ae635b91acb2bbf43cfea49bfbce5e1fcdaf849e73dcc8c701331718839d"},
    {0x1467fe0,0x146b9a0,0x16d,0x16d,
     "5dbc13c1c6c9b51106bf337ec91fb5d51c1b0ae926729f11f64b540d8e4bcd84",
     "830fe23156f13a6cef214b5b17736fe6ec339f59904c2274a600a84dcd07df47"},
    {0x14676f0,0x146b0b0,0x6c8,0x6c8,
     "8d9ee04f127061558ce41b60245e4bda7b2393d56b758cea79d379bee1db3fed",
     "4c3b1680441326a3d37b98b87c37d2387693cc353584dc2bfe1022410fe3855d"},
    {0x18cf230,0x18d2bf0,0xa3c,0xa3c,
     "b1f1744659bda3fed301ee0a384d42d499e1594b62228356af65347900ae2dd0",
     "fa0826d56109e0a8c647a5469392ace9d13ca4d2cfa0c185b3d54f1748798b7c"},
    {0x18ca890,0x18ce250,0x6b,0x6b,
     "afcf60fdc9f10f3fda5a16e3b6d0cf533fa8c1faff533e86483e092a7a11c5fb",
     "afcf60fdc9f10f3fda5a16e3b6d0cf533fa8c1faff533e86483e092a7a11c5fb"},
    {0x18a05c0,0x18a3f80,0xbb,0xbb,
     "1e74643b4798c8af7b0f531122c192b1cd31a1a9d3d208915746bcf50b212f77",
     "3e1a1d1b856c8b9581ec50916009743e8e4271ad85ecf3a4dce87072dd03a998"},
    {0x18cb1b0,0x18ceb70,0x23a,0x23a,
     "4ec1dd8a615a2bdc2019e78ad7d9e5d52cd089427f565fe29bf8bc1e3284954a",
     "411a35a2a3730daf033670d4e0c5960a1789573e43e9b777ae95ed18e7d134f6"},
    {0x18cb3f0,0x18cedb0,0x2df,0x2df,
     "dfec5680ee4b0004924f50481f8691488e483401a5b7f958513b5d871a4dc303",
     "df454095785dc654d19cf4b1af4b6ad1dc6365ddf6dffa82d752642e03dcc721"},
    {0x18ef770,0x18f3130,0x84,0x84,
     "887116e990e6555fafdbcf4438f7bf5c9612f4c26789d265e7c9a3eb86832974",
     "07a35e09207e95eba4d6145bfadd202a624fddc20746b3deb1c3a1f90ca3dc9f"},
    {0x5a930,0x5a930,0x84,0x84,
     "8cd262be4fcb795449374197f252458eeb1620e5ba2f77eda401c1c2b010f55a",
     "8cd262be4fcb795449374197f252458eeb1620e5ba2f77eda401c1c2b010f55a"},
    {0x18cfc70,0x18d3630,0x8f,0x8f,
     "67a9d1502eac985ba635ea1bb68157cfbb576b701a43a7e97a02b030fe4907a1",
     "37796669f956da838856947ca79f7ca1238f70a1ad470d5dcdb00ea3a6456530"},
    {0x145ae70,0x145e830,0x1a9,0x1a9,
     "a5c1dcad01f4c845d2cbc45db878254bc2f58f043df9bd537b80c9927895f128",
     "2759e20bb2fdf83caa5ec6e9836758caa1d587c453c4c03b6f4b74cb5a56b141"},
    {0x18f8320,0x18fbce0,0xdc,0xdc,
     "991916f0c6951e702b559690d9ef8e60debadab61596cfc4daed6f43e6488523",
     "991916f0c6951e702b559690d9ef8e60debadab61596cfc4daed6f43e6488523"},
    {0x18cdef0,0x18d18b0,0x7e2,0x7e2,
     "cdf2b64805290fd3b5c9561a335567ce7cf5d9c34f3267d4d526a12f9e003b86",
     "49423585b9e92b6968c60448f179699d394a1af11b14a5204a68033d6a8f7432"},
    {0x203c010,0x203f9c0,0xbf,0xbf,
     "9f31eb78172a50ce27dcd9fb91f2bbcafa2ddf72de499342ea73f7b4b79c60a5",
     "3064579edd6e2636c055b22888da49f908230ec1205c88b43f5755ec41276ce0"},
    {0x56200,0x56200,0xf,0xf,
     "0023ec064136180522c9527806ab0976f8030fd0ab0a50dfd757d940bb1cc75b",
     "0f19ae1292c7a66676f918f66f7a48ea0dbc713f83e3b897b3e25005ceef1f50"},
    {0x18cd620,0x18d0fe0,0x122,0x122,
     "adb4f16052b0ff5fcfeae0bd9e852c6ca5f33aa7f13d4402d92f23c7f7a95145",
     "600a370c80a3c4e957736c3e71c4e9558c44a549d3058ec584e05b4f45c3ad36"},
    {0x18ce860,0x18d2220,0x248,0x248,
     "ecbd0f1c9b43efeb60f1fa7bb81a5c04569e3526e3412c15325b5c387aae8d03",
     "6ea18f49c28219e9b563f235f6fd4ccba645dfb67d674099e0fae35e92094a96"},
    {0x18ceab0,0x18d2470,0x219,0x219,
     "7b989de491823ca2505d46f512f134ba3963fc5248085229ae4400949bc5e4bc",
     "7b989de491823ca2505d46f512f134ba3963fc5248085229ae4400949bc5e4bc"},
    {0x18cff60,0x18d3920,0x9,0x9,
     "a26be66f7244d63f8225a8d479e77815d9f049a469f63b5b21d0ec3a6cf6c6dd",
     "527f698792919710ce2316ca7140c87c88d86162df8fffd90790a57d86cfd860"},
    {0x6eb8300,0xf7fe830,0x236,0x246,
     "98a116087864a59d550c1de2ec297dc329b4cb5ae17260f50b534d4f9df30a6b",
     "31e3d8c2358dafef929cf40470bfad8f4f26b882f2e96191b43098ce0cd2dc96"},
    {0x80bba0,0x80f4f0,0x211,0x211,
     "56e45eb3842b64beecaaca1f3b5ec3561291cdf46e7f563f6dd86a332dca9ce4",
     "5b5b7c5f36063a8f7f7ed8087d52811585da9f011ca49a77889b616af0d385a6"},
    {0x23e550,0x241840,0x83,0x83,
     "1e387eea82c3fbfdc530d5dfefa22d7838085c2d11a656f64d4410a910dd2b31",
     "f78bba0f30461b9d505c315a28a7220a1aed9e949075bfcc0983b3a74e0266ec"},
    {0x18f74d0,0x18fae90,0x256,0x256,
     "8bb4ab7129f1caac1da69c083becc313ff037d3400557f85a3298ac90c3683ec",
     "84883a5e0f6511ef09dfe1bbb27c64747ed1639c80eadf9aca0995f20d73a48f"},
    {0xa76680,0xa7a020,0x24d,0x24d,
     "8f291fea0da5c8d63cc28ffa8b5780121bd667b33a83615f5e8f108b61efef7d",
     "1e2e8d0a72d3ba5d8c9f96e49b65b0a7de08431fd81bca25fab02936a0be98c4"},
    {0x18c3278,0x18c6c38,0xc,0xc,
     "43be92c79c9c943ba9be2258685ec5280ed60bfb2373ccc4c6bf5dcd90b8b0ff",
     "43be92c79c9c943ba9be2258685ec5280ed60bfb2373ccc4c6bf5dcd90b8b0ff"},
    // The building index already guards the shared Street getter at 200D3E0 / 2010D90.
    {0x2007be0,0x200b590,0xfd,0xfd,
     "c66db47b92016b426fde72b01b9bfa8c9b39352c7927b48396fefadc37a92f59",
     "d93c89d010d60110bad4bc9ea10042a37ad4bd6b170128c13d6073cdec79c776"},
    {0x18c3ab0,0x18c7470,0x9,0x9,
     "1b77a37a75486438d9917a204fc88a484be48ede4784f918e456a3d222f9aa1c",
     "1f29bd17d94ce555d715d8bd62a35abf8d8dd31aaa6063d2c5a0eb60ad051766"}
};
class Plan {
    Byte* base_;
    bool steam_;
    HookSpec spec_,getter_,configure_,sort_,select_,process_,merge_,eligibility_,demand_,actual_,runtime_,scan_,materials_;
public:
    Plan(Byte* base,bool steam):base_(base),steam_(steam),
        spec_{"enum.construction.reset",base+(steam?0x18c7470:0x18c3ab0),
              reinterpret_cast<void*>(Reset),reinterpret_cast<void**>(&reset),0,9},
        getter_{"enum.construction.child",base+(steam?0x18c6f50:0x18c3590),
              reinterpret_cast<void*>(AiChild),reinterpret_cast<void**>(&stock),0,0xf8},
        configure_{"enum.construction.configure",base+(steam?0x18c8850:0x18c4e90),
              reinterpret_cast<void*>(Configure),reinterpret_cast<void**>(&afterChildren),0,0x987},
        sort_{"enum.construction.sort",base+(steam?0x18f8a30:0x18f5070),
              reinterpret_cast<void*>(Sort),reinterpret_cast<void**>(&sortOriginal),0,0x154},
        select_{"enum.construction.select",base+(steam?0x18c4d70:0x18c13b0),
                reinterpret_cast<void*>(Select),reinterpret_cast<void**>(&selectOriginal),0,0x93d},
        process_{"enum.construction.requests",base+(steam?0x18bf180:0x18bb7c0),
                reinterpret_cast<void*>(RequirementPass::Process),reinterpret_cast<void**>(&RequirementPass::process),0,0x48c},
        merge_{"enum.construction.merge",base+(steam?0x18bf610:0x18bbc50),
                reinterpret_cast<void*>(RequirementPass::Merge),reinterpret_cast<void**>(&RequirementPass::merge),0,0x199},
        eligibility_{"enum.construction.eligibility",base+(steam?0x148cd10:0x1489350),
                reinterpret_cast<void*>(Eligibility::CheckBuilding),reinterpret_cast<void**>(&Eligibility::original),0,0x1b3},
        demand_{"enum.construction.demand",base+(steam?0x146adc0:0x1467400),
                reinterpret_cast<void*>(DefenseDemand::Run),reinterpret_cast<void**>(&DefenseDemand::original),0,0x2e8},
        actual_{"enum.construction.actual",base+(steam?0x146b780:0x1467dc0),
                reinterpret_cast<void*>(DefenseDemand::Actual),reinterpret_cast<void**>(&DefenseDemand::actual),0,0x216},
        runtime_{"enum.construction.owner",base+(steam?0x1453af0:0x1450130),
                reinterpret_cast<void*>(DefenseDemand::Runtime),reinterpret_cast<void**>(&DefenseDemand::runtime),0,0x7e},
        scan_{"enum.construction.defense.scan",base+(steam?0x202bf90:0x20285e0),
                reinterpret_cast<void*>(DefenseScan),reinterpret_cast<void**>(&nextProperty),0,0xfd},
        materials_{"enum.construction.materials",base+(steam?0x1473730:0x146fd70),
                reinterpret_cast<void*>(Materials),reinterpret_cast<void**>(&materialsOriginal),0,0x1a4} {}
    bool owns(const void* p) const noexcept {return p==spec_.target || p==getter_.target || p==configure_.target || p==sort_.target || p==select_.target ||
        p==process_.target || p==merge_.target || p==eligibility_.target || p==demand_.target || p==actual_.target || p==runtime_.target || p==scan_.target || p==materials_.target;}
    bool verify(const HookRegistry& registry,Phase phase,HookRegistry* stage=nullptr) const {
        if (!Guard::available(registry,std::array{spec_,getter_,configure_,sort_,select_,process_,merge_,eligibility_,demand_,actual_,runtime_,scan_,materials_},nullptr,false)) return false;
        Byte code[0xa3c];
        auto dependency=[&](Byte* p,unsigned n) {
            auto start=reinterpret_cast<uintptr_t>(p);
            auto overlaps=[&](HookRange r){return r.begin<start+n && start<r.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto r:registry.reservations()) if (overlaps(r)) {
                if (stage || reserved || r.begin!=start || r.end!=start+n) return false;
                reserved=true;
            }
            if (stage) stage->reserve(p,0,n);
            return stage || reserved;
        };
        // The visitor invokes the inline callback (+10) and consumes it
        // through +20. The table contains relocated pointers.
        auto table=base_+(steam_?0x519ce50:0x51997b0);
        Byte *visit{},*drop{};
        if (!dependency(table,0x28) || !Guard::read(table+0x10,&visit,8) ||
            !Guard::read(table+0x20,&drop,8) || visit!=base_+(steam_?0x18fbce0:0x18f8320) ||
            drop!=base_+0x56200) return false;
        for (auto& pair:pairs)
            if (!pair.matches(base_,steam_) ||
                !dependency(base_+pair.call(steam_)+5-pair.length(),pair.length())) return false;
        if (!Guard::verify(getter_,code,0xf8,steam_?
                "1518f3f81cdd065c20d45fbd793aac432f2b07ba7b68473a91174858374058d3":
                "50161c585edb092398d5efdc9782d3e377942c9db32c7aaf09d8276eb787abe1",phase,Guard::Entry::Six)) return false;
        if (!Guard::verify(configure_,code,0x987,steam_?
                "2ae501f407a20b3a5ab5d1d7a2fed1f80ef320bb97cc5ef8e6e9f97dab8f984b":
                "136cc1352491e9dcd4a802bd28b4462607ed6dbe806369fe69ca2e203e8da2c6",phase)) return false;
        if (!Guard::verify(sort_,code,0x154,steam_?
                "4bb3717609543acf2586493d42d9bcf794acd11406edaa59d756e344ad99879b":
                "4bb3717609543acf2586493d42d9bcf794acd11406edaa59d756e344ad99879b",phase)) return false;
        if (!Guard::verify(select_,code,0x93d,steam_?
                "f26858b77d6fc47c0109c026452f4250043c404cc8bd2176290ebeca655e1189":
                "2272c8788e06c1033210da4b593eda46c54f01610cf7efdb05d8382f9eafbcf3",phase)) return false;
        if (!Guard::verify(process_,code,0x48c,steam_?
                "adb8d91719b9560f852a8a18276860c759c0fc0881d5669c651e26335b93d41c":
                "746f0540db86c1e8d0fdf364481ca7f18cdab37e0966c8e2cc447648a19887fb",phase)) return false;
        if (!Guard::verify(merge_,code,0x199,steam_?
                "37705255e6d337504b17e1c7b163a0cb57079042b29f374b311ac29610efcbf8":
                "3ede3bde310bd356ac793205c14e6fe258d6972b921ef595c89d9b084378f7d6",phase)) return false;
        if (!Guard::verify(eligibility_,code,0x1b3,steam_?
                "536aa12ed906557ad20eebffe07b76970fc85b796f2a6ead07cb951a193d01d9":
                "a266d10c519990bb648b934f36fb0c7c0f2014df964b031eb1907fa7794f509d",phase)) return false;
        if (!Guard::verify(demand_,code,0x2e8,steam_?
                "9e9873c6ec0a240e4c44c20cbbe61ef9fe43e1af5afc032a2c3b695403fff326":
                "9e9873c6ec0a240e4c44c20cbbe61ef9fe43e1af5afc032a2c3b695403fff326",phase) ||
            !Guard::verify(actual_,code,0x216,steam_?
                "a1d3cd7bb860996b3c1f27bd431e1f262470fec27b7ecbf39d2b618a296dde98":
                "8d5ed0e41745b96a0c7dab7dbccd61f666a586f61cdbce6f09e0b2affe94ec3e",phase) ||
            !Guard::verify(runtime_,code,0x7e,steam_?
                "34f79bc74ee81a1e13a083badc4a2ec9808ab87ad8573f32ab7c90501ad47a5a":
                "d8b85910edca3c9d7aecdf3ee5be710cbb38ba05dfad712cd2c3f0b45ee2022d",phase,Guard::Entry::Eleven)) return false;
        if (!Guard::verify(scan_,code,0xfd,steam_?
                "02d7f17e525415242aed10b85d12c8389e9a02d643e1fc4cd7260e20e4805351":
                "1db1df86b73b4a356148344edc504dd0cadb7609dff600700940d068375411b6",phase,Guard::Entry::Seven)) return false;
        if (!Guard::verify(materials_,code,0x1a4,steam_?
                "2b9988e0f76174348253e28dc6c9be79678aa2d75d3005608c035ede32dff1d3":
                "2094a29b3bf8667a6f9a9e57e09471b9681f3fe24ac99fc11d466c4b8551289d",phase)) return false;
        for (auto& hook:{getter_,configure_,sort_,select_,process_,merge_,eligibility_,demand_,actual_,runtime_,scan_,materials_}) {
            if (stage) {
                if (!stage->require(hook)) return false;
            } else if (std::none_of(registry.hooks().begin(),registry.hooks().end(),[&](const auto& h) {
                return h.target==hook.target && h.detour==hook.detour && h.original==hook.original &&
                       !h.guarded_before && h.guarded_after==hook.guarded_after && !strcmp(h.id,hook.id);
            })) return false;
        }
        for (auto& site:sites) {
            auto p=base_+(steam_?site.s:site.u);
            auto n=steam_?site.ns:site.nu;
            auto hash=steam_?site.hs:site.hu;
            if (p==spec_.target) {
                if (!Guard::verify(spec_,code,n,hash,phase,Guard::Entry::RelativeJump)) return false;
                if (stage) return stage->require(spec_);
                for (auto& h:registry.hooks())
                    if (h.target==spec_.target && h.detour==spec_.detour && h.original==spec_.original &&
                        !h.guarded_before && h.guarded_after==n && !strcmp(h.id,spec_.id)) return true;
                return false;
            }
            if (!Guard::verify({"dependency",p,nullptr,nullptr},code,n,hash,Phase::Original)) return false;
            if (!dependency(p,n)) return false;
        }
        return false;
    }
    bool prepare(HookRegistry& registry) const {
        auto stage=registry;
        if (!verify(registry,Phase::Original,&stage)) return false;
        registry=std::move(stage);
        return true;
    }
};
}
