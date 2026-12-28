#pragma once
#include "enum_sources_api.h"
#include "region_names.h"
#include "item_allocation_xml.h"
#include "free_area_trees.h"
#include "unique_types.h"
#include "module_parent_hooks.h"
#include <intrin.h>
#include <array>
#include <filesystem>
#include <mutex>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace nmb::enum_sources {
using Byte=unique_types::Byte;
using Plan=unique_types::Plan;
using Mod=anno1800::game::LoaderModSource;
using unique_types::read;
struct Source { std::string id; std::wstring root; };
using Sources=std::vector<Source>;
using Log=void(__cdecl*)(const char*);
using Dispatch=uint64_t(*)(const char*,const void*,uint32_t) noexcept;
inline Log logLine{};
inline Dispatch dispatch{};
inline std::optional<Plan> installed;

template<class C>
bool copyString(const Byte* src,std::basic_string<C>& value,size_t max,bool allowEmbeddedNull=false) {
    struct Field { Byte storage[16]; uint64_t size,capacity; } field{};
    if (!read(src,&field,sizeof field) || field.size>field.capacity || field.size>max) return false;
    const void* data=field.storage;
    if (field.capacity>=16/sizeof(C)) memcpy(&data,field.storage,sizeof data);
    else if(field.capacity!=16/sizeof(C)-1) return false;
    value.resize(static_cast<size_t>(field.size)+1);
    if (!data || !read(data,value.data(),value.size()*sizeof(C)) || value.back()) return false;
    value.pop_back();
    return allowEmbeddedNull || value.find(C{})==value.npos;
}

// Read only from the object accepted at A3B81. Selection copies passed as
// the other two arguments have already been consumed by the original.
inline bool capture(const Byte* object,Source& result,Log report,bool* skipped=nullptr,bool skipInvalidOwner=false) {
    if (skipped) *skipped=false;
    uintptr_t provider{};
    std::wstring path,sub;
    if (!object || !read(object+Mod::provider.offset,&provider,sizeof provider)) return false;
    if (provider) {
        if(skipped) *skipped=true;
        // A ZIP-backed +48 can look like a directory. Never resolve a
        // fallback from it, even when a sibling folder shares the name.
        std::string id;
        if (!copyString(object+Mod::idUtf8.offset,id,255) || id.empty() ||
            !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,id.c_str(),-1,nullptr,0)) id="<unknown>";
        for (char& ch:id) if (static_cast<unsigned char>(ch)<32 || ch==127 || ch=='"') ch='?';
        report(("enums.xml ModID=\""+id+"\" source=ZIP reason=archive source unsupported, skipping source").c_str());
        return false;
    }
    if (!copyString(object+Mod::pathWide.offset,path,32767) ||
        !copyString(object+Mod::subPathWide.offset,sub,32767)) return false;
    std::filesystem::path root(path),relative(sub);
    if (!root.is_absolute() || relative.has_root_path()) return false;
    for (const auto& part:relative) if (part==L"..") return false;
    if (!relative.empty()) root/=relative;
    result.root=root.native();
    if (result.root.size()>=32768) return false;

    // Only the enum collector can discard a known ineligible owner. Keep
    // native module selection strict and never classify a failed read as text.
    // Read through the terminator even for an oversized owner, within
    // the same bounded input size as paths. Embedded NUL is rejected below.
    if (!copyString(object+Mod::idUtf8.offset,result.id,skipInvalidOwner?32767:255,skipInvalidOwner))
        return false;
    bool invalidText=result.id.empty() || result.id.size()>255 ||
        !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,result.id.c_str(),-1,nullptr,0);
    for (unsigned char c:result.id) if (c<32 || c==127) invalidText=true;
    if (!invalidText) return true;
    if (skipInvalidOwner && skipped) {
        *skipped=true;
        report("enums.xml source=filesystem reason=invalid ModID, skipping source");
    }
    return false;
}

using AllocationTable=std::shared_ptr<const item_allocation::Names>;
using FreeAreaTable=std::shared_ptr<const free_area::Names>;
using TreeRows=std::shared_ptr<free_area::Trees::Pass>;

struct Pass {
    // Even empty prefixes require their matching archive callbacks.
    // Reject a mismatch before STAGE can append process-wide names.
    std::optional<region::RegionTable> regions;
    std::optional<AllocationTable> items;
    std::optional<FreeAreaTable> trees;
private:
    // Only the optional FreeAreaType path has a Region companion pass.
    // The receipt and its pass change together under the same loader lock.
    TreeRows treeRows_;
public:
    TreeRows treeRows() {
        std::lock_guard guard(lock);
        return receipt?treeRows_:nullptr;
    }
    std::mutex lock;
    Sources selected;
    DWORD collecting{};
    bool ready{},invalid{};
    uint64_t epoch{},outstanding{};
    // Worker callbacks only test an already captured receipt. Keep the
    // loader lock for operations that also read or modify the tables.
    std::atomic<uint64_t> receipt{};
    // A saved world can arrive without either loader sort in this
    // process. Never substitute an empty selection for a real pass,
    // including one which started but failed or has not yet finished.
    uint64_t claimRestore() {
        std::lock_guard guard(lock);
        if (epoch || receipt || outstanding || collecting || ready || invalid || !selected.empty()) return 0;
        outstanding=++epoch;
        return outstanding;
    }
    void begin() {
        std::lock_guard guard(lock);
        receipt=outstanding=0;
        regions.reset();
        items.reset();
        trees.reset();
        if(treeRows_) treeRows_->close();
        treeRows_.reset();
        invalid=collecting!=0 || epoch==UINT64_MAX;
        if (epoch!=UINT64_MAX) ++epoch;
        collecting=GetCurrentThreadId();
        selected.clear();
        ready=false;
    }
    // A final acceptance or closing sort without an opening sort is
    // evidence of an incomplete selection, even during a cold restore.
    // Only begin() can retire a published world. Otherwise a stray
    // notification would detach its writer from the saved directory.
private:
    void orphaned() {
        if (receipt) return;
        outstanding=0;
        invalid=true;
        ready=false;
        selected.clear();
    }
public:
    void add(const Byte* mod,Log report) {
        std::lock_guard guard(lock);
        if (!collecting) { orphaned(); return; }
        if (invalid) return;
        if (collecting!=GetCurrentThreadId()) { invalid=true; return; }
        Source item;
        bool skipped=false;
        if (!capture(mod,item,report,&skipped,true)) {
            if (!skipped) { invalid=true; report("enums.xml: could not read selected mod source"); }
            return;
        }
        selected.push_back(std::move(item));
    }
    void finish() {
        std::lock_guard guard(lock);
        if (!collecting) { orphaned(); return; }
        ready=!invalid && collecting==GetCurrentThreadId();
        collecting=0;
    }
    bool take(Sources& out,uint64_t* token=nullptr) {
        std::lock_guard guard(lock);
        if (!ready || collecting) return false;
        ready=false;
        if (token) *token=outstanding=epoch;
        out=std::move(selected);
        return true;
    }
    // The last sort is the publication deadline. A concurrent archive
    // exchange cannot retain this batch for a later, unrelated registry.
    bool takeForPublication(Sources& out,uint64_t& token,std::atomic_flag& busy,Log report) {
        if (busy.test_and_set()) {
            {
                std::lock_guard guard(lock);
                if (!ready) return false;
                ready=false;
                invalid=true;
                selected.clear();
            }
            report("enum sources rejected overlapping publication at loader deadline");
            return false;
        }
        try {
            if (take(out,&token)) return true;
        } catch (...) { busy.clear(); throw; }
        busy.clear();
        return false;
    }
    void complete(uint64_t token,uint64_t sequence,const region::RegionTable* trial=nullptr,
                  const AllocationTable* allocations=nullptr,const FreeAreaTable* freeAreas=nullptr,
                  TreeRows rows={}) {
        std::lock_guard guard(lock);
        if (token && token==outstanding && !invalid && !collecting && !ready) {
            if ((freeAreas && !allocations) || (allocations && !trial) ||
                (trial && trial->count>trial->rows.size())) sequence=0;
            if (bool(rows)!=bool(freeAreas && *freeAreas) ||
                (rows && rows->definitions()!=*freeAreas)) sequence=0;
            if (sequence) treeRows_=std::move(rows);
            if (sequence && trial) regions.emplace(*trial);
            if (sequence && allocations) items.emplace(*allocations);
            if (sequence && freeAreas) trees.emplace(*freeAreas);
            receipt=sequence;
            outstanding=0;
        }
    }
    uint64_t publishedFor(const region::RegionTable* trial,const AllocationTable* allocations,
                          const FreeAreaTable* freeAreas=nullptr) {
        std::lock_guard guard(lock);
        if (!receipt || bool(trial)!=regions.has_value() || bool(allocations)!=items.has_value() ||
            bool(freeAreas)!=trees.has_value()) return 0;
        // Item and tree names are immutable. Region rows are a mutable caller-owned prefix.
        if (freeAreas && *freeAreas!=*trees) return 0;
        if (allocations && *allocations!=*items) return 0;
        if (trial && (trial->count!=regions->count || !regions->matchesPrefix(*trial))) return 0;
        return receipt;
    }
    uint64_t published() {
        std::lock_guard guard(lock);
        return receipt;
    }
};
// Private six-category loader. Configure once before delivery. Only the
// publication owner changes the immutable process prefix under running.
// A retained prefix by itself never authorizes XML or archive access.
struct Catalog {
    region::RegionTable regions;
    AllocationTable items;
    FreeAreaTable trees;
    uint32_t sourceMode{};
    bool fixed{};
    std::string menuModule; // Native record key only, never a content mod claim.

    // The catalog lives for the process. Each asset reload gets a fresh
    // tree pass so property addresses can never cross registry generations.
    static std::shared_ptr<Catalog> makeFixed(Byte* base,bool steam,uint32_t mode) {
        if (!base || mode<NMB_SOURCE_SOCKETS || mode>NMB_SOURCE_SOCKETS_TREES_ITEMS) return {};
        auto result=std::make_shared<Catalog>();
        using Table=item_allocation::Names;
        if (NmbSourceHasItems(mode)) {
            result->items=Table::fixedAllocations(base,steam);
            if (!result->items) return {};
        }
        result->items=Table::fixedGroups(base,steam,Table::fixedExclusiveLimit,Table::overlapLimit,result->items);
        if (!result->items) return {};
        if (NmbSourceHasTrees(mode)) {
            result->trees=free_area::Names::fixed(base,steam);
            if (!result->trees) return {};
        }
        result->sourceMode=mode;
        result->fixed=true;
        return result;
    }
};
inline std::atomic<std::shared_ptr<const Catalog>> catalog{};
inline Pass pass;
inline std::atomic<bool> enabled{false};
inline bool selectionActive(uint64_t expected) noexcept {
    return expected && enabled.load(std::memory_order_acquire) && pass.receipt.load()==expected;
}
inline std::shared_ptr<const Catalog> publishedCatalog() {
    if (!enabled.load(std::memory_order_acquire)) return {};
    auto current=catalog.load();
    if (!current || !pass.publishedFor(&current->regions,&current->items,&current->trees)) return {};
    // Selection may have changed between the pointer and receipt reads.
    return catalog.load()==current ? current : nullptr;
}

// Called only inside the existing Place callback gate. Never keep a loader
// mutex across a game call or combine a new receipt with an older property.
inline uint32_t extraPlanter(uint16_t type,const Byte* (*regionProperty)()) noexcept {
    if (!enabled.load(std::memory_order_acquire) || type<free_area::Names::first || type>UINT8_MAX) return 0;
    auto rows=pass.treeRows();
    if (!rows || type>=free_area::Names::first+rows->names()->tail().size()) return 0;
    auto property=regionProperty();
    if (!property || !enabled.load(std::memory_order_acquire) || pass.treeRows()!=rows) return 0;
    auto table=rows->find(property);
    if (!table) return 0;
    auto entry=table->row(type);
    return entry?entry->guid:0;
}
inline std::atomic_flag running{};
struct Request {
    const Sources& sources;
    const Plan& plan;
    std::array<NmbEnumAddition,unique_types::maxCount> rows{};
    uint32_t size{};
    bool submitted{},invalid{},restoreOnly{};
    region::RegionTable* trial{};
    bool regionsSubmitted{},allocationsEnabled{},allocationsSubmitted{};
    AllocationTable allocations;
    bool freeAreasEnabled{},freeAreasSubmitted{};
    FreeAreaTable freeAreas;
    bool overlapsEnabled{},overlapsSubmitted{};
    bool exclusivesEnabled{},exclusivesSubmitted{};
    AllocationTable original;
    uint32_t sourceMode{};
};
inline thread_local Request* current{};
inline int __cdecl source(uint32_t index,char* id,uint32_t bytes,wchar_t* root,uint32_t chars) {
    if (!current || !id || !root || index>=current->sources.size()) return 0;
    const auto& row=current->sources[index];
    if (row.id.size()>=bytes || row.root.size()>=chars) return 0;
    memcpy(id,row.id.c_str(),row.id.size()+1);
    memcpy(root,row.root.c_str(),(row.root.size()+1)*sizeof(wchar_t));
    return 1;
}
inline int __cdecl entry(uint32_t index,NmbEnumAddition* out) {
    if (!current || !out || index>=current->plan.count) return 0;
    const auto& table=*current->plan.table;
    const char* text{};
    if (!read(&table.text[index],&text,sizeof text) || !text) return 0;
    for (size_t n=0;;++n) {
        if (n==sizeof out->name || !read(text+n,out->name+n,1)) return 0;
        if (!out->name[n]) break;
    }
    out->id=table.id[index];
    return 1;
}
inline constexpr unsigned firstUniqueId=67;
inline int __cdecl submit(const NmbEnumAddition* rows,uint32_t count) {
    if(!current) return 0;
    auto& r=*current;
    if (r.submitted || (r.freeAreasEnabled && !r.freeAreasSubmitted) ||
        (r.overlapsEnabled && !r.overlapsSubmitted) || (r.exclusivesEnabled && !r.exclusivesSubmitted) ||
        (r.restoreOnly && count) ||
        count>unsigned(unique_types::maxCount-r.plan.count) ||
        (count && (!rows || !read(rows,r.rows.data(),count*sizeof(*rows))))) {
        r.invalid=true;
        return 0;
    }
    // Loader and archive restoration share this boundary. Neither may
    // assign a stock ID or reclaim the two former demo IDs.
    for (uint32_t i=0;i<count;++i) if (r.rows[i].id<firstUniqueId) {
        r.invalid=true;
        return 0;
    }
    r.size=count;
    r.submitted=true;
    return 1;
}

inline int __cdecl regionEntry(uint32_t index,NmbRegionAddition* out) {
    if (!current || !current->trial || current->regionsSubmitted || !out || index>=current->trial->count) return 0;
    *out=current->trial->rows[index];
    return 1;
}
inline int __cdecl regionSubmit(const NmbRegionAddition* rows,uint32_t count) {
    if (!current) return 0;
    auto& r=*current;
    if (!r.trial || r.regionsSubmitted || r.submitted || ((r.restoreOnly || r.sourceMode) && count) ||
        !r.trial->append(rows,count)) {
        r.invalid=true;
        return 0;
    }
    r.regionsSubmitted=true;
    return 1;
}
inline int __cdecl allocationEntry(uint32_t index,NmbItemAllocationAddition* out) {
    if (!current || !current->allocations || current->allocationsSubmitted || !out ||
        index>=current->allocations->rows().size()) return 0;
    *out=current->allocations->rows()[index];
    return 1;
}
inline int __cdecl allocationSubmit(const NmbItemAllocationAddition* rows,uint32_t count) noexcept {
    if (!current) return 0;
    auto& r=*current;
    auto reject=[&]{r.invalid=true;return 0;};
    if (!r.allocationsEnabled || r.allocationsSubmitted || !r.regionsSubmitted ||
        r.submitted || ((r.restoreOnly || !NmbSourceHasItems(r.sourceMode)) && count) || bool(rows)!=bool(count)) return reject();
    auto old=r.allocations?r.allocations->rows():std::span<const NmbItemAllocationAddition>{};
    if (count>21-old.size()) return reject();
    if (count) {
        try {
            std::array<NmbItemAllocationAddition,21> combined{};
            std::copy(old.begin(),old.end(),combined.begin());
            if (!read(rows,combined.data()+old.size(),count*sizeof(*rows))) return reject();
            auto next=item_allocation::Names::create(r.plan.base,r.plan.l.registry==unique_types::steamLayout.registry,
                std::span(combined).first(old.size()+count));
            if (!next) return reject();
            r.allocations=std::move(next);
        } catch (...) {return reject();}
    }
    r.allocationsSubmitted=true;
    return 1;
}
template<class Row> struct SocketGroup {
    using Names=item_allocation::Names;
    static constexpr bool exclusive=std::is_same_v<Row,NmbExclusiveAddition>;
    static_assert(exclusive || std::is_same_v<Row,NmbOverlapAddition>);
    static constexpr size_t first=exclusive?Names::exclusiveFirst:Names::overlapFirst;
    static constexpr size_t firstId=exclusive?Names::exclusiveFirstId:Names::overlapFirst;
    static auto prefix(const Request& r) {
        if (!r.original) return std::span<const item_allocation::Overlap>{};
        return exclusive?r.original->exclusive():r.original->overlap();
    }
    static bool enabledFor(const Request& r) {
        return exclusive?r.exclusivesEnabled:r.overlapsEnabled;
    }
    static bool& submitted(Request& r) {
        return exclusive?r.exclusivesSubmitted:r.overlapsSubmitted;
    }
    static int __cdecl entry(uint32_t index,Row* out) {
        if (!current || !enabledFor(*current) || !out || submitted(*current)) return 0;
        auto old=prefix(*current);
        if (index>=old.size()) return 0;
        const auto& row=old[index];
        *out={};
        memcpy(out->owner,row.owner.c_str(),row.owner.size()+1);
        memcpy(out->name,row.name.c_str(),row.name.size()+1);
        out->ordinal=static_cast<uint16_t>(first+index);
        out->id=static_cast<uint16_t>(firstId+index);
        return 1;
    }
    static int __cdecl submit(const Row* rows,uint32_t count) noexcept {
        if (!current) return 0;
        auto& r=*current;
        auto reject=[&]{r.invalid=true;return 0;};
        if (!enabledFor(r) || submitted(r) || !(exclusive?r.overlapsSubmitted:r.freeAreasSubmitted) ||
            r.submitted || (r.restoreOnly && count) || bool(rows)!=bool(count)) return reject();
        const auto old=prefix(r);
        if (old.size()>UINT16_MAX-firstId || count>UINT16_MAX-firstId-old.size()) return reject();
        // An earlier append can rebuild the shared table. Restore a
        // passive prefix even when its provider has since disappeared.
        if (count || (!old.empty() && r.original!=r.allocations)) {
            try {
                std::vector<item_allocation::Overlap> combined(old.begin(),old.end());
                combined.reserve(old.size()+count);
                for (uint32_t i=0;i<count;++i) {
                    Row row{};
                    if (!read(rows+i,&row,sizeof row) || !memchr(row.owner,0,sizeof row.owner) ||
                        !memchr(row.name,0,sizeof row.name) || row.id!=firstId+combined.size() ||
                        row.ordinal!=first+combined.size()) return reject();
                    combined.push_back({row.owner,row.name});
                }
                const bool isSteam=r.plan.l.registry==unique_types::steamLayout.registry;
                auto base=r.allocations;
                if (base && !(exclusive?base->exclusive():base->overlap()).empty()) {
                    auto allocRows=base->rows();
                    base=allocRows.empty()?nullptr:Names::create(r.plan.base,isSteam,allocRows);
                    if (!allocRows.empty() && !base) return reject();
                    if constexpr(exclusive) {
                        auto radii=r.allocations->overlap();
                        if (!radii.empty()) {
                            base=Names::withOverlap(r.plan.base,isSteam,base,radii);
                            if (!base) return reject();
                        }
                    }
                }
                auto next=exclusive?Names::withExclusive(r.plan.base,isSteam,base,combined)
                                   :Names::withOverlap(r.plan.base,isSteam,base,combined);
                if (!next) return reject();
                r.allocations=std::move(next);
            } catch (...) {return reject();}
        }
        submitted(r)=true;
        return 1;
    }
};
using RadiusGroup=SocketGroup<NmbOverlapAddition>;
using ExclusiveGroup=SocketGroup<NmbExclusiveAddition>;
inline int __cdecl freeAreaEntry(uint32_t index,NmbFreeAreaAddition* out) {
    if (!current || !current->freeAreas || current->freeAreasSubmitted || !out ||
        index>=current->freeAreas->tail().size()) return 0;
    const auto& row=current->freeAreas->tail()[index];
    *out={};
    memcpy(out->owner,row.owner.c_str(),row.owner.size()+1);
    memcpy(out->name,row.name.c_str(),row.name.size()+1);
    out->id=static_cast<uint16_t>(21+index);
    out->ordinal=static_cast<uint16_t>(free_area::Names::first+index);
    return 1;
}
inline int __cdecl freeAreaSubmit(const NmbFreeAreaAddition* rows,uint32_t count) noexcept {
    if (!current) return 0;
    auto& r=*current;
    auto reject=[&]{r.invalid=true;return 0;};
    if (!r.freeAreasEnabled || r.freeAreasSubmitted || !r.allocationsSubmitted ||
        r.submitted || ((r.restoreOnly || !NmbSourceHasTrees(r.sourceMode)) && count) || bool(rows)!=bool(count)) return reject();
    const auto old=r.freeAreas?r.freeAreas->tail():std::span<const free_area::Entry>{};
    if (count>free_area::Names::limit-old.size()) return reject();
    if (count) {
        try {
            std::vector<free_area::Entry> combined;
            combined.reserve(old.size()+count);
            for (const auto& prior:old) combined.push_back(prior);
            for (uint32_t i=0;i<count;++i) {
                NmbFreeAreaAddition row{};
                if (!read(rows+i,&row,sizeof row) || row.id!=21+combined.size() ||
                    row.ordinal!=free_area::Names::first+combined.size() ||
                    !memchr(row.owner,0,sizeof row.owner) || !memchr(row.name,0,sizeof row.name)) return reject();
                combined.push_back({row.owner,row.name});
            }
            auto next=free_area::Names::create(r.plan.base,r.plan.l.registry==unique_types::steamLayout.registry,combined);
            if (!next) return reject();
            r.freeAreas=std::move(next);
        } catch (...) {return reject();}
    }
    r.freeAreasSubmitted=true;
    return 1;
}
inline uint64_t publish(Sources& selected,Plan& plan,uintptr_t registry,region::RegionTable* trial=nullptr,
                        bool restoreOnly=false,AllocationTable* allocations=nullptr,
                        FreeAreaTable* freeAreas=nullptr,TreeRows* pending=nullptr,bool overlapTrial=false,
                        bool exclusiveTrial=false,uint32_t sourceMode=NMB_SOURCE_ALL) noexcept {
    if (sourceMode>NMB_SOURCE_SOCKETS_TREES_ITEMS) return 0;
    if (sourceMode && (!exclusiveTrial || !trial || trial->count || !freeAreas ||
        (!NmbSourceHasTrees(sourceMode) && *freeAreas) ||
        !allocations || (!NmbSourceHasItems(sourceMode) && *allocations && !(*allocations)->rows().empty()))) return 0;
    if ((exclusiveTrial && !overlapTrial) || (overlapTrial && !freeAreas) ||
        (!exclusiveTrial && allocations && *allocations && !(*allocations)->exclusive().empty()) ||
        (!overlapTrial && allocations && *allocations && !(*allocations)->overlap().empty())) return 0;
    if ((freeAreas && !pending) || (pending && *pending)) return 0;
    // A cold restore may request all categories, but cannot supply
    // asset tables or publish new claims before decoding the owner record.
    if ((freeAreas && !allocations) || (allocations && !trial) || (restoreOnly && (!selected.empty() ||
        (trial && trial->count) || (allocations && *allocations) || (freeAreas && *freeAreas)))) return 0;
    if(!plan.matches() || !unique_types::registryMatches(plan.base,plan.l,registry)) { logLine("enum source table integrity check failed"); return 0; }
    Request request{selected,plan};
    request.restoreOnly=restoreOnly;
    request.sourceMode=sourceMode;
    const NmbEnumSources payload{sizeof(NmbEnumSources),NMB_ENUM_SOURCES_VERSION,
        static_cast<uint32_t>(selected.size()),plan.count,unique_types::maxCount,source,entry,submit};
    std::unique_ptr<region::RegionTable> staged;
    NmbRegionSources extended{payload,1,0,regionEntry,regionSubmit};
    if (trial) {
        if (trial->count>trial->rows.size()) return 0;
        staged.reset(new(std::nothrow) region::RegionTable(*trial));
        if (!staged) return 0;
        request.trial=staged.get();
        extended.base.size=sizeof extended;
        extended.regions=trial->count;
    }
    NmbAllocationSources combined{extended,1,0,allocationEntry,allocationSubmit};
    if (allocations) {
        request.allocationsEnabled=true;
        request.allocations=*allocations;
        if (request.allocations) {
            if (request.allocations->image()!=plan.base ||
                request.allocations->steam()!=(plan.l.registry==unique_types::steamLayout.registry)) return 0;
            combined.allocations=static_cast<uint32_t>(request.allocations->rows().size());
        }
        combined.regional.base.size=sizeof combined;
    }
    NmbFreeAreaSources extendedTrees{combined,1,0,freeAreaEntry,freeAreaSubmit};
    if (freeAreas) {
        request.freeAreasEnabled=true;
        request.freeAreas=*freeAreas;
        if (request.freeAreas) {
            if (request.freeAreas->image()!=plan.base ||
                request.freeAreas->steam()!=(plan.l.registry==unique_types::steamLayout.registry)) return 0;
            extendedTrees.free_areas=static_cast<uint32_t>(request.freeAreas->tail().size());
        }
        extendedTrees.combined.regional.base.size=sizeof extendedTrees;
    }
    NmbOverlapSources fifth{extendedTrees,1,0,RadiusGroup::entry,RadiusGroup::submit};
    if (overlapTrial) {
        request.overlapsEnabled=true;
        request.original=request.allocations;
        if (request.original) fifth.overlaps=static_cast<uint32_t>(request.original->overlap().size());
        fifth.fourth.combined.regional.base.size=sizeof fifth;
    }
    NmbExclusiveSources sixth{fifth,1,0,ExclusiveGroup::entry,ExclusiveGroup::submit,sourceMode};
    if (exclusiveTrial) {
        request.exclusivesEnabled=true;
        if (request.original) sixth.exclusives=static_cast<uint32_t>(request.original->exclusive().size());
        sixth.fifth.fourth.combined.regional.base.size=sizeof sixth;
    }
    current=&request;
    const auto sequence=exclusiveTrial ? dispatch(NMB_CAP_ENUM_SOURCES,&sixth,sizeof sixth)
        : overlapTrial ? dispatch(NMB_CAP_ENUM_SOURCES,&fifth,sizeof fifth)
        : freeAreas ? dispatch(NMB_CAP_ENUM_SOURCES,&extendedTrees,sizeof extendedTrees)
        : allocations ? dispatch(NMB_CAP_ENUM_SOURCES,&combined,sizeof combined)
        : trial ? dispatch(NMB_CAP_ENUM_SOURCES,&extended,sizeof extended)
                : dispatch(NMB_CAP_ENUM_SOURCES,&payload,sizeof payload);
    current=nullptr;
    if (!sequence || request.invalid || !request.submitted || (trial && !request.regionsSubmitted) ||
        (allocations && !request.allocationsSubmitted) || (freeAreas && !request.freeAreasSubmitted) ||
        (overlapTrial && !request.overlapsSubmitted) || (exclusiveTrial && !request.exclusivesSubmitted)) {
        logLine("enum source proposal rejected or absent");
        return 0;
    }
    // Prepare the property owner before any offered category is
    // committed. Pass::complete only moves it into the matching receipt.
    TreeRows rows;
    if (request.freeAreas) {
        try { rows=std::make_shared<free_area::Trees::Pass>(request.freeAreas); }
        catch (const std::bad_alloc&) { logLine("FreeAreaType: cannot allocate loading pass"); return 0; }
    }
    if (!request.size) {
        const bool ok=plan.matches() && unique_types::registryMatches(plan.base,plan.l,registry);
        logLine(ok ? (sourceMode ? "enum sources verified, socket catalog staged, no new UniqueType entries" :
                      "enum sources verified, no new entries") : "enum table integrity failed");
        if (ok && trial) *trial=*staged;
        if (ok && allocations) *allocations=std::move(request.allocations);
        if (ok && freeAreas) *freeAreas=std::move(request.freeAreas);
        if (ok && pending) *pending=std::move(rows);
        return ok ? sequence : 0;
    }
    unique_types::Addition tail[unique_types::maxCount]{};
    for (unsigned i=0;i<request.size;++i) tail[i]={request.rows[i].name,request.rows[i].id};
    if (!plan.extend({tail,request.size},registry)) {
        if(!plan.restored) enabled.store(false);
        logLine(plan.restored ? "enum extension failed preflight or rolled back" :
            "enum extension integrity failure, further requests disabled, restart required");
        return 0;
    }
    if (trial) *trial=*staged;
    if (allocations) *allocations=std::move(request.allocations);
    if (freeAreas) *freeAreas=std::move(request.freeAreas);
    if (pending) *pending=std::move(rows);
    module_parent::typeCount.store(plan.count,std::memory_order_release);
    logLine("enum sources published before modded ToolOne worker");
    return sequence;
}

// Restore saved identities using the same module and verified physical
// prefix as normal. No filesystem discovery, new claims or fabricated
// receipt. The two-phase archive exchange can restore saved rows later.
inline uint64_t restoreSources(Pass& state,Plan& plan,uintptr_t registry,
                               region::RegionTable* trial=nullptr,AllocationTable* allocations=nullptr,
                               FreeAreaTable* freeAreas=nullptr,bool overlapTrial=false,bool exclusiveTrial=false,
                               uint32_t sourceMode=NMB_SOURCE_ALL) {
    if (sourceMode>NMB_SOURCE_SOCKETS_TREES_ITEMS || (sourceMode && !exclusiveTrial)) return 0;
    if ((exclusiveTrial && !overlapTrial) || (overlapTrial && !freeAreas)) return 0;
    if ((trial && trial->count) || (allocations && (!trial || *allocations)) ||
        (freeAreas && (!allocations || *freeAreas))) return 0;
    if (!enabled.load() || !dispatch || !logLine || current || running.test_and_set()) return 0;
    struct Exit { ~Exit(){ running.clear(); } } exit;
    if (!plan.written || !plan.restored || !plan.matches() ||
        !unique_types::registryMatches(plan.base,plan.l,registry)) return 0;
    const auto token=state.claimRestore();
    if (!token) return 0;
    Sources empty;
    TreeRows pending;
    const auto sequence=publish(empty,plan,registry,trial,true,allocations,freeAreas,&pending,overlapTrial,exclusiveTrial,sourceMode);
    state.complete(token,enabled.load()?sequence:0,trial,allocations,freeAreas,std::move(pending));
    if (!sequence || state.published()!=sequence) return 0;
    logLine("enum archive restoring saved definitions without a loader selection");
    return sequence;
}

// Separate the signed-in loader thread from the cache worker. The second
// sort only closes collection. Its contents are never imported.
inline void (*sortOriginal)(void*,void*){};
inline unsigned char (*filterOriginal)(Byte*,void*,void*){};

inline Byte* image{};

// Second consumer of the same two hooks: native modules inside mods.
enum class Stage { begin, accepted, finish };
inline std::atomic<void(*)(Stage,const Byte*) noexcept> observer{};

// Publish before the first ToolOne pass, including launches with no
// modded reload. A later sort invalidates all property addresses.
inline bool publishFixed(uint64_t token,const std::shared_ptr<const Catalog>& table,uintptr_t registry) {
    if (!token || !table || !table->fixed || (table->regions.count && !table->regions.isFixed()) ||
        !installed || !installed->written ||
        installed->base!=image || installed->count!=unique_types::maxCount || !installed->matches()) return false;
    TreeRows rows;
    if (table->trees) rows=std::make_shared<free_area::Trees::Pass>(table->trees);
    if (!unique_types::registryMatches(image,installed->l,registry) || catalog.load()!=table) return false;
    pass.complete(token,token,&table->regions,&table->items,&table->trees,std::move(rows));
    return pass.published()==token;
}

inline void finishSelection() {
    pass.finish();
    Sources selected;
    uintptr_t registry{};
    uint64_t token{};
    if (!pass.takeForPublication(selected,token,running,logLine)) return;
    struct Exit { ~Exit(){ running.clear(); } } exit;
    uint64_t sequence{};
    if (installed && installed->written && installed->restored &&
        read(image+installed->l.registry,&registry,sizeof registry) && registry) {
        if (auto prior=catalog.load()) {
            if (prior->fixed) {
                if (!selected.empty() || !enabled.load() || !publishFixed(token,prior,registry))
                    pass.complete(token,0);
                return;
            }
            auto next=std::make_shared<Catalog>(*prior);
            TreeRows pending;
            sequence=publish(selected,*installed,registry,&next->regions,false,
                             &next->items,&next->trees,&pending,true,true,next->sourceMode);
            // Keep the installed prefix even when another opening sort has
            // already retired this token. Never expose a superseded receipt.
            if (sequence) catalog.store(next);
            pass.complete(token,enabled.load()?sequence:0,&next->regions,&next->items,
                          &next->trees,std::move(pending));
            return;
        }
        sequence=publish(selected,*installed,registry);
    }
    pass.complete(token,sequence);
}

inline void sortHook(void* self,void* output) {
    auto ret=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(image);
    sortOriginal(self,output);
    auto error=GetLastError();
    if (const auto notify=observer.load(); notify && (ret==0xa65da || ret==0xa6b56))
        notify(ret==0xa65da ? Stage::begin : Stage::finish,nullptr);
    if (enabled.load()) {
        try {
            if (ret==0xa65da) {
                pass.begin();
            } else if (ret==0xa6b56) {
                // All selected sources are known before the loader schedules
                // the reload. Never delay the null-registry handoff itself.
                finishSelection();
            }
        } catch (...) { enabled=false; logLine("enum source collection disabled after exception"); }
    }
    SetLastError(error);
}
inline unsigned char filterHook(Byte* mod,void* a,void* b) {
    const bool final=_ReturnAddress()==image+0xa3b81;
    const auto result=filterOriginal(mod,a,b);
    auto error=GetLastError();
    if (const auto notify=observer.load(); notify && final && result) notify(Stage::accepted,mod);
    if (final && result && enabled.load()) {
        auto currentCatalog=catalog.load();
        if (currentCatalog && currentCatalog->fixed) {
            SetLastError(error);
            return result;
        }
        try { pass.add(mod,logLine); }
        catch (...) { enabled=false; logLine("enum source collection failed"); }
    }
    SetLastError(error);
    return result;
}
inline std::array<HookSpec,2> sites{};
inline std::array<unsigned,2> targets(bool steam) {
    return {steam ? 0x172160u : 0x1711e0u,0xb7400u};
}
inline bool direct(Byte* base,unsigned caller,unsigned target) {
    Byte code[5]{};
    if (!read(base+caller,code,sizeof code) || code[0]!=0xe8) return false;
    int32_t rel{};
    memcpy(&rel,code+1,4);
    return int64_t(caller)+5+rel==target;
}
// The two hooks alone, without the enum provider's own requirements.
inline bool prepareLoader(bool steam,Byte* base) {
    auto [sort,filter]=targets(steam);
    constexpr Byte sortBytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89,0x7c,0x24,0x20,0x55};
    constexpr Byte filterBytes[]{0x4c,0x8b,0xdc,0x4d,0x89,0x43,0x18,0x49,0x89,0x53,0x10,0x53,0x55,0x56,0x57,0x41};
    if (!base || !matches_bytes(base+sort,sortBytes) || !matches_bytes(base+filter,filterBytes) ||
        !direct(base,0xa65d5,sort) || !direct(base,0xa6b51,sort) ||
        !direct(base,0xa3b7c,filter) || !direct(base,0xa6a85,0xa3ac0)) return false;
    image=base;

    sites={{{"enum.loader.sort",base+sort,reinterpret_cast<void*>(&sortHook),reinterpret_cast<void**>(&sortOriginal)},
            {"enum.loader.filter",base+filter,reinterpret_cast<void*>(&filterHook),reinterpret_cast<void**>(&filterOriginal)}}};
    return true;
}
inline bool prepare(const char*,bool steam,Byte* base) {
    const unsigned cache=steam ? 0x203b760u : 0x2037db0u;
    const unsigned reload=steam ? 0xa67eff : 0xa645af;
    constexpr Byte cacheBytes[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x60,0x48};
    return base && matches_bytes(base+cache,cacheBytes) && direct(base,reload,cache) &&
        unique_types::early(base,unique_types::layout(steam)) && prepareLoader(steam,base);
}
inline std::span<const HookSpec> hooks(const char*) noexcept { return sites; }
} // namespace nmb::enum_sources
