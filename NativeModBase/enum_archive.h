#pragma once
#include "enum_archive_api.h"
#include "enum_sources.h"
#include "region_active_archive.h"
#include "save_data_meta.h"
#include <memory>

namespace nmb::enum_archive {
namespace src=enum_sources;
namespace sd=save_data;
constexpr unsigned first=unique_types::baseCount, firstId=src::firstUniqueId, limit=unique_types::maxCount;

// Private world-local mask projection. Unregistered bits have no identity.
// The XML catalog always retains its original, independently owned prefix.
struct AllocationProjection {
    src::AllocationTable names;
    std::array<NmbEnumRoute,21> routes{};
    uint32_t count{};
    std::optional<uint64_t> translate(uint64_t mask,bool reading) const noexcept {
        constexpr uint64_t stock=(uint64_t{1}<<43)-1;
        uint64_t mapped=mask&stock;
        mask&=~stock;
        for (uint32_t i=0;i<count && mask;++i) {
            const auto& row=routes[i];
            if (reading && !row.incoming) continue;
            const auto bit=uint64_t{1}<<(reading?row.saved_ordinal:row.process_ordinal);
            if (!(mask&bit)) continue;
            mask^=bit;
            mapped|=uint64_t{1}<<(reading?row.process_ordinal:row.saved_ordinal);
        }
        if (mask) return std::nullopt;
        return mapped;
    }
};

// A tile stores an ordinal, including zero. Use a wider sentinel so that
// even the final cell value FF can be distinguished from an absent route.
struct FreeAreaProjection {
    src::FreeAreaTable names,registered;
    const void* managerTable{};
    std::array<uint16_t,256> read{},write{};
    uint32_t count{};
    // Saved-only suffixes may extend names, but never the active XML table.
    bool permitsTree(const free_area::Trees::Pass& pass,uint16_t index) const noexcept {
        constexpr auto firstTree=free_area::Names::first;
        if (index<firstTree) return true;
        return registered && pass.names()==registered.get() && index-firstTree<registered->tail().size() &&
               index<write.size() && write[index]>=firstTree && write[index]<=UINT8_MAX;
    }
    FreeAreaProjection() {
        read.fill(UINT16_MAX);
        write.fill(UINT16_MAX);
        for (uint16_t i=0;i<free_area::Names::first;++i) read[i]=write[i]=i;
    }
    bool translate(std::span<const uint8_t,256> source,std::span<uint8_t,256> target,bool reading) const noexcept {
        const auto& lookup=reading?read:write;
        std::array<uint8_t,256> buffer;
        for (size_t i=0;i<buffer.size();++i) {
            const auto mapped=lookup[source[i]];
            if (mapped>UINT8_MAX) return false;
            buffer[i]=static_cast<uint8_t>(mapped);
        }
        std::copy(buffer.begin(),buffer.end(),target.begin());
        return true;
    }
};

using DifficultyValues=std::array<int16_t,NMB_FIXED_DIFFICULTY_COUNT>;
struct Directory {
    uint64_t generation{},receipt{};
    std::vector<uint8_t> envelope;
    std::array<NmbEnumRoute,limit-first> routes{};
    uint32_t count{};
    bool opaque{};
    std::string recordOwner;
    uintptr_t menuRegistry{}; // Identity only. Never dereference a retained asset registry.
    std::shared_ptr<const region::ArchiveProjection> regions;
    std::shared_ptr<const AllocationProjection> allocations;
    std::shared_ptr<const FreeAreaProjection> freeAreas;
    // Published with this world, independent of later menu snapshots.
    std::optional<DifficultyValues> difficulty;
    uint16_t incoming(uint16_t id) const noexcept {
        for (uint32_t i=0;i<count;++i)
            if (routes[i].incoming && routes[i].saved_id==id) return routes[i].process_ordinal;
        return UINT16_MAX;
    }
    uint16_t outgoing(uint16_t ordinal) const noexcept {
        for (uint32_t i=0;i<count;++i)
            if (routes[i].process_ordinal==ordinal) return routes[i].saved_id;
        return UINT16_MAX;
    }
};
using Lease=std::shared_ptr<const Directory>;

// As for the general save provider, an intact outer field can hold an
// unknown format. Retain the exact bytes without granting any translations.
inline Lease preserveField(const sd::MetaField& field,uint64_t generation,uint64_t receipt) {
    if (!receipt || !generation || field.status!=sd::FieldStatus::Present ||
        field.bytes.empty() || field.bytes.size()>sd::MaxEnvelopeBytes) return {};
    auto copy=std::make_shared<Directory>();
    copy->generation=generation;
    copy->receipt=receipt;
    copy->opaque=true;
    copy->envelope.assign(field.bytes.begin(),field.bytes.end());
    return copy;
}

struct Exchange {
    const sd::Record* input{};
    Directory& result;
    sd::Record output{1,{}};
    uint32_t registered{};
    bool copied{},submitted{},invalid{},editing{};
    const region::RegionTable* prefix{};
    bool regionReceived{},regionRecord{};
    src::AllocationTable items{};
    unsigned char* image{};
    bool steam{},allocationReceived{};
    src::FreeAreaTable trees{};
    bool freeAreaTrial{},freeAreaReceived{};
    int reject() noexcept { invalid=true; return 0; }
};
inline thread_local Exchange* current{};
inline int __cdecl copyRecord(void* out,uint32_t bytes) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if (x.copied || (x.input ? x.input->bytes.size()!=bytes || !out : bytes || out)) return x.reject();
    if (bytes) std::memcpy(out,x.input->bytes.data(),bytes);
    x.copied=true;
    return 1;
}
inline int __cdecl freezeRegions(uint32_t compatible,const NmbRegionAddition* table,uint32_t entries,
                                  const NmbEnumRoute* rows,uint32_t count) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if (!x.prefix || x.submitted || x.invalid || x.regionReceived || compatible>1 ||
        entries>24 || count>entries || bool(rows)!=bool(count) || bool(table)!=bool(entries)) return x.reject();
    x.regionReceived=true;
    if (!compatible) return !entries && x.input ? 1 : x.reject();
    if (entries<x.prefix->count) return x.reject();
    x.regionRecord=count!=0;
    region::RegionTable names;
    if (!names.append(table,entries) || !names.matchesPrefix(*x.prefix)) return x.reject();
    std::array<NmbEnumRoute,24> copy{};
    if (count && !unique_types::read(rows,copy.data(),count*sizeof(*rows))) return x.reject();
    auto routes=std::span(copy).first(count);
    auto active=region::ActiveRegions::make(routes,entries+8);
    if (!active || (!x.input && count && copy[0].incoming)) return x.reject();
    // An unpublished name is allowed only for a definition in this save.
    for (uint32_t i=x.prefix->count;i<entries;++i) {
        bool incoming=false;
        for (auto row:routes) if (row.process_ordinal==i+8 && row.incoming) incoming=true;
        if (!incoming) return x.reject();
    }
    try { x.result.regions=std::make_shared<region::ArchiveProjection>(region::ArchiveProjection{names,*active,x.prefix->count}); }
    catch (...) { return x.reject(); }
    return 1;
}
inline int __cdecl freezeAllocations(uint32_t compatible,const NmbItemAllocationAddition* table,
                                      uint32_t entries,const NmbEnumRoute* rows,uint32_t count) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if (!x.image || !x.regionReceived || x.submitted || x.invalid || x.allocationReceived ||
        compatible>1 || entries>21 || count>entries || bool(rows)!=bool(count) ||
        bool(table)!=bool(entries)) return x.reject();
    x.allocationReceived=true;
    if (!compatible) return !entries && x.input ? 1 : x.reject();
    const auto prefix=x.items?x.items->rows():std::span<const NmbItemAllocationAddition>{};
    if (entries<prefix.size()) return x.reject();
    try {
        auto result=std::make_shared<AllocationProjection>();
        if (entries) {
            result->names=item_allocation::Names::create(x.image,x.steam,{table,entries});
            if (!result->names) return x.reject();
            for (size_t i=0;i<prefix.size();++i) {
                const auto& a=prefix[i];
                const auto& b=result->names->rows()[i];
                if (a.id!=b.id || a.ordinal!=b.ordinal || strcmp(a.owner,b.owner) ||
                    strcmp(a.name,b.name)) return x.reject();
            }
        }
        if (count && !unique_types::read(rows,result->routes.data(),count*sizeof(*rows))) return x.reject();
        bool added=false;
        uint32_t incoming=0;
        for (uint32_t i=0;i<count;++i) {
            const auto& row=result->routes[i];
            if (row.saved_id<57 || row.saved_id==UINT16_MAX || row.saved_ordinal!=43+i ||
                row.process_ordinal<43 || row.process_ordinal>=43+entries || row.incoming>1 ||
                (row.incoming && (added || !x.input))) return x.reject();
            for (uint32_t j=0;j<i;++j)
                if (result->routes[j].saved_id==row.saved_id ||
                    result->routes[j].process_ordinal==row.process_ordinal) return x.reject();
            if (row.incoming) incoming|=1u<<(row.process_ordinal-43);
            else added=true;
        }
        // Only a prior definition may justify adding a world-only row.
        for (size_t i=prefix.size();i<entries;++i)
            if (!(incoming&(1u<<i))) return x.reject();
        result->count=count;
        x.result.allocations=std::move(result);
    } catch (...) { return x.reject(); }
    return 1;
}
inline int __cdecl freezeFreeAreas(uint32_t compatible,const NmbFreeAreaAddition* table,
                                   uint32_t entries,const NmbEnumRoute* rows,uint32_t count) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if (!x.freeAreaTrial || !x.allocationReceived || x.submitted || x.invalid || x.freeAreaReceived ||
        compatible>1 || entries>free_area::Names::limit || count>entries ||
        bool(rows)!=bool(count) || bool(table)!=bool(entries)) return x.reject();
    x.freeAreaReceived=true;
    if (!compatible) return !entries && x.input ? 1 : x.reject();
    const auto prefix=x.trees?x.trees->tail():std::span<const free_area::Entry>{};
    if (entries<prefix.size()) return x.reject();
    try {
        auto result=std::make_shared<FreeAreaProjection>();
        result->registered=x.trees;
        result->managerTable=x.image+(x.steam?0x50e98a8:0x50e6218);
        std::vector<free_area::Entry> names;
        names.reserve(entries);
        std::vector<NmbFreeAreaAddition> copy(entries);
        if (entries && !unique_types::read(table,copy.data(),entries*sizeof(*table))) return x.reject();
        for (uint32_t i=0;i<entries;++i) {
            const auto& row=copy[i];
            if (row.id!=21+i || row.ordinal!=20+i || !std::memchr(row.owner,0,sizeof row.owner) ||
                !std::memchr(row.name,0,sizeof row.name)) return x.reject();
            if (i<prefix.size() && (prefix[i].owner!=row.owner || prefix[i].name!=row.name)) return x.reject();
            names.push_back({row.owner,row.name});
        }
        if (entries==prefix.size()) result->names=x.trees;
        else {
            result->names=free_area::Names::create(x.image,x.steam,names);
            if (!result->names) return x.reject();
        }
        std::array<NmbEnumRoute,free_area::Names::limit> routes{};
        if (count && !unique_types::read(rows,routes.data(),count*sizeof(*rows))) return x.reject();
        bool added=false;
        for (uint32_t i=0;i<count;++i) {
            const auto& row=routes[i];
            if (row.saved_id<21 || row.saved_id==UINT16_MAX || row.saved_ordinal!=20+i ||
                row.process_ordinal<20 || row.process_ordinal>=20+entries || row.incoming>1 ||
                (row.incoming && (added || !x.input)) || result->write[row.process_ordinal]!=UINT16_MAX)
                return x.reject();
            for (uint32_t j=0;j<i;++j) if (routes[j].saved_id==row.saved_id) return x.reject();
            if (row.incoming) result->read[row.saved_ordinal]=row.process_ordinal;
            else added=true;
            result->write[row.process_ordinal]=row.saved_ordinal;
        }
        for (size_t i=prefix.size();i<entries;++i) {
            const auto index=result->write[20+i];
            if (index==UINT16_MAX || result->read[index]!=20+i) return x.reject();
        }
        result->count=count;
        x.result.freeAreas=std::move(result);
    } catch (...) { return x.reject(); }
    return 1;
}
inline int __cdecl freeze(const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) noexcept {
    if (!current) return 0;
    auto& x=*current;
    if ((x.freeAreaTrial && (!x.freeAreaReceived || (x.result.freeAreas && x.result.freeAreas->count && !bytes))) ||
        (x.image && (!x.allocationReceived || (x.result.allocations && x.result.allocations->count && !bytes))) ||
        (x.prefix && (!x.regionReceived || (x.regionRecord && !bytes))) ||
        (x.editing && (!x.copied || count || !bytes)) || x.submitted || bytes>NMB_ENUM_RECORD_LIMIT || count>limit-first ||
        bool(bytes)!=bool(data) || bool(count)!=bool(routes) || (!bytes && (x.input || count)) ||
        (count && !unique_types::read(routes,x.result.routes.data(),count*sizeof(*routes)))) return x.reject();
    bool added=false;
    for (uint32_t i=0;i<count;++i) {
        const auto& row=x.result.routes[i];
        // A conflicting owner also occupies a process slot. Until full,
        // even the skipped rows must therefore fit in the registered span.
        if ((x.input ? (row.saved_ordinal<first || row.saved_ordinal>=x.registered ||
                     (i && row.saved_ordinal<=x.result.routes[i-1].saved_ordinal) ||
                     (added && row.saved_ordinal!=x.result.routes[i-1].saved_ordinal+1))
                  : row.saved_ordinal!=first+i) || row.saved_id<firstId || row.saved_id==UINT16_MAX ||
            row.process_ordinal<first || row.process_ordinal>=x.registered || row.incoming>1 ||
            (row.incoming && (added || !x.input))) return x.reject();
        if (!row.incoming) added=true;
        for (uint32_t j=0;j<i;++j) {
            const auto& prev=x.result.routes[j];
            if (prev.saved_id==row.saved_id || prev.process_ordinal==row.process_ordinal) return x.reject();
        }
    }
    try { x.output.bytes.resize(bytes); } catch (...) { return x.reject(); }
    if (bytes && !unique_types::read(data,x.output.bytes.data(),bytes)) return x.reject();
    x.result.count=count;
    x.submitted=true;
    return 1;
}

// No worker retains an SDK callback or a borrowed byte span. After both
// phases the generation owner alone may authorize use of the resulting copy.
inline Lease prepareDirectory(const std::string& owner,uint64_t generation,const sd::MetaField& field,
                              src::Plan& plan,uintptr_t registry,src::Pass& pass,src::Dispatch dispatch,uint64_t expectedReceipt=0,
                              const region::RegionTable* trial=nullptr,const src::AllocationTable* items=nullptr,
                              const src::FreeAreaTable* trees=nullptr,uint32_t sourceMode=NMB_SOURCE_ALL) {
    if (sourceMode>NMB_SOURCE_SOCKETS_TREES_ITEMS) return {};
    if (sourceMode && (!trial || trial->count || !trees || (!NmbSourceHasTrees(sourceMode) && *trees) || !items ||
        (!NmbSourceHasItems(sourceMode) && *items && !(*items)->rows().empty()))) return {};
    if (trees && (!items || (*trees && ((*trees)->image()!=plan.base ||
        (*trees)->steam()!=(plan.l.registry==unique_types::steamLayout.registry))))) return {};
    if (items && (!trial || (*items && ((*items)->image()!=plan.base ||
        (*items)->steam()!=(plan.l.registry==unique_types::steamLayout.registry))))) return {};
    if (!generation || !dispatch || !ValidModuleId(owner) || current || src::current ||
        src::running.test_and_set()) return {};
    struct Exit {
        ~Exit(){ current=nullptr; src::current=nullptr; src::running.clear(); }
    } exit;
    auto receipt=pass.publishedFor(trial,items,trees);
    if (!receipt || (expectedReceipt && expectedReceipt!=receipt) || !plan.matches() || !unique_types::registryMatches(plan.base,plan.l,registry)) return {};
    sd::Records records;
    if (field.status==sd::FieldStatus::Present) {
        if (!sd::Decode(field.bytes,records)) return {};
    } else if (field.status!=sd::FieldStatus::Missing || !field.bytes.empty()) return {};
    auto it=records.find(owner);
    const auto* input=it==records.end()?nullptr:&it->second;
    if (input && (input->version!=1 || input->bytes.empty() || input->bytes.size()>NMB_ENUM_RECORD_LIMIT)) return {};
    auto result=std::make_shared<Directory>();
    result->recordOwner=owner;
    result->generation=generation;
    result->receipt=receipt;
    Exchange exchange{input,*result};
    if (items) exchange.items=*items;
    if (trees) exchange.trees=*trees;
    src::Sources empty;
    src::Request request{empty,plan};
    auto invoke=[&](uint32_t phase) {
        const bool stage=phase==NMB_ENUM_STAGE;
        exchange.registered=plan.count;
        NmbEnumArchive event{sizeof event,NMB_ENUM_ARCHIVE_VERSION,phase,plan.count,
            generation,receipt,input?input->version:0u,input?static_cast<uint32_t>(input->bytes.size()):0u,
            src::entry,stage?copyRecord:nullptr,stage?src::submit:nullptr,stage?nullptr:freeze};
        NmbRegionArchive extended{event,1,0,freezeRegions};
        const bool regional=trial && !stage;
        if (regional) {
            if (trial->count>trial->rows.size()) return false;
            extended.header.size=sizeof extended;
            extended.registered_regions=trial->count;
            exchange.prefix=trial;
        }
        NmbAllocationArchive combined{extended,1,0,freezeAllocations};
        const bool allocations=items && regional;
        if (allocations) {
            combined.regional.header.size=sizeof combined;
            combined.registered_allocations=exchange.items?static_cast<uint32_t>(exchange.items->rows().size()):0;
            exchange.image=plan.base;
            exchange.steam=plan.l.registry==unique_types::steamLayout.registry;
        }
        NmbFreeAreaArchive fourth{combined,1,0,freezeFreeAreas};
        const bool freeAreas=trees && allocations;
        if (freeAreas) {
            fourth.combined.regional.header.size=sizeof fourth;
            fourth.registered_free_areas=exchange.trees?static_cast<uint32_t>(exchange.trees->tail().size()):0;
            exchange.freeAreaTrial=true;
        }
        current=&exchange;
        src::current=&request;
        const auto ok=freeAreas ? dispatch(NMB_CAP_ENUM_ARCHIVE,&fourth,sizeof fourth)
                               : allocations ? dispatch(NMB_CAP_ENUM_ARCHIVE,&combined,sizeof combined)
                               : regional ? dispatch(NMB_CAP_ENUM_ARCHIVE,&extended,sizeof extended)
                               : dispatch(NMB_CAP_ENUM_ARCHIVE,&event,sizeof event);
        src::current=nullptr;
        current=nullptr;
        return ok && (!freeAreas || (exchange.freeAreaReceived && exchange.trees==*trees)) &&
            (!allocations || (exchange.allocationReceived && exchange.items==*items)) &&
            (!regional || exchange.regionReceived) && !exchange.invalid && !request.invalid &&
            pass.publishedFor(trial,items,trees)==receipt &&
            plan.matches() && unique_types::registryMatches(plan.base,plan.l,registry);
    };
    if (!invoke(NMB_ENUM_STAGE) || !exchange.copied || !request.submitted || exchange.submitted) return {};
    if (request.size) {
        unique_types::Addition tail[limit]{};
        for (uint32_t i=0;i<request.size;++i) tail[i]={request.rows[i].name,request.rows[i].id};
        if (!plan.extend({tail,request.size},registry)) {
            if (!plan.restored) src::enabled=false;
            return {};
        }
        module_parent::typeCount.store(plan.count,std::memory_order_release);
    }
    if (pass.published()!=receipt || !invoke(NMB_ENUM_CONFIRM) || !exchange.submitted) return {};
    // Validate saved-only rows through the same callbacks and keep their
    // encoded definitions. Never publish routes to unbound session readers.
    if (sourceMode) {
        result->regions.reset();
        if (!NmbSourceHasItems(sourceMode) || (result->allocations && !result->allocations->count))
            result->allocations.reset();
        // A stock-only world needs no grid callbacks. A saved-only route
        // still needs both directions even when no XML provider is present.
        if (!NmbSourceHasTrees(sourceMode) || (result->freeAreas && !result->freeAreas->count))
            result->freeAreas.reset();
    }
    if (!exchange.output.bytes.empty()) records.insert_or_assign(owner,std::move(exchange.output));
    if ((!records.empty() || field.status==sd::FieldStatus::Present) &&
        !sd::Encode(records,result->envelope)) return {};
    return result;
}
} // namespace nmb::enum_archive
