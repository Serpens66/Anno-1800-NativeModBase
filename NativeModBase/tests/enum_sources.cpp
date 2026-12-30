#include "offline_image.h"
#include "../profiles.h"
#define NMB_FIXED_REGION_TRIAL
#include "../enum_archive_live.h"
#include "../quest_archive.h"
#include "../region_menu_restore.h"
#include "../free_area_removal.h"
#include "../free_area_records.h"
#include "../festival_mask.h"
#include "../difficulty_record.h"
#include "../enum_archive_session_hooks.h"
#include "../enum_archive_session.h"
#include "../enum_archive_session_writer.h"
#include "../region_pins.h"
#include "../region_replacement_owners.h"
#include <latch>
#include "../region_active_archive.h"
#include <cstdio>
#include <thread>

#define VERIFY(x) do { if (!(x)) { std::printf("failure line %d\n",__LINE__); return __LINE__; } } while(false)

namespace es=nmb::enum_sources;
namespace {
unsigned logs{},mode{},calls{},reservedId{};
bool failed{};
std::string lastLog;
void __cdecl report(const char* line) { ++logs; lastLog=line; }
uint64_t receive(const char* id,const void* bytes,uint32_t size) noexcept {
    if (mode>=30 && mode<=38) {
        if (size!=sizeof(NmbExclusiveSources)) {failed=true;return 0;}
        auto& api=*static_cast<const NmbExclusiveSources*>(bytes);
        auto& trees=api.fifth.fourth;
        auto& items=trees.combined;
        auto& regions=items.regional;
        NmbRegionAddition north{"Creator","North",12,8};
        NmbItemAllocationAddition item{"Creator","North",57,43};
        NmbFreeAreaAddition tree{"Creator","North",21,nmb::free_area::Names::first};
        NmbOverlapAddition radius{"Creator","North",26,26};
        NmbExclusiveAddition group{"Creator","North",85,80};
        if (api.source_mode!=(mode>=35?NMB_SOURCE_SOCKETS_TREES:NMB_SOURCE_SOCKETS) ||
            regions.regions || items.allocations || trees.free_areas!=unsigned(mode==38) ||
            api.exclusives!=unsigned(mode==34 || mode==38) || api.fifth.overlaps!=api.exclusives) failed=true;
        // A subscriber cannot recover a forbidden proposal by retrying
        // with the mandatory empty tail in the same transaction.
        if ((mode==30 || mode==35) && regions.region_submit(&north,1)) failed=true;
        if (!regions.region_submit(nullptr,0)) failed=true;
        if ((mode==31 || mode==36) && items.allocation_submit(&item,1)) failed=true;
        if (!items.allocation_submit(nullptr,0)) failed=true;
        if (mode==32 && trees.free_area_submit(&tree,1)) failed=true;
        if (!trees.free_area_submit(mode>=35 && mode<=37?&tree:nullptr,mode>=35 && mode<=37) ||
            !api.fifth.overlap_submit(api.exclusives?nullptr:&radius,!api.exclusives) ||
            !api.exclusive_submit(api.exclusives?nullptr:&group,!api.exclusives) ||
            !regions.base.submit(nullptr,0)) failed=true;
        return 702;
    }
    if (mode>=16) {
        if (size!=sizeof(NmbAllocationSources)) {failed=true;return 0;}
        auto& api=*static_cast<const NmbAllocationSources*>(bytes);
        NmbRegionAddition north{"Creator","North",12,8};
        NmbEnumAddition unique{"North",68};
        std::array<NmbItemAllocationAddition,22> rows{};
        for (unsigned i=0;i<rows.size();++i) {
            rows[i]={"Creator","North",uint16_t(57+i),uint16_t(43+i)};
            if (i) sprintf_s(rows[i].name,"North%u",i);
        }
        if (api.allocations || api.regional.regions || !api.regional.region_submit(&north,1)) failed=true;
        const auto* data=mode==16?reinterpret_cast<const NmbItemAllocationAddition*>(1):rows.data();
        if (bool(api.allocation_submit(data,mode==17?22:21))!=(mode>=18)) failed=true;
        if (!api.regional.base.submit(&unique,1)) failed=true;
        return mode==18?0:701;
    }
    if (mode>=7) {
        if (size!=sizeof(NmbAllocationSources)) {failed=true;return 0;}
        auto& api=*static_cast<const NmbAllocationSources*>(bytes);
        auto& region=api.regional;
        NmbRegionAddition south{"Creator","South",12,8};
        NmbItemAllocationAddition item{"Creator","South",57,43};
        if (region.base.size!=size || api.allocation_version!=1 ||
            api.allocations!=unsigned(mode>=13) || region.regions!=api.allocations ||
            api.allocation_entry(api.allocations,&item)) failed=true;
        const bool repeat=mode>=13;
        if (repeat && (!api.allocation_entry(0,&item) || strcmp(item.name,"South") ||
            item.id!=57 || item.ordinal!=43 || strcmp(item.owner,"Creator"))) failed=true;
        if (mode==7 && api.allocation_submit(&item,1)) failed=true;
        if (!region.region_submit(repeat?nullptr:&south,repeat?0:1)) failed=true;
        if (mode==8) item.ordinal=42;
        if (mode==9) strcpy_s(item.name,"Mod20");
        if (mode>=14) {item.ordinal=44;item.id=58;}
        if (mode==15) strcpy_s(item.name,"West");
        if (mode!=10) {
            bool accepted=api.allocation_submit(mode==13?nullptr:&item,mode==13?0:1)!=0;
            if (accepted!=(mode!=8 && mode!=9 && mode!=14)) failed=true;
            if (mode==11 && api.allocation_submit(nullptr,0)) failed=true;
        }
        NmbEnumAddition wrong{"Mod1",67};
        if (!region.base.submit(mode==15?&wrong:nullptr,mode==15?1:0)) failed=true;
        return 700;
    }
    if (mode>=3) {
        if (size!=sizeof(NmbRegionSources)) { failed=true; return 0; }
        const auto& trial=*static_cast<const NmbRegionSources*>(bytes);
        NmbRegionAddition row{"MyMod","South",12,8};
        if (trial.regions || trial.region_entry(0,&row) || !trial.region_submit(&row,1)) failed=true;
        if (mode==3) return 0;
        if (mode==4 && trial.region_submit(nullptr,0)) failed=true;
        NmbEnumAddition wrong{"Mod1",67};
        if (!trial.base.submit(mode==5?&wrong:nullptr,mode==5?1:0)) failed=true;
        return 600;
    }
    ++calls;
    const auto& api=*static_cast<const NmbEnumSources*>(bytes);
    wchar_t path[256]{};
    char owner[30]{};
    NmbEnumAddition row{};
    if (strcmp(id,NMB_CAP_ENUM_SOURCES) || size!=sizeof api || api.sources!=1 ||
        api.source(0,owner,1,path,256) || api.source(1,owner,30,path,256) ||
        !api.source(0,owner,30,path,256) || wcscmp(path,L"C:\\Example\\one\\child") ||
        strcmp(owner,"MyMod") || api.registered!=38 || api.limit!=127 ||
        !api.entry(37,&row) || strcmp(row.name,"Mod20") || row.id!=64 ||
        api.entry(38,&row)) failed=true;
    NmbEnumAddition tail{"Verified",67};
    if (reservedId) {
        tail.id=static_cast<uint16_t>(reservedId);
        if (api.submit(&tail,1)) failed=true;
        return 501;
    }
    if (!api.submit(&tail,1)) failed=true;
    if (mode==1 && api.submit(&tail,1)) failed=true;
    return mode!=2 ? 501 : 0;
}

struct Fixture {
    unsigned char object[0x1f0]{};
    std::wstring path=L"C:\\Example\\one", sub=L"child";
    std::string id="MyMod";
    void copy() {
        static_assert(sizeof path==32 && sizeof id==32);
        memcpy(object+0x48,&path,32);
        memcpy(object+0x1d0,&sub,32);
        memcpy(object+0xd8,&id,32);
    }
};
}
namespace ea=nmb::enum_archive;
namespace sd=nmb::save_data;
unsigned fault{};
es::Pass archivePass;
uint64_t exchange(const char* id,const void* bytes,uint32_t size) noexcept {
    if (strcmp(id,NMB_CAP_ENUM_ARCHIVE) || size!=sizeof(NmbEnumArchive)) return 0;
    const auto& api=*static_cast<const NmbEnumArchive*>(bytes);
    if (api.generation!=44 || api.source_sequence!=501 || api.registered!=39 || api.bytes) return 0;
    if (api.phase==NMB_ENUM_STAGE) {
        if (fault==1) return 0;
        if (!api.copy_record(nullptr,0) || !api.extend(nullptr,0)) return 0;
        if (fault==2) api.copy_record(nullptr,0);
        return 502;
    }
    if (api.phase!=NMB_ENUM_CONFIRM || fault==3) return 0;
    NmbEnumRoute route{67,38,38,0};
    if (fault==4) route.incoming=1;
    if (fault==5) route.process_ordinal=39;
    if (fault==6) route.saved_id=66;
    if (fault==7) route.saved_ordinal=39;
    const uint8_t payload[]{1,2};
    if (fault==10) {
        static const uint8_t oversized[NMB_ENUM_RECORD_LIMIT+1]{};
        api.freeze(oversized,sizeof oversized,&route,1);
        return 503;
    }
    api.freeze(payload,sizeof payload,&route,1);
    if (fault==8) api.freeze(payload,sizeof payload,&route,1);
    if (fault==9) archivePass.begin();
    return 503;
}
int treeDirectoryTest(es::Plan& plan,uintptr_t live) {
    es::Pass pass;
    es::Catalog empty;
    pass.complete(pass.claimRestore(),501,&empty.regions,&empty.items,&empty.trees);
    auto dispatch=[](const char* id,const void* bytes,uint32_t size) noexcept -> uint64_t {
        if (strcmp(id,NMB_CAP_ENUM_ARCHIVE)) return 0;
        if (size==sizeof(NmbEnumArchive)) {
            const auto& api=*static_cast<const NmbEnumArchive*>(bytes);
            uint8_t payload{};
            return api.phase==NMB_ENUM_STAGE && api.bytes<=1 && api.copy_record(api.bytes?&payload:nullptr,api.bytes) &&
                   api.extend(nullptr,0);
        }
        if (size!=sizeof(NmbFreeAreaArchive)) return 0;
        const auto& trees=*static_cast<const NmbFreeAreaArchive*>(bytes);
        const auto& items=trees.combined;
        const auto& regions=items.regional;
        const auto& api=regions.header;
        if (api.phase!=NMB_ENUM_CONFIRM || trees.registered_free_areas ||
            !regions.freeze_regions(1,nullptr,0,nullptr,0) || !items.freeze_allocations(1,nullptr,0,nullptr,0)) return 0;
        NmbFreeAreaAddition tree{"Absent","Willow",21,20};
        NmbEnumRoute route{21,20,20,1};
        const uint8_t payload=1;
        return trees.freeze_free_areas(1,api.bytes?&tree:nullptr,api.bytes,api.bytes?&route:nullptr,api.bytes) &&
               api.freeze(api.bytes?&payload:nullptr,api.bytes,nullptr,0);
    };
    auto prepare=[&](sd::MetaField field,uint32_t sourceMode) {
        return ea::prepareDirectory("test.owner",44,field,plan,live,pass,dispatch,501,
                                    &empty.regions,&empty.items,&empty.trees,sourceMode);
    };
    auto fresh=prepare({sd::FieldStatus::Missing},NMB_SOURCE_SOCKETS_TREES);
    VERIFY(fresh && !fresh->regions && !fresh->freeAreas && fresh->envelope.empty());
    std::vector<uint8_t> data;
    VERIFY(sd::Encode(sd::Records{{"test.owner",sd::Record{1,{1}}}},data));
    sd::MetaField saved{sd::FieldStatus::Present,0,0,data};
    auto restored=prepare(saved,NMB_SOURCE_SOCKETS_TREES);
    VERIFY(restored && restored->envelope==data && restored->freeAreas && !restored->freeAreas->registered &&
           restored->freeAreas->count==1 && restored->freeAreas->read[20]==20 && restored->freeAreas->write[20]==20);
    auto sockets=prepare(saved,NMB_SOURCE_SOCKETS);
    VERIFY(sockets && sockets->envelope==data && !sockets->freeAreas);
    return 0;
}
es::Pass* interruptRestore{};
unsigned restores{},restoreFault{};
uint64_t restoreEvent(const char* id,const void* bytes,uint32_t size) noexcept {
    ++restores;
    if (strcmp(id,NMB_CAP_ENUM_SOURCES) || size!=sizeof(NmbEnumSources)) return 0;
    const auto& api=*static_cast<const NmbEnumSources*>(bytes);
    NmbEnumAddition row{};
    if (api.sources || api.registered!=38 || !api.entry(37,&row) || strcmp(row.name,"Mod20")) return 0;
    if (restoreFault==1) return 502;
    if (restoreFault==2) {
        NmbEnumAddition added{"NotSaved",67};
        if (api.submit(&added,1)) failed=true;
    }
    if (!api.submit(nullptr,0)) return 0;
    if (interruptRestore && restoreFault==4) {
        // Finish a competing selection while restoreSources is still
        // inside the module callback and owns the publication guard.
        std::thread loader([] {
            interruptRestore->begin();
            interruptRestore->finish();
            es::Sources selection;
            uint64_t token{};
            if (interruptRestore->takeForPublication(selection,token,es::running,report) ||
                !es::running.test() || token || lastLog.find("overlapping publication")==std::string::npos)
                failed=true;
        });
        loader.join();
    } else if (interruptRestore) interruptRestore->begin();
    return restoreFault==3?0:501;
}
unsigned coldFault{},coldCalls{};
uint64_t restoreFlags(const char* id,const void* bytes,uint32_t size) noexcept {
    ++coldCalls;
    if (strcmp(id,NMB_CAP_ENUM_SOURCES)) return 0;
    const bool combined=size==sizeof(NmbAllocationSources);
    if (!combined && size!=sizeof(NmbRegionSources)) return 0;
    const auto* all=combined?static_cast<const NmbAllocationSources*>(bytes):nullptr;
    const auto& api=all?all->regional:*static_cast<const NmbRegionSources*>(bytes);
    if (api.base.size!=size || api.base.sources || api.regions || (all && all->allocations)) return 0;
    if (coldFault==1) {
        NmbRegionAddition row{"mod","NewRegion",12,8};
        if (api.region_submit(&row,1)) failed=true;
    }
    if (coldFault!=2 && !api.region_submit(nullptr,0)) return 0;
    if (all) {
        if (coldFault==3) {
            NmbItemAllocationAddition row{"mod","NewItem",57,43};
            if (all->allocation_submit(&row,1)) failed=true;
        }
        if (coldFault!=4 && !all->allocation_submit(nullptr,0)) return 0;
    }
    if (!api.base.submit(nullptr,0)) return 0;
    return 604;
}
int restoreFlagsTest(es::Plan& plan,uintptr_t live) {
    es::dispatch=restoreFlags;
    nmb::region::RegionTable trial;
    es::AllocationTable items;
    es::Pass untouched;
    VERIFY(!es::restoreSources(untouched,plan,live,nullptr,&items));
    trial.count=1;
    VERIFY(!es::restoreSources(untouched,plan,live,&trial,&items));
    trial.count=0;
    const NmbItemAllocationAddition row{"mod","OldItem",57,43};
    items=nmb::item_allocation::Names::create(plan.base,plan.l.registry==nmb::unique_types::steamLayout.registry,
                                             {&row,1});
    VERIFY(items && !es::restoreSources(untouched,plan,live,&trial,&items));
    {
        es::Pass check;
        nmb::region::RegionTable names;
        NmbRegionAddition area{"owner","AreaOne",12,8};
        VERIFY(names.append(&area,1));
        es::Sources selection;
        uint64_t token{};
        check.begin();
        check.finish();
        VERIFY(check.take(selection,&token));
        check.complete(token,604,&names,&items);
        auto copy=names;
        auto sameItems=items;
        VERIFY(check.publishedFor(&copy,&sameItems)==604);
        sameItems.reset();
        VERIFY(!check.publishedFor(&copy,&sameItems));
        names.rows[0].owner[0]='x';
        VERIFY(!check.publishedFor(&names,&items));
        names=copy;
        names.rows[0].name[0]='x';
        VERIFY(!check.publishedFor(&names,&items));
        names.count=0;
        VERIFY(!check.publishedFor(&names,&items));
        VERIFY(check.publishedFor(&copy,&items)==604);
        check.begin();
        VERIFY(!check.publishedFor(&copy,&items));
    }
    VERIFY(!coldCalls && !untouched.epoch && items->rows().size()==1);
    items.reset();
    for (coldFault=0;coldFault<=4;++coldFault) {
        es::Pass state;
        auto receipt=es::restoreSources(state,plan,live,&trial,&items);
        VERIFY(state.publishedFor(&trial,&items)==receipt &&
               !state.publishedFor(nullptr,nullptr) && !state.publishedFor(&trial,nullptr));
        VERIFY(receipt==(coldFault?0u:604u) && state.published()==receipt && !failed);
        VERIFY(!es::restoreSources(state,plan,live,&trial,&items) && coldCalls==coldFault+1);
        VERIFY(!trial.count && !items && plan.count==38 && !es::current && !es::running.test());
    }
    // A successful base callback cannot replace an omitted Region submission.
    coldFault=2;
    es::Pass omitted;
    VERIFY(!es::restoreSources(omitted,plan,live,&trial) && coldCalls==6 && !omitted.published());
    coldFault=0;
    VERIFY(es::restoreSources(untouched,plan,live,&trial)==604 && coldCalls==7 && !trial.count);
    VERIFY(untouched.publishedFor(&trial,nullptr)==604 &&
           !untouched.publishedFor(nullptr,nullptr) && !untouched.publishedFor(&trial,&items));
    for (unsigned scenario=0;scenario<8;++scenario) {
        es::Pass partial;
        uint64_t claim{};
        if (scenario&2) {
            claim=partial.claimRestore();
            VERIFY(claim);
            if (scenario&4) partial.complete(claim,605);
        } else if (scenario&4) {
            partial.begin();
            partial.finish();
            VERIFY(partial.ready);
        }
        if (scenario&1) partial.add(nullptr,report);
        else partial.finish();
        partial.complete(claim,605);
        const bool published=(scenario&6)==6;
        VERIFY(partial.published()==(published?605u:0u) && !partial.outstanding &&
               !partial.ready && partial.invalid==!published &&
               !es::restoreSources(partial,plan,live,&trial,&items) && coldCalls==7);
        partial.begin();
        partial.finish();
        es::Sources selection;
        uint64_t token{};
        VERIFY(partial.take(selection,&token) && token && selection.empty());
        partial.complete(token,606);
        VERIFY(partial.published()==606);
    }
    return 0;
}
int restoreTest(es::Plan& plan,uintptr_t live) {
    es::dispatch=restoreEvent;
    es::Pass state;
    auto restore=[&](es::Pass& p){return es::restoreSources(p,plan,live);};
    es::enabled=false;
    VERIFY(!restore(state));
    es::enabled=true;
    VERIFY(!es::restoreSources(state,plan,0) && !es::running.test());
    VERIFY(!es::running.test_and_set());
    VERIFY(!restore(state) && es::running.test());
    es::running.clear();
    VERIFY(!restores && restore(state)==501 && state.published()==501 && restores==1);
    VERIFY(!restore(state) && restores==1 && state.published()==501);
    state.begin();
    VERIFY(!state.published() && !restore(state));
    state.finish();
    VERIFY(!restore(state));
    uint64_t token{};
    es::Sources empty;
    VERIFY(state.take(empty,&token) && !restore(state));
    state.complete(token,0);
    VERIFY(!restore(state) && !state.published() && restores==1);
    for (restoreFault=1;restoreFault<=3;++restoreFault) {
        es::Pass rejected;
        VERIFY(!restore(rejected) && !rejected.published() && !restore(rejected));
        VERIFY(plan.count==38 && !failed && !es::running.test() && !es::current);
    }
    restoreFault=0;
    es::Pass interrupted;
    interruptRestore=&interrupted;
    VERIFY(!restore(interrupted) && !interrupted.published() && restores==5);
    es::Pass collision;
    interruptRestore=&collision;
    restoreFault=4;
    VERIFY(!restore(collision) && !collision.published() && !collision.outstanding &&
           !collision.ready && collision.invalid && !failed && !es::running.test());
    collision.begin();
    collision.finish();
    VERIFY(collision.takeForPublication(empty,token,es::running,report) && es::running.test());
    collision.complete(token,603);
    es::running.clear();
    VERIFY(collision.published()==603 && !collision.takeForPublication(empty,token,es::running,report) &&
           !es::running.test());
    interruptRestore=nullptr;
    interrupted.finish();
    VERIFY(interrupted.take(empty,&token));
    interrupted.complete(token,602);
    VERIFY(interrupted.published()==602 && !restore(interrupted));
    VERIFY(restoreFlagsTest(plan,live)==0);
    es::enabled=false;
    es::dispatch=receive;
    return 0;
}
int projectionTest() {
    nmb::region::RegionTable prefix;
    NmbRegionAddition table[]{{"one","Available",12,8},{"two","Absent",13,9}};
    VERIFY(prefix.append(table,1));
    NmbEnumRoute claims[]{{120,8,9,1},{121,9,8,0}};
    uint8_t bytes[]{1};
    sd::Record input{1,{1}};
    VERIFY(!ea::freezeRegions(1,table,2,claims,2));
    for (unsigned scenario=0;scenario<10;++scenario) {
        ea::Directory result;
        ea::Exchange pass{scenario<2?nullptr:&input,result};
        pass.prefix=&prefix;
        ea::current=&pass;
        if (scenario==0) {
            NmbEnumRoute fresh{12,8,8,0};
            VERIFY(ea::freezeRegions(1,table,1,&fresh,1));
            VERIFY(!ea::freeze(nullptr,0,nullptr,0));
        } else if (scenario==1) VERIFY(!ea::freezeRegions(1,table,2,claims,2));
        else if (scenario==2) VERIFY(!ea::freeze(bytes,1,nullptr,0));
        else if (scenario==3) {
            VERIFY(ea::freezeRegions(1,table,2,claims,2));
            VERIFY(!ea::freezeRegions(1,table,2,claims,2));
        } else if (scenario==4) {
            table[0].owner[0]='x';
            VERIFY(!ea::freezeRegions(1,table,2,claims,2));
            table[0].owner[0]='o';
        } else if (scenario==5) {
            claims[0].incoming=0;
            VERIFY(!ea::freezeRegions(1,table,2,claims,2));
            claims[0].incoming=1;
        } else if (scenario==6) VERIFY(!ea::freezeRegions(0,table,2,claims,2));
        else if (scenario==7) VERIFY(!ea::freezeRegions(1,table,25,claims,2));
        else if (scenario==8) {
            VERIFY(ea::freezeRegions(0,nullptr,0,nullptr,0) && !result.regions);
            VERIFY(ea::freeze(bytes,1,nullptr,0));
        } else {
            VERIFY(ea::freezeRegions(1,table,2,claims,2) && ea::freeze(bytes,1,nullptr,0));
            VERIFY(result.regions && result.regions->names.count==2 && prefix.count==1 &&
                result.regions->editable(8) && !result.regions->editable(9) && !result.regions->editable(7) &&
                result.regions->active.outgoing(8)==121 && result.regions->active.outgoing(9)==120);
        }
        ea::current=nullptr;
        VERIFY(pass.invalid==(scenario<8));
    }
    return 0;
}
int archiveTest(es::Plan& plan,uintptr_t live) {
    VERIFY(projectionTest()==0);
    // A synchronous provider can invalidate the prefix during STAGE.
    // Reject the proposed tail before plan.extend touches process memory.
    {
        static nmb::region::RegionTable changed;
        changed.count=0;
        es::Pass check;
        es::Sources selection;
        uint64_t claim{};
        check.begin();
        check.finish();
        VERIFY(check.take(selection,&claim));
        check.complete(claim,501,&changed);
        auto replace=+[](const char*,const void* bytes,uint32_t size) noexcept -> uint64_t {
            if (size!=sizeof(NmbEnumArchive)) return 0;
            const auto& api=*static_cast<const NmbEnumArchive*>(bytes);
            NmbEnumAddition proposal{"StaleProposal",68};
            if (api.phase!=NMB_ENUM_STAGE || !api.copy_record(nullptr,0) || !api.extend(&proposal,1)) return 0;
            NmbRegionAddition row{"mod","StaleRegion",12,8};
            return changed.append(&row,1) ? 502 : 0;
        };
        VERIFY(!ea::prepareDirectory("test.owner",44,{sd::FieldStatus::Missing},plan,live,
                                     check,replace,501,&changed));
        VERIFY(changed.count==1 && plan.count==39 && plan.matches() && !check.publishedFor(&changed,nullptr));
    }
    archivePass.begin();
    archivePass.finish();
    es::Sources empty;
    uint64_t token{};
    VERIFY(archivePass.take(empty,&token));
    archivePass.complete(token,501);
    auto create=[&](sd::MetaField field) {
        return ea::prepareDirectory("test.owner",44,field,plan,live,archivePass,exchange);
    };
    sd::MetaField missing{sd::FieldStatus::Missing};
    VERIFY(!ea::prepareDirectory("test.owner",44,missing,plan,live,archivePass,exchange,502));
    VERIFY(!create({}));
    auto world=create(missing);
    VERIFY(world && world->recordOwner=="test.owner");
    VERIFY(world && world->receipt==501 && world->outgoing(38)==67 && world->incoming(67)==UINT16_MAX);
    sd::Records records;
    VERIFY(sd::Decode(world->envelope,records) && records.size()==1 && records.contains("test.owner"));
    std::vector<uint8_t> data;
    records.at("test.owner").version=2;
    VERIFY(sd::Encode(records,data) && !create({sd::FieldStatus::Present,0,0,data}));
    auto opaque=ea::preserveField({sd::FieldStatus::Present,0,0,data},44,501);
    VERIFY(opaque && opaque->opaque && opaque->envelope==data && opaque->incoming(67)==UINT16_MAX &&
        opaque->outgoing(38)==UINT16_MAX && !ea::preserveField(missing,44,501) &&
        !ea::preserveField({sd::FieldStatus::Unreadable,0,0,data},44,501));
    records.clear();
    for (unsigned i=0;i<sd::MaxRecords;++i) records.emplace("test."+std::to_string(i),sd::Record{1,{1}});
    VERIFY(sd::Encode(records,data) && !create({sd::FieldStatus::Present,0,0,data}));
    fault=10;
    VERIFY(!create(missing));
    for (fault=1;fault<=9;++fault) {
        VERIFY(!create(missing));
        VERIFY(!ea::current && !es::current && !es::running.test());
    }
    VERIFY(!archivePass.published() && !create(missing));
    return 0;
}
unsigned pinFault{},pinCalls{};
NmbEnumArchive borrowed{};
uint64_t pinDispatch(const char* id,const void* bytes,uint32_t size) noexcept {
    // Even an invalid request reaching this mock counts as a dispatch.
    ++pinCalls;
    if (strcmp(id,NMB_CAP_ENUM_ARCHIVE) || size!=sizeof(NmbEnumPin)) return 0;
    const auto& pin=*static_cast<const NmbEnumPin*>(bytes);
    const auto& api=pin.header;
    if (api.phase!=NMB_ENUM_PIN || api.generation!=8 || api.source_sequence!=9 ||
        api.entry || api.extend || !api.copy_record || !api.freeze ||
        api.bytes!=1 || api.registered || api.record_version!=1 ||
        pin.index!=1 || pin.peer!=15 || strcmp(pin.name,"West") || strcmp(pin.owner,"mod") ||
        pin.left!=1 || pin.building!=962 || pin.production_chain!=1) return 0;
    borrowed=api;
    uint8_t value=42;
    if (pinFault==1) api.freeze(&value,1,nullptr,0);
    if (!api.copy_record(&value,1) || value!=41) return 0;
    if (pinFault==2) api.copy_record(&value,1);
    if (pinFault==3) return 1;
    if (pinFault==4) {
        NmbEnumRoute route{67,38,38,1};
        api.freeze(&value,1,&route,1);
    }
    value=42;
    if (!api.freeze(&value,1,nullptr,0)) return 0;
    if (pinFault==5) api.freeze(&value,1,nullptr,0);
    if (pinFault==6) return 0;
    return 1;
}
// A distinct mock keeps the extended payload contract independent of pins.
// Only the owner's byte is revised. Parsing the menu belongs to the module.
constexpr uint64_t wheelPosition=0xfedcba9876543210ULL;
unsigned wheelCalls{},wheelFault{};
uint64_t wheelDispatch(const char* id,const void* bytes,uint32_t size) noexcept {
    ++wheelCalls;
    if (strcmp(id,NMB_CAP_ENUM_ARCHIVE) || !bytes || size!=sizeof(NmbEnumWheel)) return 0;
    const auto& wheel=*static_cast<const NmbEnumWheel*>(bytes);
    const auto& pin=wheel.target;
    const auto& api=pin.header;
    if (api.size!=size || api.version!=NMB_ENUM_ARCHIVE_VERSION || api.phase!=NMB_ENUM_PIN ||
        api.generation!=8 || api.source_sequence!=9 || api.registered || api.entry || api.extend ||
        api.bytes!=1 || api.record_version!=1 || !api.copy_record || !api.freeze ||
        strcmp(pin.owner,"mod") || strcmp(pin.name,"West") || pin.peer!=15 || pin.left ||
        pin.production_chain || pin.reserved || wheel.reserved) return 0;
    borrowed=api;
    uint8_t value{};
    if (!api.copy_record(&value,1)) return 0;
    // The byte also proves that each operation saw its predecessor.
    if (value==42 || value==44) {
        if (wheel.operation!=NMB_WHEEL_BUTTON || wheel.position ||
            pin.index!=(value==42?8:0) || pin.building!=(value==42?962u:0u)) return 0;
    } else if (value==43 || value==45) {
        if (wheel.operation!=NMB_WHEEL_POSITION || pin.index || pin.building ||
            wheel.position!=(value==43?wheelPosition:0)) return 0;
    } else return 0;
    ++value;
    if (wheelFault==1) return 1; // No replacement.
    if (!api.freeze(&value,1,nullptr,0)) return 0;
    if (wheelFault==2) api.freeze(&value,1,nullptr,0);
    return wheelFault==3?0:1;
}

int wheelTest(const ea::live::ArchiveView& start,const nmb::region::PinRoutes& routes,sd::Records records) {
    namespace live=ea::live;
    namespace region=nmb::region;
    using Result=region::PinResult;
    const region::RegionAsset west{222,8};
    NmbEnumWheel button{};
    strcpy_s(button.target.owner,"mod");
    strcpy_s(button.target.name,"West");
    button.target.peer=15;
    button.target.index=8;
    button.target.building=962;
    button.operation=NMB_WHEEL_BUTTON;
    auto position=button;
    position.operation=NMB_WHEEL_POSITION;
    position.target.index=0;
    position.target.building=0;
    position.position=wheelPosition;
    auto reject=[&](NmbEnumWheel bad) {
        return !live::editWheel(start,bad,wheelDispatch) && !wheelCalls &&
            live::currentArchive().snapshot==start.snapshot;
    };
    VERIFY(!live::editWheel(start,button,nullptr));
    auto bad=button;
    bad.target.index=-1; VERIFY(reject(bad));
    bad.target.index=9; VERIFY(reject(bad));
    bad=button; bad.position=1; VERIFY(reject(bad));
    bad=button; bad.operation=0; VERIFY(reject(bad));
    bad.operation=3; VERIFY(reject(bad));
    bad=position; bad.target.index=1; VERIFY(reject(bad));
    bad=position; bad.target.building=962; VERIFY(reject(bad));
    for (auto valid:{button,position}) {
        bad=valid; bad.target.left=1; VERIFY(reject(bad));
        bad=valid; bad.target.production_chain=1; VERIFY(reject(bad));
        bad=valid; bad.target.reserved=1; VERIFY(reject(bad));
        bad=valid; bad.reserved=1; VERIFY(reject(bad));
        bad=valid; bad.target.peer=16; VERIFY(reject(bad));
        bad=valid; bad.target.name[0]=0; VERIFY(reject(bad));
        bad=valid; memset(bad.target.owner,'x',sizeof bad.target.owner); VERIFY(reject(bad));
    }

    const region::PinChange click{uint16_t{15},8,0,962,0,NMB_WHEEL_BUTTON,0};
    const region::PinChange move{uint16_t{15},0,0,0,0,NMB_WHEEL_POSITION,wheelPosition};
    const region::RegionAsset assets[]{west},collision[]{west,{222,9}};
    const region::RegionName names[]{{8,"mod","West"}},wrong[]{{8,"other","West"}};
    for (auto edit:{click,move}) {
        VERIFY(routes.apply(start,{50,1},edit,wheelDispatch)==Result::Vanilla);
        VERIFY(routes.apply(start,{222,1},edit,wheelDispatch)==Result::Rejected);
        for (auto invalid:{region::PinRoutes(start.directory,collision,assets,names),
                           region::PinRoutes(start.directory,assets,collision,names),
                           region::PinRoutes(start.directory,assets,assets,wrong)})
            VERIFY(invalid.apply(start,west,edit,wheelDispatch)==Result::Rejected);
        auto invalid=edit;
        invalid.peer.reset();
        VERIFY(routes.apply(start,west,invalid,wheelDispatch)==Result::Rejected);
        invalid=edit; invalid.left=1;
        VERIFY(routes.apply(start,west,invalid,wheelDispatch)==Result::Rejected);
        invalid=edit; invalid.chain=1;
        VERIFY(routes.apply(start,west,invalid,wheelDispatch)==Result::Rejected);
    }
    auto unknown=click;
    unknown.operation=3;
    VERIFY(routes.apply(start,west,unknown,wheelDispatch)==Result::Rejected && !wheelCalls);
    unknown=move; unknown.operation=0; // A pin cannot silently discard the position.
    VERIFY(routes.apply(start,west,unknown,wheelDispatch)==Result::Rejected && !wheelCalls);
    for (wheelFault=1;wheelFault<=3;++wheelFault) {
        VERIFY(!live::editWheel(start,button,wheelDispatch) && wheelCalls==wheelFault);
        VERIFY(live::currentArchive().snapshot==start.snapshot && !ea::current);
        uint8_t output{};
        VERIFY(!borrowed.copy_record(&output,1) && !borrowed.freeze(&output,1,nullptr,0));
    }
    wheelFault=0;
    auto view=start;
    sd::Records decoded;
    for (unsigned step=0;step<4;++step) {
        const auto before=view;
        if (step<2) {
            VERIFY(routes.apply(view,west,step?move:click,wheelDispatch)==Result::Updated);
        } else {
            auto clear=step==2?button:position;
            clear.target.index=0;
            clear.target.building=0;
            clear.position=0;
            VERIFY(live::editWheel(view,clear,wheelDispatch));
        }
        view=live::currentArchive();
        VERIFY(view.directory==start.directory && view.snapshot && view.snapshot->id==before.snapshot->id+1);
        VERIFY(sd::Decode(before.snapshot->bytes,decoded) && decoded==records);
        records.at("test.owner").bytes[0]++;
        VERIFY(sd::Decode(view.snapshot->bytes,decoded) && decoded==records);
        // An older UI event cannot overwrite the winning edit or retry it.
        VERIFY(routes.apply(before,west,move,wheelDispatch)==Result::Rejected);
        VERIFY(!live::editWheel(before,button,wheelDispatch) && wheelCalls==step+4 && !ea::current);
    }
    return 0;
}
namespace menu_test {
namespace live=ea::live;
constexpr NmbMenuButton defaults[]{{0,0,1,0},{0,0,0,0},{962,0,1,0},{964,0,1,0}};
enum class Fault {
    None, EarlyDefaults, EarlySubmit, WrongCount, DuplicateDefaults, LateDefaults,
    BadCheck, ExcessChecks, LateCheck, MissingButton, Reserved, NoSubmit, DoubleSubmit,
    EarlyFreeze, NoFreeze, Declined, LookupWrite
};
Fault fault{};
NmbEnumMenu borrowedMenu{};
unsigned dispatched{},checked{};
uint8_t record{};
uint32_t expectedMode{};
bool skipDefaults{},emptySeed{};
int valid(uint32_t guid) noexcept {
    ++checked;
    return guid==962?1:guid==964?0:-1;
}

uint64_t dispatch(const char* id,const void* bytes,uint32_t size) noexcept {
    ++dispatched;
    if (strcmp(id,NMB_CAP_ENUM_ARCHIVE) || !bytes || size!=sizeof(NmbEnumMenu)) return 0;
    const auto& menu=*static_cast<const NmbEnumMenu*>(bytes);
    const auto& pin=menu.target;
    const auto& api=pin.header;
    const bool seeded=expectedMode!=NMB_MENU_LOOKUP,repair=expectedMode==NMB_MENU_REPAIR;
    const bool populated=seeded && !emptySeed;
    if (api.size!=size || api.version!=NMB_ENUM_ARCHIVE_VERSION || api.phase!=NMB_ENUM_PIN ||
        api.generation!=8 || api.source_sequence!=9 || api.registered || api.entry || api.extend ||
        api.record_version!=1 || api.bytes!=1 || !api.copy_record || !api.freeze ||
        strcmp(pin.owner,"mod") || strcmp(pin.name,"West") || pin.peer!=15 || pin.index ||
        pin.building || pin.left || pin.production_chain || pin.reserved || !menu.submit ||
        menu.mode!=expectedMode || bool(menu.defaults)!=seeded || bool(menu.valid)!=repair ||
        menu.wheel!=(populated?2u:0u) || menu.left!=unsigned(populated) || menu.right!=unsigned(populated))
        return 0;
    borrowedMenu=menu;
    NmbMenuButton input[4]{},slots[12]{};
    for (unsigned i=0;i<12;++i) slots[i]={900+i,uint8_t(i&1),1,0};
    auto submit=[&]{return menu.submit(wheelPosition,slots,1,2);};
    uint8_t value{};
    auto freeze=[&]{return api.freeze(&value,1,nullptr,0);};
    // Ignore a failed callback deliberately. It must poison the whole edit.
    if (fault==Fault::EarlyDefaults) menu.defaults(input,4);
    if (fault==Fault::EarlySubmit) submit();
    if (!api.copy_record(&value,1) || value!=record) return 0;
    if (fault==Fault::WrongCount) menu.defaults(input,3);
    if (populated && !skipDefaults) {
        if (!menu.defaults(input,4) || memcmp(input,defaults,sizeof input)) return 0;
        if (fault==Fault::DuplicateDefaults) menu.defaults(input,4);
    }
    if (repair) {
        if (fault==Fault::BadCheck) menu.valid(965);
        else if (fault!=Fault::LateCheck) {
            if (menu.valid(962)!=1 || menu.valid(964)!=0) return 0;
            if (fault==Fault::ExcessChecks) menu.valid(962);
        }
    }
    if (fault==Fault::EarlyFreeze) freeze();
    if (fault==Fault::MissingButton) slots[11].present=0;
    if (fault==Fault::Reserved) slots[9].reserved=1;
    if (fault!=Fault::NoSubmit && !submit()) return 0;
    if (fault==Fault::DoubleSubmit) submit();
    if (fault==Fault::LateDefaults) menu.defaults(input,4);
    if (fault==Fault::LateCheck) menu.valid(962);
    slots[11].building=1; // Submitted bytes are no longer borrowed.
    if (fault==Fault::NoFreeze) return 1;
    if (repair || fault==Fault::LookupWrite) ++value;
    return freeze() && fault!=Fault::Declined;
}

int run(const live::ArchiveView& start) {
    NmbEnumPin identity{};
    strcpy_s(identity.owner,"mod");
    strcpy_s(identity.name,"West");
    identity.peer=15;
    const live::MenuSeed lookup{NMB_MENU_LOOKUP,0,0,0,{},nullptr};
    const live::MenuSeed create{NMB_MENU_DEFAULTS,2,1,1,defaults,nullptr};
    const live::MenuSeed repair{NMB_MENU_REPAIR,2,1,1,defaults,valid};
    sd::Records records;
    VERIFY(start.snapshot && sd::Decode(start.snapshot->bytes,records));
    auto& owner=records.at("test.owner").bytes;
    VERIFY(owner.size()==1);
    record=owner[0];
    live::MenuValues out{17,3,4,{{123,0,1,0}}};
    auto unchanged=[&] {
        return live::currentArchive().snapshot==start.snapshot && !ea::current &&
            out.position==17 && out.left==3 && out.right==4 && out.slots.size()==1 &&
            out.slots[0].building==123;
    };
    auto bad=identity;
    bad.index=1;
    VERIFY(!live::openMenu(start,bad,lookup,out,dispatch));
    bad=identity; bad.building=9;
    VERIFY(!live::openMenu(start,bad,lookup,out,dispatch));
    auto invalid=create;
    invalid.mode=NMB_MENU_LOOKUP;
    VERIFY(!live::openMenu(start,identity,invalid,out,dispatch));
    invalid.mode=3;
    VERIFY(!live::openMenu(start,identity,invalid,out,dispatch));
    invalid=create; invalid.left=2;
    VERIFY(!live::openMenu(start,identity,invalid,out,dispatch));
    invalid=repair; invalid.valid=nullptr;
    VERIFY(!live::openMenu(start,identity,invalid,out,dispatch));
    NmbMenuButton malformed[]{defaults[0],defaults[1],defaults[2],defaults[3]};
    invalid=create; invalid.slots=malformed;
    for (auto slot:{NmbMenuButton{1,0,0,0},NmbMenuButton{1,0,2,0},
                   NmbMenuButton{1,1,1,0},NmbMenuButton{1,0,1,1}}) {
        malformed[0]=slot;
        VERIFY(!live::openMenu(start,identity,invalid,out,dispatch));
    }
    VERIFY(!dispatched && unchanged());
    fault=Fault::LookupWrite;
    VERIFY(!live::openMenu(start,identity,lookup,out,dispatch) && dispatched==1 && unchanged());

    expectedMode=NMB_MENU_REPAIR;
    for (auto error:{Fault::EarlyDefaults,Fault::EarlySubmit,Fault::WrongCount,Fault::DuplicateDefaults,
                    Fault::LateDefaults,Fault::BadCheck,Fault::ExcessChecks,Fault::LateCheck,Fault::MissingButton,Fault::Reserved,
                    Fault::NoSubmit,Fault::DoubleSubmit,Fault::EarlyFreeze,Fault::NoFreeze,Fault::Declined}) {
        fault=error;
        auto prior=dispatched;
        VERIFY(!live::openMenu(start,identity,repair,out,dispatch));
        VERIFY(dispatched==prior+1 && unchanged());
    }
    fault=Fault::None;
    const live::MenuSeed empty{NMB_MENU_DEFAULTS,0,0,0,{},nullptr};
    skipDefaults=true;
    for (auto seed:{create,repair}) {
        expectedMode=seed.mode;
        VERIFY(!live::openMenu(start,identity,seed,out,dispatch) && unchanged());
    }
    skipDefaults=false;
    for (auto seed:{lookup,empty,create,repair}) {
        emptySeed=seed.slots.empty();
        expectedMode=seed.mode;
        checked=0;
        out={};
        VERIFY(live::openMenu(start,identity,seed,out,dispatch) && !ea::current);
        VERIFY(out.position==wheelPosition && out.left==1 && out.right==2 && out.slots.size()==12);
        for (unsigned i=0;i<12;++i) {
            const auto& slot=out.slots[i];
            VERIFY(slot.building==900+i && slot.present==1 && slot.production_chain==(i&1) && !slot.reserved);
        }
        VERIFY(checked==(seed.mode==NMB_MENU_REPAIR?2u:0u));
        if (seed.mode!=NMB_MENU_REPAIR) VERIFY(live::currentArchive().snapshot==start.snapshot);
    }
    auto after=live::currentArchive();
    VERIFY(after.snapshot && after.snapshot->id==start.snapshot->id+1 && after.directory==start.directory);
    sd::Records decoded;
    VERIFY(sd::Decode(start.snapshot->bytes,decoded) && decoded==records);
    ++owner[0];
    VERIFY(sd::Decode(after.snapshot->bytes,decoded) && decoded==records);
    NmbMenuButton slots[9]{};
    VERIFY(borrowedMenu.valid(962)==-1 && checked==2);
    VERIFY(!borrowedMenu.defaults(slots,4) && !borrowedMenu.submit(0,slots,0,0));
    auto prior=dispatched;
    VERIFY(!live::openMenu(start,identity,lookup,out,dispatch) && dispatched==prior);
    return 0;
}
}
int difficultyRecords() {
    namespace ar=nmb::enum_archive;
    namespace store=nmb::save_data;
    static int recordFault;
    static unsigned visits;
    auto dispatch=[](const char* id,const void* ptr,uint32_t size) noexcept -> uint64_t {
        ++visits;
        if (std::strcmp(id,NMB_CAP_FIXED_DIFFICULTY) || size!=sizeof(NmbDifficultyRecord)) return 0;
        const auto& r=*static_cast<const NmbDifficultyRecord*>(ptr);
        if (r.size!=size || r.version!=1 || r.source_sequence!=8 || r.generation!=3 || r.reserved) return 0;
        uint8_t bytes[]={13,0,66};
        if (r.mode==NMB_DIFFICULTY_NEW) {
            if (r.bytes || r.copy_record || r.submit_choices || !r.submit_record ||
                r.choices[0]!=0 || r.choices[65]!=32767 || r.choices[1]!=-1) return 0;
            if (recordFault==1) return 1;
            if (!r.submit_record(bytes,sizeof bytes)) return 0;
            if (recordFault==2) r.submit_record(bytes,sizeof bytes);
            return recordFault==3?0:1;
        }
        if (r.mode!=NMB_DIFFICULTY_LOAD || r.bytes!=sizeof bytes || !r.copy_record ||
            !r.submit_choices || r.submit_record) return 0;
        ar::DifficultyValues values{};
        values.fill(-1);
        values.front()=0;
        values.back()=32767;
        if (recordFault==4) return r.submit_choices(values.data(),NMB_FIXED_DIFFICULTY_COUNT);
        uint8_t copy[3]{};
        if (!r.copy_record(copy,sizeof copy) || std::memcmp(copy,bytes,sizeof copy)) return 0;
        if (recordFault==5) values[0]=-2;
        if (recordFault==6) r.copy_record(copy,sizeof copy);
        return r.submit_choices(values.data(),NMB_FIXED_DIFFICULTY_COUNT);
    };
    auto base=std::make_shared<ar::Directory>();
    base->receipt=8;
    base->generation=3;
    store::Records foreign{{"other.module",{12,{17,8,2}}}};
    VERIFY(store::Encode(foreign,base->envelope));
    ar::Lease view=base;
    ar::DifficultyValues values{};
    values.fill(-1);
    const auto run=[&](bool fresh) {
        return ar::difficulty::stage(view,"test.module",fresh?&values:nullptr,dispatch);
    };
    for (bool fresh:{false,true}) {
        view=base;
        VERIFY(run(fresh) && !visits && view->difficulty==values && view->envelope==base->envelope);
    }
    values.front()=0;
    values.back()=32767;
    view=base;
    for (recordFault=1;recordFault<=3;++recordFault) VERIFY(!run(true) && view==base);
    recordFault=0;
    VERIFY(run(true) && view->difficulty==values && !run(true));
    store::Records result;
    VERIFY(store::Decode(view->envelope,result) && result.size()==2 &&
           result.at("other.module")==foreign.at("other.module") && result.at("test.module").version==1);
    auto saved=std::make_shared<ar::Directory>(*base);
    saved->envelope=view->envelope;
    view=saved;
    VERIFY(!run(true) && view==saved);
    saved->recordOwner="other.module";
    const auto before=visits;
    VERIFY(!run(false) && view==saved && visits==before);
    saved->recordOwner="test.module";
    for (recordFault=4;recordFault<=6;++recordFault) VERIFY(!run(false) && view==saved);
    recordFault=0;
    VERIFY(run(false) && view->difficulty==values && view->envelope==saved->envelope);
    result.at("test.module").version=2;
    VERIFY(store::Encode(result,saved->envelope));
    view=saved;
    VERIFY(!run(false) && view==saved && !ar::difficulty::Exchange::active);
    return 0;
}

int queueTest() {
    struct Request { void* descriptor; void* data; void* control; } request{};
    uintptr_t descriptor[10]{0,88};
    request.descriptor=descriptor;
    void* slots[2]{nullptr,&request};
    uintptr_t job[18]{};
    job[13]=reinterpret_cast<uintptr_t>(slots);
    job[14]=2;
    job[15]=1;
    job[16]=1;
    ea::World sample;
    sample.job=job;
    sample.queue.push_back(ea::node(job,0));
    VERIFY(sample.queue.front() && sample.queue.front().guid==88);
    auto directory=std::make_shared<ea::Directory>();
    directory->generation=8;
    directory->receipt=9;
    sample.key={8,job,descriptor,{job,descriptor}};
    sample.directory=directory;
    auto world=sample;
    VERIFY(!world.publish(sample.key,9));
    world=sample;
    VERIFY(!world.enter(job,true));
    world=sample;
    VERIFY(world.enter(job,false));
    job[9]=1ull|(5ull<<32);
    VERIFY(world.leave(job,false));
    job[9]=1ull|(15ull<<32);
    auto rejected=world;
    request.control=descriptor;
    VERIFY(!rejected.enter(job,true));
    request.control=nullptr;
    VERIFY(world.enter(job,true));
    rejected=world;
    VERIFY(!rejected.leave(job,true)); // callback inserted a replacement
    job[15]=job[16]=0;
    VERIFY(world.leave(job,true));
    rejected=world;
    VERIFY(!rejected.publish(sample.key,9)); // skipped notification

    // Two entries wrap around the ring. The first is fresh, the next
    // restores bytes. Enqueue success is insufficient for either worker.
    uintptr_t secondDescriptor[10]{0,89};
    Request restored{secondDescriptor,slots,job};
    slots[0]=&restored;
    job[15]=1;
    job[16]=2;
    world=sample;
    world.queue.push_back(ea::node(job,1));
    VERIFY(world.queue.back().guid==89 && world.queue.back().pair);
    for (unsigned index=0;index<2;++index) {
        VERIFY(world.enter(job,false));
        job[9]=1ull|(5ull<<32);
        VERIFY(world.leave(job,false));
        job[9]=1ull|(15ull<<32);
        VERIFY(world.enter(job,true));
        job[15]=index ? 0 : 2;
        --job[16];
        if (!index) job[9]=1;
        VERIFY(world.leave(job,true));
    }
    uintptr_t manager[100]{},loader[48]{};
    manager[0x2d0/8]=reinterpret_cast<uintptr_t>(job);
    world.key.loader=loader;
    world.key.manager=manager;
    VERIFY(world.settled(world.key));
    rejected=world;
    VERIFY(!rejected.beginNotification(world.key,10));
    auto outer=world;
    VERIFY(outer.beginNotification(world.key,9));
    VERIFY(!outer.beginNotification(world.key,9) && !outer.matches(world.key,9));
    rejected=outer;
    VERIFY(!rejected.publish(world.key,10));
    auto other=world.key;
    other.selected.control=job;
    rejected=outer;
    VERIFY(!rejected.publish(other,9));
    rejected=outer;
    VERIFY(outer.publish(world.key,9) && outer.matches(world.key,9));
    VERIFY(!outer.matches(other,9) && !outer.matches(world.key,10));

    // Reuse every native identity, including the selected control block.
    // A writer that already holds the old lease must fail its manager check.
    namespace live=ea::live;
    VERIFY(!live::beginWorld(0) && live::beginWorld(8));
    auto old=std::make_shared<ea::World>(world);
    directory->recordOwner="test.owner";
    nmb::region::RegionTable registered;
    NmbRegionAddition regionRows[]{{"mod","West",12,8},{"mod","East",13,9},{"test","Dormant",14,10}};
    VERIFY(registered.append(regionRows,3));
    const NmbEnumRoute mapped[]{{12,8,9,1},{13,9,8,1},{14,10,10,1}};
    auto regional=nmb::region::ActiveRegions::make(mapped,11);
    VERIFY(regional);
    directory->regions=std::make_shared<nmb::region::ArchiveProjection>(
        nmb::region::ArchiveProjection{registered,*regional,2});
    auto frozen=std::make_shared<sd::Snapshot>();
    frozen->generation=frozen->id=8;
    frozen->field=sd::FieldStatus::Present;
    sd::Records records{{"test.owner",{1,{41}}},{"other.owner",{7,{8,9}}}};
    VERIFY(sd::Encode(records,frozen->bytes));
    old->frozen=frozen;
    es::pass.begin();
    es::pass.finish();
    es::Sources empty;
    uint64_t token{};
    VERIFY(es::pass.take(empty,&token));
    VERIFY(!live::stageWorld(old) && !live::candidate);
    es::pass.complete(token,9);
    VERIFY(live::stageWorld(old) && !live::stageWorld(old));
    VERIFY(!live::currentArchive().snapshot);
    {
        // The unbound nested hooks must pass through without exposing
        // the surrounding queue or manager, even for identical pointers.
        auto savedWrite=live::write;
        auto savedFinalize=live::finalize;
        live::Loading loading;
        live::Scope parent;
        parent.loading=&loading;
        parent.db=loader;
        parent.directory=directory.get();
        live::write=[](void* db,void* req)->uint8_t {
            if (live::Scope::top || !db || !req || GetLastError()!=421) return 0;
            SetLastError(422);
            return 7;
        };
        live::finalize=[](void* db) {
            if (!live::Scope::top && db && GetLastError()==423) SetLastError(424);
        };
        SetLastError(421);
        VERIFY(live::WriteWorld(loader,&loading)==7 && GetLastError()==422 && live::Scope::top==&parent);
        SetLastError(423);
        live::Finalize(loader);
        VERIFY(GetLastError()==424 && live::Scope::top==&parent && parent.loading==&loading &&
            parent.db==loader && parent.directory==directory.get());
        live::write=savedWrite;
        live::finalize=savedFinalize;
    }
    auto firstNotice=live::beginLoaded(world.key);
    VERIFY(firstNotice==old && !live::beginLoaded(world.key) && !live::finishLoaded({},world.key));
    VERIFY(live::finishLoaded(firstNotice,world.key) && !live::finishLoaded(firstNotice,world.key));
    VERIFY(live::stillActive(world.key,directory,9));
    VERIFY(!live::stillActive(other,directory,9) && !live::stillActive(world.key,directory,10));
    VERIFY(!live::beginWorld(8) && !live::beginWorld(7));
    VERIFY(live::stillActive(world.key,directory,9));
    const auto original=live::currentArchive();
    es::pass.add(nullptr,report);
    es::pass.finish();
    VERIFY(live::stillActive(world.key,directory,9) && live::currentArchive().snapshot==original.snapshot);
    namespace region=nmb::region;
    using Result=region::PinResult;
    const region::RegionAsset assets[]{{12,0},{222,8},{999,31}};
    region::RegionName names[]{{8,"mod","West"},{31,"test","North"}};
    const region::PinRoutes routes(directory,assets,assets,names);
    const region::PinChange click{region::verifiedPeer(15,uint16_t{15}),1,2,962,1};
    VERIFY(region::verifiedPeer(0,uint16_t{0})==0 && !region::verifiedPeer(0,std::nullopt) &&
        !region::verifiedPeer(0,uint16_t{1}) && !region::verifiedPeer(16,uint16_t{16}));
    auto missing=click;
    missing.peer.reset();
    VERIFY(routes.apply(original,assets[1],missing,pinDispatch)==Result::Rejected);
    for (uint16_t i=0;i<8;i++)
        VERIFY(routes.apply(original,{uint32_t(50+i),i},click,pinDispatch)==Result::Vanilla);
    for (auto bad:std::array<region::RegionAsset,6>{{{0,8},{222,1},{222,31},{12,8},{999,32},{222,65535}}})
        VERIFY(routes.apply(original,bad,click,pinDispatch)==Result::Rejected);
    for (auto duplicate:std::array<region::RegionAsset,4>{{assets[1],{222,2},{222,9},{12,8}}}) {
        const region::RegionAsset collision[]{assets[1],duplicate};
        for (auto invalid:{region::PinRoutes(directory,collision,assets,names),
                           region::PinRoutes(directory,assets,collision,names)})
            VERIFY(invalid.apply(original,assets[1],click,pinDispatch)==Result::Rejected);
    }
    for (region::RegionName conflicting:std::array<region::RegionName,2>{{{8,"other","X"},{9,"a","west"}}}) {
        names[1]=conflicting;
        const region::PinRoutes invalid(directory,assets,assets,names);
        VERIFY(invalid.apply(original,assets[1],click,pinDispatch)==Result::Rejected);
    }
    // Both names and owners are individually valid. The slot is authoritative.
    const region::RegionName swapped[]{{8,"mod","East"},{9,"mod","West"}};
    const region::RegionName wrongOwner[]{{8,"other","West"}};
    for (auto invalid:{region::PinRoutes(directory,assets,assets,swapped),
                       region::PinRoutes(directory,assets,assets,wrongOwner)})
        VERIFY(invalid.apply(original,assets[1],click,pinDispatch)==Result::Rejected);
    const region::RegionAsset absent[]{{444,10}};
    const region::RegionName dormant[]{{10,"test","Dormant"}};
    const region::PinRoutes unavailable(directory,absent,absent,dormant);
    VERIFY(unavailable.apply(original,absent[0],click,pinDispatch)==Result::Rejected);
    names[0].name="changed after construction";
    VERIFY(!pinCalls);
    auto change=[](live::MenuInput in,auto& out) {
        if (in.generation!=8 || in.receipt!=9 || in.bytes.size()!=1) return false;
        out.push_back(static_cast<uint8_t>(in.bytes[0]+1));
        return true;
    };
    NmbEnumPin pin{};
    pin.peer=15;
    pin.index=1;
    pin.building=962;
    pin.production_chain=1;
    strcpy_s(pin.owner,"mod");
    strcpy_s(pin.name,"West");
    pin.left=2;
    VERIFY(!live::editPin(original,pin,pinDispatch) && !pinCalls);
    pin.left=1;
    for (pinFault=1;pinFault<=6;++pinFault) {
        VERIFY(!live::editPin(original,pin,pinDispatch) && pinCalls==pinFault);
        VERIFY(live::currentArchive().snapshot==original.snapshot && !ea::current);
        uint8_t output{};
        VERIFY(!borrowed.copy_record(&output,1) && !borrowed.freeze(&output,1,nullptr,0));
    }
    pinFault=0;
    auto wrong=original;
    wrong.key.manager=nullptr;
    VERIFY(!live::reviseMenus(wrong,change));
    VERIFY(!live::reviseMenus(original,[](auto,auto&) { return true; }));
    VERIFY(!live::reviseMenus(original,[](auto,auto& out) {
        out.resize(NMB_ENUM_RECORD_LIMIT+1); return true;
    }));
    VERIFY(!live::reviseMenus(original,[](auto,auto& out) {
        out.push_back(1); return false;
    }));
    VERIFY(!live::reviseMenus(original,[](auto,auto&)->bool { throw 1; }));
    VERIFY(live::currentArchive().snapshot==original.snapshot);
    // A competing edit completes during encoding. Only that edit survives.
    bool won=false;
    auto caller=original;
    VERIFY(!live::reviseMenus(caller,[&](auto,auto& out) {
        std::thread second([&] { won=routes.apply(original,assets[1],click,pinDispatch)==Result::Updated; });
        second.join();
        caller=live::currentArchive(); // Reentry must not rebind the original comparison.
        out.push_back(99);
        return true;
    }));
    auto revised=live::currentArchive();
    VERIFY(won && caller.snapshot==revised.snapshot && revised.snapshot && revised.snapshot->id==9 && revised.directory==original.directory);
    sd::Records decoded;
    VERIFY(sd::Decode(original.snapshot->bytes,decoded) && decoded==records);
    records.at("test.owner").bytes[0]=42;
    VERIFY(sd::Decode(revised.snapshot->bytes,decoded) && decoded==records);
    VERIFY(wheelTest(revised,routes,records)==0);
    VERIFY(menu_test::run(live::currentArchive())==0);
    revised=live::currentArchive();
    VERIFY(live::stillActive(original.key,original.directory,9));
    VERIFY(!live::reviseMenus(original,change));
    VERIFY(!live::reviseMenus(revised,[&](auto in,auto& out) {
        es::pass.begin();
        return change(in,out);
    }));
    VERIFY(!live::stillActive(original.key,original.directory,9));
    VERIFY(!live::reviseMenus(revised,change) && live::currentArchive().snapshot==revised.snapshot);
    es::pass.finish();
    VERIFY(es::pass.take(empty,&token));
    es::pass.complete(token,9);
    VERIFY(!live::reviseMenus(revised,[&](auto in,auto& out) {
        return live::beginWorld(9) && change(in,out);
    }));
    VERIFY(!live::currentArchive().snapshot && !live::stillActive(world.key,directory,9));
    VERIFY(!live::stageWorld(old) && !live::active && !live::candidate);
    auto next=std::make_shared<ea::World>(world);
    auto replacement=std::make_shared<ea::Directory>(*directory);
    next->key.generation=replacement->generation=9;
    next->directory=replacement;
    VERIFY(live::stageWorld(next) && live::beginLoaded(next->key)==next);
    VERIFY(!live::stillActive(next->key,replacement,9));
    VERIFY(!live::finishLoaded(firstNotice,world.key) && live::candidate==next);
    VERIFY(live::finishLoaded(next,next->key));
    VERIFY(!live::stillActive(world.key,directory,9));
    VERIFY(!live::stillActive(next->key,directory,9));
    VERIFY(live::stillActive(next->key,replacement,9) && !live::stageWorld(next));
    VERIFY(routes.apply(live::currentArchive(),assets[1],click,pinDispatch)==Result::Rejected);
    VERIFY(live::beginWorld(10) && !live::active);
    auto interrupted=std::make_shared<ea::World>(world);
    auto previous=std::make_shared<ea::Directory>(*directory);
    interrupted->key.generation=previous->generation=10;
    interrupted->directory=previous;
    VERIFY(live::stageWorld(interrupted) && live::beginLoaded(interrupted->key)==interrupted);
    // A native subscriber starts a new sort before returning to Loaded.
    es::pass.begin();
    es::pass.finish();
    VERIFY(es::pass.take(empty,&token));
    es::pass.complete(token,10);
    VERIFY(!live::finishLoaded(interrupted,interrupted->key) && !live::active &&
        interrupted->state==ea::World::State::Failed && !live::currentArchive().directory);
    VERIFY(live::beginWorld(11));
    interrupted->key.generation=previous->generation=11;
    interrupted->state=ea::World::State::Consumed;
    VERIFY(!live::stageWorld(interrupted) && !live::candidate);
    std::puts("Enum archive notification: nested call, superseded world and changed source receipt rejected");
    live::latestGeneration=0;
    job[16]=1;
    VERIFY(!rejected.publish(world.key,9));
    VERIFY(!world.settled(world.key));
    job[16]=0;
    loader[0xc8/8]=1;
    VERIFY(!world.settled(world.key));
    loader[0xc8/8]=0;
    job[9]=1;
    VERIFY(!world.settled(world.key));
    return 0;
}
#include "region_replacement_owners.inl"
#include "region_pools.inl"
#include "region_xml.inl"
#include "item_allocation.inl"
#include "../enum_cache_group.h"
int regionalCacheTest(const nmb_test::OfflineImage& file,bool steam) {
    namespace sch=es::scheduler;
    using P=nmb::region::RewardPass;
    using Byte=unsigned char;
    using pool_test::put;
    namespace pt=pool_test;
    namespace visit=pool_test::visitor_rewards;
    auto image=file.base;
    alignas(8) Byte owner[0x1600]{},nativeWorker[0x50]{},context[0x3f0]{},meta[0x350]{},
        manager[0x158]{},sessionData[32]{},regionData[0x1240]{},random[0x90]{};
    void *methods[8]{},*contextTable[4]{},*managerTable[62]{};
    methods[7]=reinterpret_cast<void*>(&pt::noGroup);
    methods[3]=reinterpret_cast<void*>(&pt::lookup);
    methods[5]=reinterpret_cast<void*>(&pt::byType);
    contextTable[3]=reinterpret_cast<void*>(&pt::inactive);
    managerTable[61]=reinterpret_cast<void*>(&pt::sessionId);
    auto tablePtr=methods;
    auto reg=reinterpret_cast<Byte*>(&tablePtr);
    put(owner,0x15f8,nativeWorker);
    put(nativeWorker,0x40,reg);
    put(meta,0x50,context);
    put(meta,0x348,random);
    put(context,0,contextTable);
    put(context,0x18,meta);
    put(context,0x20,4u);
    put(context,0x208,manager);
    put(manager,0,managerTable);
    pt::bind(pt::session,0x2c0,sessionData);
    pt::bind(pt::regionAsset,0x2bf,regionData);
    put(sessionData,0x10,222u);
    auto cacheCell=steam?0x62da320:0x62d5050;
    auto metaCell=steam?0x62bc260:0x62b6f80;
    VERIFY(pt::install(file,cacheCell,owner) && pt::install(file,cacheCell+16,reg) &&
           pt::install(file,metaCell,meta+8));
    auto tls=reinterpret_cast<Byte*>(*reinterpret_cast<uintptr_t*>(__readgsqword(0x58)));
    VERIFY(tls+0x1568>=pt::storage && tls+0x15b0<=pt::storage+sizeof pt::storage &&
           !sch::field<Byte*>(tls,0x1580));
    put(tls,0x1580,context);
    visit::Row links[]{{192728,0,1,1,1,0},{192729,0,1,1,1,0},
                       {190615,0,1,1,1,0},{190617,0,1,1,1,0}};
    for (unsigned i=0;i<4;++i) {
        auto& pool=visit::pools[i+1];
        pt::bind(pool.asset,0x2bd,pool.property);
        put(pool.property,0x10,links+i);
        put(pool.property,0x18,links+i+1);
        put(pool.property,0x20,links+i+1);
    }
    for (uint16_t i=0;i<2;++i) {
        auto& item=visit::items[i];
        pt::bind(item.asset,0x2e1,item.property);
        put(item.property,0x10,uint16_t{4});
        put(item.property,0x18,i);
    }
    pt::rewardLookup=visit::asset;
    auto resolve=reinterpret_cast<es::draw::Routes::Resolver>(image+(steam?0xf6c530:0xf68b90));
    auto draw=[&](uint16_t ordinal,uint32_t expected) {
        const bool enclosing=es::draw::Scope::resolving();
        alignas(16) Byte request[0x130]{},output[12]{};
        put(request,0,output);
        put(request,8,output);
        put(request,16,output+12);
        put(regionData,0x18,ordinal);
        resolve(request,190130,0,0,0,0,0,0);
        return sch::field<Byte*>(request,8)==output+(expected?12:0) &&
               sch::field<uint32_t>(output,4)==expected && es::draw::Scope::resolving()==enclosing;
    };
    namespace rr=pool_test::reward_regions;
    auto walks=[&](unsigned width,unsigned extra) {
        auto expand=reinterpret_cast<nmb::region::walks::Expand>(image+(steam?0xadde40:0xada4a0));
        auto list=reinterpret_cast<nmb::region::walks::List>(image+(steam?0xaddb00:0xada160));
        // A missing root reaches the separate third unwind interval.
        pt::walkLookups=0;
        pt::walkLookupSite=image+(steam?0xaddf89:0xada5e9);
        expand(0xabcdef,0,nullptr,0,nullptr);
        pt::walkLookupSite=nullptr;
        if (pt::walkLookups!=1) return false;
        uint32_t entries[][3]{{190130,0,0},{190130,1,0}};
        Byte input[0x28]{};
        put(input,0x10,entries);
        put(input,0x18,entries+2);
        for (bool indirect:{false,true}) {
            pt::leafCount=pt::walkLookups=0;
            pt::leafSite=image+(steam?0xadde6d:0xada4cd);
            pt::walkLookupSite=image+(indirect?(steam?0xaddbff:0xada25f):(steam?0xaddf1f:0xada57f));
            if (indirect) list(input,0,nullptr,0,nullptr);
            else expand(190130,0,nullptr,0,nullptr);
            pt::walkLookupSite=pt::leafSite=nullptr;
            if (pt::walkLookups!=width || pt::leafCount!=(width==9?2u:1u) ||
                pt::walkLeaves[0]!=190615 || (width==9 && pt::walkLeaves[1]!=(extra==1?190615u:190617u))) return false;
        }
        // Supply existing GUID and category nodes. Let the original code
        // allocate and link the first result for the extra Region only.
        for (bool indirect:{false,true}) {
            alignas(8) Byte destination[64]{},byGuid[88]{},byKind[88]{},head[32]{};
            Byte* buckets[]{byGuid,byGuid,byKind,byKind,head,head};
            put(destination,0x18,buckets);
            put(byGuid,0x10,190617u);
            put(byGuid,0x18+0x18,buckets+2);
            put(byKind,0x10,uint16_t{2});
            Byte* results=byKind+0x18;
            put(results,0,1.0f);
            put(results,8,head);
            put(results,0x18,buckets+4);
            put(results,0x38,uint64_t{1});
            put(head,0,head);
            put(head,8,head);
            uint32_t payload[]{7,11,0xff};
            namespace heap=pool_test::child_test;
            const auto before=heap::issued,freed=heap::released;
            pt::rewardLookup=[](uint32_t guid)->void* {
                return guid==190615?nullptr:visit::asset(guid);
            };
            if (indirect) list(input,2,payload,37,destination);
            else expand(190130,2,payload,37,destination);
            pt::rewardLookup=visit::asset;
            const bool inserted=width==9 && extra==2;
            Byte* node=sch::field<Byte*>(head,0);
            if (heap::invalid || heap::issued!=before+inserted || heap::released!=freed ||
                sch::field<uint64_t>(results,0x10)!=unsigned(inserted) ||
                node!=sch::field<Byte*>(head,8) || node!=buckets[4] || node!=buckets[5] ||
                (node!=head)!=inserted) return false;
            if (inserted) {
                if (sch::field<Byte*>(node,0)!=head || sch::field<Byte*>(node,8)!=head ||
                    sch::field<uint32_t>(node,0x10)!=37 || memcmp(node+0x14,payload,sizeof payload)) return false;
                heap::release(node,32);
                if (heap::invalid || heap::released!=freed+1) return false;
            }
        }
        void* predicateMethods[]{reinterpret_cast<void*>(rr::copyCallback),nullptr,
            reinterpret_cast<void*>(rr::accept),nullptr,reinterpret_cast<void*>(rr::releaseCallback)};
        auto validate=reinterpret_cast<nmb::region::walks::Validate>(image+(steam?0xa64d90:0xa61440));
        alignas(16) Byte callback[64]{};
        put(callback,0,predicateMethods);
        put(callback,0x38,callback);
        rr::reject=UINT32_MAX;
        rr::calls=rr::copies=rr::destroyed=0;
        if (!validate(190130,callback) || rr::copies+1!=rr::destroyed || rr::calls!=width) return false;
        for (unsigned i=0;i<width;++i)
            if (rr::leaves[i]!=(i==1?190615u:i==8?(extra==1?190615u:190617u):0u)) return false;
        return true;
    };
    auto& cache=*sch::binding.load();
    auto& worker=cache.worker();
    VERIFY(nmb::region::property_hooks::current()==&worker && !es::installed && !es::catalog.load());
    es::installed.emplace(image,nmb::unique_types::layout(steam));
    es::enabled=true;
    auto selected=std::make_shared<es::Catalog>();
    NmbRegionAddition row{"Creator","North",12,8};
    VERIFY(selected->regions.append(&row,1));
    es::catalog.store(selected);
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1},pad{};
        Node *child{},*next{};
    };
    Node root{0,"Extra"},group{0,"RewardPools"},north{0,"North"},pool{0,"RewardPool"};
    root.child=&group;
    Node stock{0,"Moderate"},value{0,"RewardPool","193230"};
    stock.child=&value;
    stock.next=&north;
    group.child=&stock;
    north.child=&pool;
    alignas(8) Byte reader[0x140]{},property[0x38]{},job{},buffer{},argument{};
    void* stack[8]{};
    put(reader,8,stack);
    put(reader,0x10,stack);
    put(reader,0x18,stack+8);
    put(reader,0x20,&root);
    put(reader,0x138,&root);
    reader[0x91]=1;
    auto table=image+(steam?0x52ef7f0:0x52ec160);
    alignas(8) Byte nested[0x38]{};
    put(nested,0,table);
    put(property,0,table);
    pt::bind(visit::pools[0].asset,0x2ba,property);
    put(property,0x30,UINT64_MAX);
    auto read=sch::field<Byte(*)(Byte*,Byte*)>(table,8);
    auto caller=steam?0xa67f04u:0xa645b4u;
    P::Sample empty{owner,owner,nativeWorker};
    P::Sample done{owner,owner,nativeWorker,reg,reg,2,2};
    P::Sample joined{owner,owner,nativeWorker,reg,reg};
    nmb::region::RewardCatalog::Lease previous;
    P::Ticket last;
    es::pass.begin();
    for (uint64_t receipt:{11,12,13}) {
        VERIFY(!worker.pin(last,joined) && !es::publishedCatalog());
        es::pass.finish();
        es::Sources sources;
        uint64_t token{};
        VERIFY(es::pass.take(sources,&token));
        es::pass.complete(token,receipt,&selected->regions,&selected->items,&selected->trees);
        auto ticket=cache.start(caller,empty);
        VERIFY(ticket && !worker.pin(last,joined));
        if (last) VERIFY(worker.release(property)==last && worker.release(nested)==last);
        pool.value=receipt==12?"193231":"193230";
        for (unsigned kind:{0u,1u}) {
            P::Job task{&job,nativeWorker,&buffer,&argument,kind};
            VERIFY(worker.enqueue(ticket,task));
            P::Dispatch dispatch(worker,task);
            unsigned pc=kind?0x2044b7a:0x20448e0;
            auto load=[&](Byte* registry) -> Byte {
                if (registry!=reg) return 0;
                if (kind) return 1;
                if (!read(property,reader)) return 0;
                pool.value="193231";
                // Keep the child free of the stock link to its own GUID.
                group.child=&north;
                auto result=read(nested,reader);
                group.child=&stock;
                return result;
            };
            VERIFY(sch::loadAt(image+pc+sch::shift(),pc,load,reg));
        }
        VERIFY(ticket->populated(property) && worker.started(ticket,done) &&
               worker.join(ticket,0x2037ede+sch::shift(),done) && worker.finish(ticket,caller+8,joined));
        auto rows=worker.pin(ticket,joined);
        auto expected=receipt==12?193231u:193230u;
        VERIFY(rows && sch::field<unsigned>(rows->lookup(property),0x30)==expected &&
               sch::field<uint64_t>(property,0x30)==UINT64_MAX);
        if (previous) VERIFY(sch::field<unsigned>(previous->lookup(property),0x30)!=expected);
        VERIFY(es::draw::pin()==rows && draw(8,receipt==12?190617:190615) && draw(1,190615));
        VERIFY(draw(32,0) && draw(UINT16_MAX,0) && walks(9,receipt==12?2:1));
        put(nativeWorker,0x40,static_cast<Byte*>(nullptr));
        VERIFY(!es::draw::pin() && draw(8,0) && draw(1,190615) && walks(8,0));
        put(nativeWorker,0x40,reg);
        {
            P::Load foreign(worker);
            VERIFY(!es::draw::pin() && draw(8,0));
        }
        VERIFY(es::draw::pin()==rows);
        if (receipt==11) {
            // The first Region lookup opens the next sort. An independent
            // nested request loses the table, but 192728 must retain it
            // when the original resolver recurses with its own output.
            auto& second=visit::pools[3];
            pt::bind(second.asset,0x2ba,nested);
            put(second.asset,10,uint16_t{0x2bd});
            put(second.asset,0x18,second.property);
            put(second.asset,0x28,uint64_t{2});
            bool switched=false;
            static thread_local const std::function<void()>* action;
            const std::function<void()> reopen=[&] {
                es::pass.begin();
                switched=!es::draw::pin() && draw(8,0);
            };
            action=&reopen;
            pt::duringRegion=+[]{pt::duringRegion=nullptr; (*action)();};
            VERIFY(draw(8,190617) && switched && !pt::duringRegion && !es::draw::pin());
            action=nullptr;
            pt::bind(second.asset,0x2bd,second.property);
            VERIFY(draw(8,0) && draw(1,190615));
        } else if (receipt==12) {
            // Deliberately change the thread error when a lease is freed.
            nmb::region::RewardCatalog::Lease releasing(rows.get(),[keep=rows](auto) mutable {
                keep.reset();
                SetLastError(771);
            });
            auto body=+[](Byte*,uint32_t,Byte,Byte,Byte,Byte,Byte,Byte){SetLastError(772);};
            VERIFY(es::draw::Scope::resolve(std::move(releasing),false,body,property,0,0,0,0,0,0,0));
            VERIFY(GetLastError()==772);
            // The first leaf starts a new sort and a separate validation.
            // That validation sees only eight stock cells per property.
            // Native recursion in the outer call still sees nine per row.
            auto& second=visit::pools[1];
            pt::bind(second.asset,0x2ba,nested);
            static thread_local const std::function<bool(uint32_t)>* predicate;
            auto accept=+[](void*,const uint32_t* guid){return (*predicate)(*guid);};
            void* callbackTable[]{reinterpret_cast<void*>(rr::copyCallback),nullptr,
                reinterpret_cast<void*>(accept),nullptr,reinterpret_cast<void*>(rr::releaseCallback)};
            auto check=[&] {
                alignas(16) Byte callback[64]{};
                put(callback,0,callbackTable);
                put(callback,0x38,callback);
                auto validate=reinterpret_cast<nmb::region::walks::Validate>(image+(steam?0xa64d90:0xa61440));
                return validate(190130,callback) && !sch::field<void*>(callback,0x38);
            };
            unsigned outer{},inner{};
            const std::function<bool(uint32_t)> stockOnly=[&](uint32_t guid) {
                ++inner;
                return !guid;
            };
            const std::function<bool(uint32_t)> withExtra=[&](uint32_t guid) {
                auto i=outer++;
                if (!i) {
                    es::pass.begin();
                    auto prior=std::exchange(predicate,&stockOnly);
                    auto ok=!es::draw::pin() && check() && inner==15;
                    predicate=prior;
                    if (!ok) return false;
                }
                return guid==(i==9 || i==16?190617u:0u);
            };
            predicate=&withExtra;
            rr::copies=rr::destroyed=0;
            VERIFY(check() && outer==17 && inner==15 && rr::copies+2==rr::destroyed);
            predicate=nullptr;
            pt::bind(second.asset,0x2bd,second.property);
        } else {
            // The 2BD helper re-enters direct expansion for each row.
            // Start the next sort inside its first group lookup.
            auto& second=visit::pools[3];
            pt::bind(second.asset,0x2ba,nested);
            // Link 192728 both directly and through a group of one.
            // The group's Standard property supplies the GUID to Vanilla.
            alignas(8) Byte member[64]{},standard[32]{},groupData[24]{};
            pt::bind(member,3,standard);
            put(standard,0x10,192728u);
            Byte* members[]{member};
            put(groupData,8,members);
            put(groupData,16,members+1);
            static thread_local Byte* groupEntry;
            groupEntry=groupData;
            methods[7]=reinterpret_cast<void*>(+[](void* source,uint32_t key)->void* {
                pt::noGroup(source,key);
                return key==42?groupEntry:nullptr;
            });
            links[0].group=42;
            const std::function<void()> restart=[] {es::pass.begin();};
            pt::openingLink=&restart;
            pt::leafSite=image+(steam?0xadde6d:0xada4cd);
            pt::leafCount=0;
            auto expand=reinterpret_cast<nmb::region::walks::Expand>(image+(steam?0xadde40:0xada4a0));
            expand(190130,0,nullptr,0,nullptr);
            VERIFY(!pt::openingLink && !es::draw::pin() && pt::leafCount==4);
            for (unsigned i=0;i<4;++i) VERIFY(pt::walkLeaves[i]==190617);
            pt::leafCount=0;
            expand(190130,0,nullptr,0,nullptr);
            VERIFY(!pt::leafCount);
            methods[7]=reinterpret_cast<void*>(&pt::noGroup);
            groupEntry=nullptr;
            links[0].group=0;
            pt::leafSite=nullptr;
            pt::bind(second.asset,0x2bd,second.property);
            es::pass.finish();
            VERIFY(es::pass.take(sources,&token));
        }
        previous=rows;
        last=ticket;
    }
    VERIFY(worker.release(property)==last && worker.release(nested)==last && !worker.pin(last,joined));
    VERIFY(draw(8,0) && draw(1,190615));
    put(tls,0x1580,static_cast<Byte*>(nullptr));
    pt::rewardLookup=nullptr;
    VERIFY(pt::install(file,cacheCell,nullptr,reinterpret_cast<uintptr_t>(owner)) &&
           pt::install(file,cacheCell+16,nullptr,reinterpret_cast<uintptr_t>(reg)) &&
           pt::install(file,metaCell,nullptr,reinterpret_cast<uintptr_t>(meta+8)));
    es::enabled=false;
    es::catalog.store(nullptr);
    es::installed.reset();
    es::pass.begin();
    es::pass.finish();
    es::Sources emptySources;
    uint64_t finalToken{};
    VERIFY(es::pass.take(emptySources,&finalToken));
    es::pass.complete(finalToken,10);
    return 0;
}
int cacheGroupTest(nmb::HookRegistry& registry,const nmb_test::OfflineImage& file,bool steam) {
    auto image=file.base;
    namespace group=es::cache_group;
    namespace sch=es::scheduler;
    const auto delta=steam?0x39b0u:0;
    const auto count=registry.hooks().size();
    VERIFY(count==14 && !group::prepare(registry,image,!steam,true) && !group::walks);
    // Reject a conflict on the very last XML field without retaining
    // earlier scheduler, text, weight or shared token registrations.
    VERIFY(sch::coldRoute(image,steam));
    for (auto target:{steam?0xe1397u:0xe041fu,steam?0xdf689u:0xdf3e9u,steam?0xe14c8u:0xe0550u,
                      steam?0xade02fu:0xada68fu,steam?0xadded3u:0xada533u,0x2044830u+delta,0x2365060u+delta,0x2365070u+delta,0x2298a30u+delta,0x50c20u}) {
        auto collision=registry;
        collision.reserve(image+target,0,1);
        VERIFY(!group::prepare(collision,image,steam,true) && !group::walks && !group::properties && !group::text.routes && !group::cache &&
            !group::owner && !sch::binding && !sch::checked && !group::owns(image+0x2044830+delta) &&
            collision.hooks().size()==count && collision.reservations().size()==1 && !collision.rejection());
    }
    nmb::HookRegistry probe;
    bool visited=false;
    VERIFY(!nmb::enum_xml::Tokens::require(probe,image+0x1000,[&] {visited=true;return false;}) && visited);
    VERIFY(group::prepare(registry,image,steam,true) && registry.hooks().size()==count+45 &&
           !group::prepare(registry,image,steam) && !group::prepared(registry) && !group::publish(registry));
    nmb::HookRegistry reserved;
    VERIFY(!group::reserve(registry,registry) && group::reserve(registry,reserved));
    VERIFY(reserved.hooks().size()==45 && !reserved.reservations().empty() &&
           reserved.reservations().size()==registry.reservations().size());
    for (const auto& spec:reserved.hooks()) VERIFY(group::owns(spec.target));
    for (auto addr:{reserved.reservations().back().begin,
                   reinterpret_cast<uintptr_t>(reserved.hooks().back().target)}) {
        nmb::HookRegistry blocked;
        blocked.reserve(reinterpret_cast<void*>(addr),0,1);
        VERIFY(!group::reserve(registry,blocked) && blocked.hooks().empty() && blocked.reservations().size()==1);
    }
    nmb::HookRegistry builtin;
    nmb::ReserveModuleParentSites(builtin,image,steam);
    nmb::unique_types::reserve(builtin,image,nmb::unique_types::layout(steam));
    ea::live::reserve(builtin,image,steam);
    VERIFY(group::reserve(registry,builtin));
    VERIFY(nmb::PrepareModuleParent(steam,image) && nmb::ModuleParentHooks().size()==1);
    VERIFY(registry.require(nmb::ModuleParentHooks().front()));
    auto conflict=reserved.hooks().back();
    conflict.id="competing.cache";
    void* original=nullptr;
    conflict.original=&original;
    nmb::HookRegistry rival;
    VERIFY(rival.require(conflict) && !group::reserve(registry,rival) &&
           rival.hooks().size()==1 && !rival.rejection() && rival.reservations().empty());
    size_t created=0;
    VERIFY(registry.create_all([&](const nmb::HookSpec& spec) {
        ++created;
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK;
    }) && created==60);
    auto substitute=[&](unsigned rva,auto target) {
        auto p=image+rva;
        return MH_CreateHook(p,reinterpret_cast<void*>(target),nullptr)==MH_OK && MH_EnableHook(p)==MH_OK;
    };
    VERIFY(substitute(steam?0x43d8d00:0x43d5420,pool_test::child_test::compareBytes) &&
           substitute(steam?0x43d8b60:0x43d5280,pool_test::child_test::zero) &&
           substitute(steam?0x43d82b0:0x43d49d0,pool_test::child_test::moveBytes) &&
           substitute(steam?0x43d5968:0x43d2088,pool_test::poolAllocate) &&
           substitute(steam?0x43d5960:0x43d2080,pool_test::child_test::release));
    VERIFY(group::prepared(registry) &&
           group::installWalks(registry)==MH_ERROR_UNSUPPORTED_FUNCTION);
    VERIFY(substitute(steam?0x2368630:0x2364c80,pool_test::reward_regions::zero) &&
           substitute(0x51370,pool_test::fold) && substitute(steam?0x43f1ee0:0x43ee600,pool_test::decimal));
    for (const auto& site:ea::live::hooks(nullptr)) {
        const auto* code=static_cast<const unsigned char*>(*site.original);
        VERIFY(code && !memcmp(code,site.target,5) && code[5]==0xff && code[6]==0x25 &&
            ea::read<void*>(code,11)==static_cast<unsigned char*>(site.target)+5);
    }
    VERIFY(ea::live::verified(image,steam) && group::prepared(registry) && !group::publish(registry));
    auto other=registry;
    VERIFY(!group::prepared(other) && !group::publish(other));
    // Enable one complete side, then all but the last hook of the other.
    unsigned queued{};
    for (const auto& spec:registry.hooks()) {
        if (!group::owns(spec.target) || strncmp(spec.id,"enum.cache.",11)) continue;
        VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
        ++queued;
    }
    auto dormant=[&] {
        return !group::publish(registry) && !sch::binding && !group::text.routes->ready() &&
               !nmb::region::property_hooks::provider;
    };
    VERIFY(queued==8 && MH_ApplyQueued()==MH_OK && dormant());
    void *last=nullptr,*reward=nullptr;
    for (const auto& spec:registry.hooks()) {
        if (!group::owns(spec.target) || !strncmp(spec.id,"enum.cache.",11)) continue;
        if (spec.target==image+0x2364ef0+delta) { reward=spec.target; continue; }
        if (spec.target==image+0x2298a30+delta) { last=spec.target; continue; }
        VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
        ++queued;
    }
    VERIFY(last && reward && queued==43 && MH_ApplyQueued()==MH_OK && dormant());
    VERIFY(MH_EnableHook(last)==MH_OK && dormant());
    VERIFY(MH_DisableHook(last)==MH_OK && MH_EnableHook(reward)==MH_OK && dormant());
    ++queued;
    for (const auto& spec:registry.hooks()) {
        if (group::owns(spec.target)) continue;
        VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
        ++queued;
    }
    VERIFY(queued==59 && MH_QueueEnableHook(last)==MH_OK && MH_ApplyQueued()==MH_OK);
    for (const auto& spec:registry.hooks()) {
        nmb::HookPatch patch{spec};
        VERIFY(NmbMinHookGetPatch(spec.target,&patch.address,patch.expected.data(),patch.expected.size(),&patch.size));
        VERIFY(patch.address==spec.target && patch.size==5 && !memcmp(spec.target,patch.expected.data(),5));
    }
    // A partial activation must leave the stock count and getter together.
    auto missingWalk=image+(steam?0xadde40:0xada4a0);
    VERIFY(dormant() && MH_DisableHook(missingWalk)==MH_OK &&
           group::installWalks(registry)==MH_ERROR_UNSUPPORTED_FUNCTION);
    for (auto& site:steam?nmb::region::walks::steamSites:nmb::region::walks::ubisoft) {
        auto stock=site.encoding(false);
        VERIFY(!memcmp(image+site.operand,stock.bytes,stock.size) && image[site.after-5]==0xe8);
    }
    VERIFY(MH_EnableHook(missingWalk)==MH_OK && group::installWalks(registry)==MH_OK &&
           group::installWalks(registry)==MH_ERROR_UNSUPPORTED_FUNCTION);
    // At this point publication can succeed. Simulate lost hooks without
    // running game code, restoring each before the next check.
    for (auto target:{last,reward}) {
        VERIFY(MH_DisableHook(target)==MH_OK && dormant() && !es::draw::routes->ready());
        VERIFY(MH_EnableHook(target)==MH_OK);
    }
    for (auto target:{image+(steam?0x2025c90:0x20222e0),image+(steam?0x2026190:0x20227e0),
                     image+(steam?0xf6c530:0xf68b90),image+(steam?0xadde40:0xada4a0),
                     image+(steam?0xaddb00:0xada160),image+(steam?0xa64d90:0xa61440),
                     image+(steam?0xaddd10:0xada370)}) {
        VERIFY(MH_DisableHook(target)==MH_OK && dormant() && !es::draw::routes->ready());
        VERIFY(MH_EnableHook(target)==MH_OK);
    }
    auto late=registry;
    registry.reserve(image+(steam?0xf6c60a:0xf68c6a),0,1);
    VERIFY(dormant() && !es::draw::routes->ready());
    registry=late;
    registry.reserve(image+0x2365060+delta,0,1);
    VERIFY(dormant());
    registry=late;
    registry.reserve(image+0x2037ecf+delta,0,1);
    VERIFY(dormant());
    std::swap(registry,late);
    VERIFY(group::publish(registry) && !group::publish(registry) && group::text.routes->ready() &&
           sch::binding.load()==&*group::cache && !group::text.routes->current());
    VERIFY(replacement_test::concurrentOwners(image,steam)==0);
    VERIFY(regionalCacheTest(file,steam)==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    sch::binding=nullptr;
    VERIFY(!nmb::region::property_hooks::current());
    std::puts("XML cache group: 60 enabled, 45 jointly published, partial queues and late reservation rejected");
    return 0;
}
static int fixedTreeRemoval(unsigned char* base,bool steam) {
    using Removal=nmb::free_area::TreeRemoval;
    VERIFY(Removal::sites(base,steam) && !Removal::sites(base,!steam));
    VERIFY(ea::TreeRecords::validSize(48,32) && ea::TreeRecords::validSize(2368,2368) &&
           ea::TreeRecords::validSize(2560,2560) && ea::TreeRecords::validSize(65520,16));
    VERIFY(!ea::TreeRecords::validSize(0,16) && !ea::TreeRecords::validSize(16,31) &&
           !ea::TreeRecords::validSize(65536,16) && !ea::TreeRecords::validSize(16,65536));

    // Vanilla queues type 1 for an extended tile. A removal must debit
    // the observed type once, without borrowing another cell or world.
    unsigned char manager[0xc8]{};
    auto grid=manager+0xa0;
    auto readPC=base+(steam?0x8d4b78:0x8d1228);
    auto queuePC=base+(steam?0x8d4bd0:0x8d1280);
    struct Result { unsigned writes{},checks{}; uint16_t type{}; } result;
    Removal::Append record=[](void* queue,int,int,uint16_t type,unsigned char) {
        auto& out=*static_cast<Result*>(queue);
        ++out.writes;
        out.type=type;
    };
    auto enqueue=[&](bool allowed) {
        Removal::append(record,&result,18,32,1,0,queuePC,[&](unsigned char raw) {
            ++result.checks;
            return allowed && raw==255;
        });
    };
    {
        Removal frame(base,steam,manager,18,32);
        Removal::observe(grid,18,32,255,readPC);
        enqueue(true);
        enqueue(true);
        VERIFY(result.checks==1 && result.writes==1 && result.type==255);
    }
    result={};
    {
        Removal frame(base,steam,manager,18,32);
        Removal::observe(grid,18,32,255,readPC);
        enqueue(false);
        VERIFY(result.checks==1 && !result.writes);
    }
    result={};
    {
        Removal frame(base,steam,manager,18,32);
        Removal::observe(grid,19,32,255,readPC);
        enqueue(true);
        VERIFY(!result.checks && !result.writes);
    }
    {
        Removal frame(base,steam,manager,18,32);
        Removal::observe(grid,18,32,0,readPC);
        enqueue(false);
        VERIFY(!result.checks && result.writes==1 && result.type==1);
    }
    return 0;
}

// No source callback, archive callback or ModID. Only the loader sorts
// delimit generations. The registry pointer is an opaque fixture identity.
static int fixedCatalog(nmb_test::OfflineImage& file,bool steam) {
    auto base=file.base;
    VERIFY(es::prepare(nullptr,steam,base) && ea::live::prepare(nullptr,steam,base));
    VERIFY(fixedTreeRemoval(base,steam)==0);
    const auto festivalReader=base+(steam?0x227c310:0x2278960);
    VERIFY(nmb::festivals::MaskRead::matches(festivalReader,steam) &&
           !nmb::festivals::MaskRead::matches(festivalReader,!steam));
    VERIFY(!es::Catalog::makeFixed(base,!steam,NMB_SOURCE_SOCKETS) &&
           !es::Catalog::makeFixed(base,steam,NMB_SOURCE_ALL));
    for (uint32_t modeId=1;modeId<=4;++modeId) {
        auto check=es::Catalog::makeFixed(base,steam,modeId);
        VERIFY(check && check->fixed && check->items && !check->regions.count &&
               check->items->groupCount(true)==65450 && check->items->groupCount(false)==65509 &&
               check->items->rows().size()==(NmbSourceHasItems(modeId)?21u:0u) &&
               bool(check->trees)==bool(NmbSourceHasTrees(modeId)));
    }
    auto selected=es::Catalog::makeFixed(base,steam,NMB_SOURCE_SOCKETS_TREES_ITEMS);
    auto& plan=es::installed.emplace(base,nmb::unique_types::layout(steam));
    VERIFY(MH_Initialize()==MH_OK && plan.buildFixed(89) &&
           NmbStartupEdit(plan.apply,&plan)==MH_OK && plan.matches());
    nmb::module_parent::typeCount.store(plan.count,std::memory_order_release);
    VERIFY(!ea::live::owner);
    es::catalog.store(selected);
    es::logLine=report;
    namespace live=ea::live;
    int a{},b{},control{};
    uintptr_t manager[100]{},loader[48]{},job[20]{};
    manager[0x2d0/8]=reinterpret_cast<uintptr_t>(job);
    job[9]=1ull|(15ull<<32);
    auto putRegistry=[&](void* ptr) {
        DWORD old{},ignored{};
        auto cell=base+plan.l.registry;
        if(!VirtualProtect(cell,sizeof ptr,PAGE_READWRITE,&old)) return false;
        memcpy(cell,&ptr,sizeof ptr);
        return VirtualProtect(cell,sizeof ptr,old,&ignored)!=0;
    };
    sd::MetaField missing{sd::FieldStatus::Missing};
    VERIFY(es::publishFixed(es::pass.claimRestore(),selected,0));
    VERIFY(!es::publishedCatalog() && !es::pass.claimRestore() && putRegistry(&a));
    es::enabled=true;
    VERIFY(es::publishedCatalog()==selected);
    ea::WorldKey cold{1,loader,manager,{&a,&control}};
    auto stock=live::stageSelected(cold,missing);
    VERIFY(stock && !stock->regions);
    auto regional=std::make_shared<es::Catalog>(*selected);
    VERIFY(nmb::region::RegionTable::makeFixed(base,steam,regional->regions));

    auto previous=es::pass.treeRows();
    live::ArchiveView before;
    uint64_t generation=1;
    const auto regular=selected;
    for (auto current:{regular,regional}) for (auto world:{&a,&b,&a}) {
        if (selected!=current) {
            VERIFY(putRegistry(&a) && es::publishedCatalog()==selected && live::stageSelected(cold,missing));
            es::catalog.store(current);
            VERIFY(!es::publishedCatalog() && !live::stageSelected(cold,missing));
            selected=current;
        }
        ea::WorldKey key{++generation,loader,manager,{world,&control}};
        VERIFY(previous);
        es::pass.begin();
        VERIFY(!es::publishedCatalog() && !es::pass.treeRows() && !ea::live::stageSelected(key,missing));
        VERIFY(!before.permitsTree(*previous,255) && !es::pass.claimRestore());
        if (before.directory) VERIFY(!live::stillActive(before.key,before.directory,before.directory->receipt));
        VERIFY(putRegistry(world));
        es::finishSelection();
        auto rows=es::pass.treeRows();
        VERIFY(es::publishedCatalog()==selected && rows && rows!=previous && rows->definitions()==selected->trees);
        auto dir=ea::live::stageSelected(key,missing);
        VERIFY(dir && dir->receipt==es::pass.published() && dir->generation==generation && dir->freeAreas &&
               dir->envelope.empty() && dir->recordOwner.empty() && !dir->count &&
               bool(dir->regions)==(selected==regional));
        if (dir->regions) {
            VERIFY(dir->regions->registered==24 && dir->regions->names.matchesPrefix(selected->regions));
            for (uint16_t pos=8;pos<32;++pos) {
                uint16_t decoded{};
                VERIFY(dir->regions->active.outgoing(pos)==pos+4 &&
                       dir->regions->active.incoming(uint16_t(pos+4),decoded) && decoded==pos);
            }
            VERIFY(!dir->regions->active.outgoing(32));
            using namespace nmb::region;
            const RegionAsset index[]{{100,8},{101,31}};
            const RegionAsset duplicate[]{{100,8},{101,31},{102,8}};
            const RegionName names[]{{8,"","Mod4"},{31,"","Mod27"}};
            PinRoutes routes(dir,index,index,names);
            VERIFY(routes.restorable(8) && routes.restorable(31) && !routes.restorable(9) &&
                   !routes.restorable(7) && !routes.restorable(32));
            VERIFY(!PinRoutes(dir,duplicate,index,names).restorable(8) &&
                   !PinRoutes(dir,index,duplicate,names).restorable(8));
        }
        std::array<uint8_t,256> input{},output{};
        for(size_t i=0;i<input.size();++i) input[i]=static_cast<uint8_t>(i);
        VERIFY(dir->freeAreas->translate(input,output,true) && output==input);
        output.fill(0);
        VERIFY(dir->freeAreas->translate(input,output,false) && output==input);
        VERIFY(dir->freeAreas->permitsTree(*rows,255) && !dir->freeAreas->permitsTree(*rows,256));
        auto pending=std::make_shared<ea::World>();
        pending->key=key;
        pending->directory=dir;
        pending->frozen=live::freezeWorld(*dir);
        pending->job=job;
        pending->state=ea::World::State::Consumed;
        VERIFY(live::beginWorld(generation) && live::stageWorld(pending) &&
               live::beginLoaded(key)==pending && live::finishLoaded(pending,key));
        before=live::currentArchive();
        VERIFY(before.directory==dir && bool(before.snapshot)==bool(dir->regions) &&
               before.permitsTree(*rows,255) && !before.permitsTree(*previous,255));
        if (before.snapshot) VERIFY(before.snapshot->field==sd::FieldStatus::Missing && before.snapshot->bytes.empty());
        std::vector<uint8_t> foreign{7,0,9};
        auto retained=ea::live::stageSelected(key,{sd::FieldStatus::Present,0,0,foreign});
        VERIFY(retained && retained->envelope==foreign && !ea::live::stageSelected(key,{}));
        auto preserved=live::freezeWorld(*retained);
        VERIFY(preserved && preserved->field==sd::FieldStatus::Present && preserved->bytes==foreign);
        VERIFY(putRegistry(nullptr) && !ea::live::stageSelected(key,missing));
        previous=rows;
    }
    VERIFY(putRegistry(&a));
    for (unsigned invalid=0;invalid<3;++invalid) {
        auto wrong=std::make_shared<es::Catalog>(*selected);
        if (!invalid) --wrong->regions.count;
        else if (invalid==1) ++wrong->regions.rows.back().id;
        else wrong->regions.rows.front().name[3]='5';
        es::pass.begin();
        es::catalog.store(wrong);
        es::finishSelection();
        VERIFY(!es::publishedCatalog() && !live::stageSelected(cold,missing) &&
               !nmb::region::ActiveRegions::makeFixed(base,steam,&wrong->regions));
    }
    VERIFY(putRegistry(nullptr));
    VERIFY(!es::dispatch && plan.matches() && !strcmp(plan.table->text[126],"Mod109"));
    es::enabled=false;
    es::pass.begin();
    es::catalog.store(nullptr);
    VERIFY(live::beginWorld(generation+1));
    VERIFY(MH_Uninitialize()==MH_OK);
    std::puts("Fixed catalog: four modes, A/B/A worlds, 24 Region routes, 256 tree values and foreign bytes");
    return 0;
}
namespace restore_test {
namespace archive=nmb::enum_archive::live;
namespace data=nmb::save_data;
static int scenario{};
static NmbMenuRestore borrowed{};
struct Source {
    bool stable=true;
    bool live() const { return stable; }
    bool get(uint32_t ordinal,archive::RestoreButtons& out) {
        if (ordinal!=31) return false;
        out.sizes[0]=1;
        out.slots.push_back({45,0,1,0});
        return true;
    }
    int valid(uint32_t guid) {
        if (scenario==2) stable=false;
        return guid==47?0:-1;
    }
};
static uint64_t dispatch(const char* id,const void* bytes,uint32_t size) noexcept {
    if (strcmp(id,NMB_CAP_FIXED_REGION_MENUS) || size!=sizeof borrowed) return 0;
    memcpy(&borrowed,bytes,size);
    const auto& h=borrowed.header;
    uint8_t input{};
    if (h.size!=size || h.phase!=NMB_ENUM_FIXED_MENU || h.generation!=17 ||
        h.source_sequence!=19 || !h.copy_record(&input,1) || input!=7) return 0;
    uint32_t sizes[3]{};
    NmbMenuButton slot{};
    if (borrowed.defaults(8,sizes,nullptr,0)!=0 ||
        borrowed.defaults(31,sizes,nullptr,0)!=1 || sizes[0]!=1 || sizes[1] || sizes[2]) return 0;
    if (scenario==3) ++sizes[1];
    if (scenario!=4 && borrowed.defaults(31,sizes,&slot,1)==1 && slot.building==45 &&
        borrowed.valid(47)==0 && scenario!=1) ++input;
    if (scenario==5) borrowed.defaults(31,sizes,nullptr,0);
    if (scenario==6) borrowed.valid(99);
    return h.freeze(&input,1,nullptr,0) && scenario!=7;
}
static int check() {
    auto base=std::make_shared<nmb::enum_archive::Directory>();
    base->generation=17;
    base->receipt=19;
    base->recordOwner="test.owner";
    data::Records rows{{"test.owner",{1,{7}}},{"test.other",{3,{9}}}};
    VERIFY(data::Encode(rows,base->envelope));
    const auto before=base->envelope;
    for (scenario=0;scenario<=7;++scenario) {
        nmb::enum_archive::Lease dir=base;
        Source source;
        archive::MenuRestore<Source> run{source};
        VERIFY(run.stage(dir,dispatch)==(scenario<2));
        VERIFY((dir!=base)==(scenario==0) && base->envelope==before);
        VERIFY(!nmb::enum_archive::current && !run.active && borrowed.valid(47)<0);
        data::Records after;
        VERIFY(data::Decode(dir->envelope,after) && after.size()==2 &&
               after.at("test.other").version==3 && after.at("test.other").bytes==rows.at("test.other").bytes &&
               after.at("test.owner").bytes.size()==1 && after.at("test.owner").bytes.front()==(scenario?7:8));
    }
    return 0;
}
}

namespace tracker_test {
namespace archive=nmb::enum_archive::live;
static int scenario{};
static NmbTrackerState borrowed{};
static uint64_t dispatch(const char* id,const void* bytes,uint32_t size) noexcept {
    if (strcmp(id,NMB_CAP_FIXED_REGION_MENUS) || size!=sizeof borrowed) return 0;
    memcpy(&borrowed,bytes,size);
    const auto& h=borrowed.header;
    if (h.size!=size || h.phase!=NMB_ENUM_FIXED_MENU || h.generation!=17 ||
        h.source_sequence!=19 || borrowed.peer!=15 || h.bytes>1) return 0;
    uint8_t bits[NMB_TRACKER_BYTES]{};
    uint8_t record{};
    if (scenario==1) borrowed.submit_bits(bits,sizeof bits);
    if (!h.copy_record(h.bytes?&record:nullptr,h.bytes)) return 0;
    if (borrowed.mode==NMB_TRACKER_SET && scenario!=2) bits[14]=8;
    if (scenario==3) bits[14]=16;
    if (!borrowed.submit_bits(bits,sizeof bits)) return 0;
    if (scenario==4) borrowed.submit_bits(bits,sizeof bits);
    if (scenario==5) return 1;
    if (borrowed.mode==NMB_TRACKER_SET || scenario==6) record=11;
    if (!h.freeze(record?&record:nullptr,record?1:0,nullptr,0)) return 0;
    return scenario!=7;
}
static int check() {
    uint8_t prior=7;
    auto run=[&](bool existing,bool write) {
        archive::TrackerReply reply;
        std::vector<uint8_t> result;
        auto raw=std::span<const uint8_t>(&prior,existing?1:0);
        if (!reply.exchange({17,19,raw},result,dispatch,15,write?1u:0u,write?115u:0u,write)) return false;
        return write?(result.size()==1 && result.front()==11 && reply.bits.back()==8):
            (result.size()==raw.size() && (!existing || result.front()==prior));
    };
    VERIFY(run(false,false) && run(true,false) && run(false,true) && run(true,true));
    for (scenario=1;scenario<=7;++scenario) {
        VERIFY(!run(true,scenario!=6));
        VERIFY(!archive::TrackerReply::pending && !nmb::enum_archive::current);
        VERIFY(!borrowed.submit_bits(&prior,1) && !borrowed.header.freeze(&prior,1,nullptr,0));
    }
    return 0;
}
}

int wmain(int argc,wchar_t** argv) {
    VERIFY(restore_test::check()==0);
    VERIFY(tracker_test::check()==0);
    const bool withCalls=argc==4 && !wcscmp(argv[3],L"index_calls");
    const bool guarded=withCalls || (argc==4 && !wcscmp(argv[3],L"index_guarded"));
    const bool index=argc==4 && (guarded || !wcscmp(argv[3],L"index") || !wcscmp(argv[3],L"index_original"));
    const bool joint=argc==4 && !wcscmp(argv[3],L"allocation_joint");
    const bool allocation=joint || (argc==4 && !wcscmp(argv[3],L"allocation"));
    const bool fixed=argc==4 && !wcscmp(argv[3],L"fixed");
    if(!fixed && !allocation && !index && argc!=3 && (argc!=4 || (wcscmp(argv[3],L"pools") && wcscmp(argv[3],L"bounds") && wcscmp(argv[3],L"xml")))) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    if(!steam && wcscmp(argv[2],L"ubisoft")) return 1;
    nmb_test::OfflineImage file;
    VERIFY(file.Load(argv[1],nmb::Profiles[steam].hash,true));
    if(fixed) return fixedCatalog(file,steam);
    if (argc==3) VERIFY(difficultyRecords()==0);
    VERIFY(queueTest()==0);
    if(allocation) return allocation_test::run(file,steam,joint);
    if(index) return region_xml_test::index(file,steam,guarded || !wcscmp(argv[3],L"index"),guarded,withCalls);
    if(argc==4 && !wcscmp(argv[3],L"xml")) return region_xml_test::run(file,steam);
    if(argc==4) return pool_test::run(file,steam,!wcscmp(argv[3],L"bounds"));
    auto b=file.base;
    VERIFY(!es::prepare(nullptr,!steam,b) && es::prepare(nullptr,steam,b));
    VERIFY(MH_Initialize()==MH_OK);
    nmb::HookRegistry registry;
    for(const auto& site:es::hooks(nullptr)) VERIFY(registry.require(site));
    VERIFY(registry.hooks().size()==2);
    VERIFY(!ea::live::prepare(nullptr,!steam,b) && ea::live::prepare(nullptr,steam,b));
    for (const auto& site:ea::live::hooks(nullptr)) VERIFY(registry.require(site));
    VERIFY(cacheGroupTest(registry,file,steam)==0);
    Fixture f;
    f.copy();
    es::Source result;
    VERIFY(es::capture(f.object,result,report));
    f.object[0x68]=1;
    bool skipped=false;
    VERIFY(!es::capture(f.object,result,report,&skipped) && skipped);
    VERIFY(lastLog.find("ModID=\"MyMod\" source=ZIP")!=std::string::npos);
    f.id="A\r\n\"B"; f.copy();
    es::Pass mixed;
    mixed.begin();
    mixed.add(f.object,report);
    VERIFY(lastLog.find("ModID=\"A???B\"")!=std::string::npos);
    f.id=std::string(256,'x'); f.copy();
    mixed.add(f.object,report);
    VERIFY(lastLog.find("ModID=\"<unknown>\"")!=std::string::npos);
    f.id="MyMod"; f.copy();
    f.object[0x68]=0;
    mixed.add(f.object,report);
    mixed.finish();
    es::Sources accepted;
    VERIFY(mixed.take(accepted) && accepted.size()==1 && accepted.front().id=="MyMod");
    // An unrepresentable ModID cannot claim a name. Keep the two valid
    // neighbours, but still reject an unreadable native string or root.
    es::Pass owners;
    owners.begin();
    owners.add(f.object,report);
    for (const auto& id:std::array<std::string,6>{"","A\r\nB","A\x7f",std::string("A\0B",3),
                                                  "\xc3\x28",std::string(256,'x')}) {
        f.id=id; f.copy();
        const auto before=logs;
        // The shared native module reader must not classify bad IDs as ZIPs.
        bool archive=true;
        VERIFY(!es::capture(f.object,result,report,&archive) && !archive && logs==before);
        owners.add(f.object,report);
        VERIFY(logs==before+1 && lastLog.find("invalid ModID")!=std::string::npos &&
               lastLog.find_first_of("\r\n")==std::string::npos);
    }
    f.id=std::string(255,'z'); f.copy();
    owners.add(f.object,report);
    owners.finish();
    VERIFY(owners.take(accepted) && accepted.size()==2 && accepted[0].id=="MyMod" && accepted[1].id==f.id);
    f.id="MyMod"; f.copy();
    owners.begin();
    owners.add(f.object,report);
    f.object[0xd8+5]='!'; // missing terminator in short-string storage
    owners.add(f.object,report);
    owners.finish();
    VERIFY(!owners.take(accepted));
    for (size_t length:{16u,256u}) {
        f.id=std::string(length,'z'); f.copy();
        memset(f.object+0xd8,0,sizeof(void*)); // null heap pointer, including oversized ID
        owners.begin();
        owners.add(f.object,report);
        owners.finish();
        VERIFY(!owners.take(accepted));
        f.copy();
        const size_t shortCapacity=length-1;
        memcpy(f.object+0xd8+24,&shortCapacity,sizeof shortCapacity);
        owners.begin();
        owners.add(f.object,report);
        owners.finish();
        VERIFY(!owners.take(accepted));
    }
    f.id="MyMod"; f.copy();
    f.sub=L"..\\bad"; f.copy();
    VERIFY(!es::capture(f.object,result,report));
    owners.begin();
    f.id.clear(); f.copy();
    owners.add(f.object,report);
    owners.finish();
    VERIFY(!owners.take(accepted)); // bad root takes precedence over empty ModID
    f.id="MyMod";
    f.sub=L"child"; f.copy();
    es::Sources selection;
    es::Pass p;
    p.add(f.object,report);
    VERIFY(!p.take(selection));
    p.begin(); p.add(f.object,report); p.add(nullptr,report); p.finish();
    VERIFY(!p.take(selection));
    p.begin(); p.add(f.object,report);
    VERIFY(!p.take(selection));
    p.finish();
    f.path=L"Changed"; f.id.clear();
    uint64_t token{};
    VERIFY(p.take(selection,&token) && selection.size()==1 && !p.take(selection));
    VERIFY(!p.published());
    p.complete(token,501);
    nmb::region::RegionTable trial;
    es::AllocationTable items;
    p.complete(token,502,&trial,&items);
    VERIFY(p.published()==501 && p.publishedFor(nullptr,nullptr)==501 &&
           !p.publishedFor(&trial,nullptr) && !p.publishedFor(&trial,&items));
    p.begin();
    p.complete(token,503);
    VERIFY(!p.published());
    p.finish();
    es::Sources empty;
    VERIFY(p.take(empty,&token));
    p.begin();
    p.complete(token,504);
    VERIFY(!p.published());
    VERIFY(!es::submit(nullptr,0));
    es::Plan plan{b,nmb::unique_types::layout(steam)};
    VERIFY(plan.buildBase() && NmbStartupEdit(plan.apply,&plan)==MH_OK);
    es::logLine=report; es::dispatch=receive;
    uintptr_t live=reinterpret_cast<uintptr_t>(&f);
    DWORD old{},ignored{};
    if(!VirtualProtect(b+plan.l.registry,sizeof live,PAGE_READWRITE,&old)) return 101;
    memcpy(b+plan.l.registry,&live,sizeof live);
    if(!VirtualProtect(b+plan.l.registry,sizeof live,old,&ignored)) return 102;
    VERIFY(restoreTest(plan,live)==0);
    VERIFY(treeDirectoryTest(plan,live)==0);
    {
        es::Catalog socket;
        es::TreeRows pending;
        for (mode=30;mode<=34;++mode) {
            auto receipt=es::publish(selection,plan,live,&socket.regions,false,&socket.items,
                                     &socket.trees,&pending,true,true,NMB_SOURCE_SOCKETS);
            VERIFY(!failed && receipt==(mode>=33?702u:0u) && plan.count==38);
            VERIFY(!socket.regions.count && !socket.trees && !pending && bool(socket.items)==(mode>=33));
        }
        VERIFY(socket.items->rows().empty() && socket.items->overlap().size()==1 &&
               socket.items->exclusive().size()==1);
        es::Catalog restricted;
        for (mode=35;mode<=38;++mode) {
            pending.reset();
            auto receipt=es::publish(selection,plan,live,&restricted.regions,false,&restricted.items,
                                     &restricted.trees,&pending,true,true,NMB_SOURCE_SOCKETS_TREES);
            VERIFY(!failed && receipt==(mode>=37?702u:0u) && plan.count==38);
            VERIFY(!restricted.regions.count && bool(restricted.trees)==(mode>=37) &&
                   bool(pending)==(mode>=37) && bool(restricted.items)==(mode>=37));
        }
        VERIFY(restricted.trees->tail().size()==1 && restricted.items->rows().empty() &&
               restricted.items->overlap().size()==1 && restricted.items->exclusive().size()==1);
        pending.reset();
        VERIFY(!es::publish(selection,plan,live,&restricted.regions,false,&restricted.items,
                            &restricted.trees,&pending,true,true,NMB_SOURCE_SOCKETS));
        mode=0;
    }
    es::publish(selection,plan,0);
    VERIFY(!calls && plan.count==38);
    // Do not dereference an altered live name pointer in an SDK callback.
    auto cell=&plan.table->text[1];
    const auto originalName=*cell;
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=nullptr;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    es::publish(selection,plan,live);
    VERIFY(!calls && plan.count==38);
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=originalName;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    es::AllocationTable allocations;
    VERIFY(!es::publish(selection,plan,live,nullptr,false,&allocations));
    for (mode=7;mode<=15;++mode) {
        auto before=allocations;
        auto receipt=es::publish(selection,plan,live,&trial,false,&allocations);
        VERIFY(!failed && receipt==((mode==12 || mode==13)?700u:0u) && plan.count==38);
        VERIFY(trial.count==unsigned(mode>=12) && bool(allocations)==(mode>=12));
        if (mode!=12) VERIFY(allocations==before);
        VERIFY(!es::allocationSubmit(nullptr,0) && !es::allocationEntry(0,nullptr));
    }
    trial={};
    for (mode=3;mode<=5;++mode) {
        VERIFY(!es::publish(selection,plan,live,&trial));
        VERIFY(!failed && !trial.count && plan.count==38);
    }
    mode=6;
    VERIFY(es::publish(selection,plan,live,&trial)==600);
    VERIFY(!failed && trial.count==1 && !strcmp(trial.rows[0].name,"South"));
    for (auto bad:{"","2bad","south","Count","INVALID","Mod3","moderate","dash-name"}) {
        NmbRegionAddition row{"MyMod","",13,9};
        strcpy_s(row.name,bad);
        VERIFY(!trial.append(&row,1) && trial.count==1);
    }
    NmbRegionAddition extra{"MyMod","Long",13,9};
    memset(extra.name,'x',sizeof extra.name);
    VERIFY(!trial.append(&extra,1) && !trial.append(&extra,24) && !es::regionSubmit(nullptr,0));
    mode=0;
    for (reservedId=65;reservedId<=66;++reservedId)
        VERIFY(!es::publish(selection,plan,live) && !failed && plan.count==38);
    reservedId=0;
    mode=1; VERIFY(!es::publish(selection,plan,live));
    VERIFY(!failed && plan.count==38);
    mode=2; VERIFY(!es::publish(selection,plan,live));
    VERIFY(!failed && plan.count==38);
    mode=0; VERIFY(es::publish(selection,plan,live)==501);
    VERIFY(!failed && calls==5 && plan.count==39 && !es::current && !es::submit(nullptr,0));
    VERIFY(nmb::module_parent::typeCount.load()==39 && !strcmp(plan.table->text[38],"Verified"));
    VERIFY(archiveTest(plan,live)==0);
    trial={};
    allocations.reset();
    for (mode=16;mode<=19;++mode) {
        VERIFY(es::publish(selection,plan,live,&trial,false,&allocations)==(mode==19?701u:0u));
        VERIFY(!failed && !es::current && !es::running.test());
        if (mode!=19) VERIFY(!trial.count && !allocations && plan.count==39);
    }
    VERIFY(trial.count==1 && allocations && allocations->rows().size()==21 && plan.count==40);
    VERIFY(!strcmp(trial.rows[0].name,"North") && !strcmp(allocations->rows()[0].name,"North") &&
           !strcmp(plan.table->text[39],"North") && allocations->rows().back().ordinal==63);
    // A skipped saved family leaves a gap. It never authorizes a
    // lookup by its numeric ID or a fallback to an unrelated process row.
    for (unsigned variant=0;variant<7;++variant) {
        ea::Directory projection;
        nmb::save_data::Record input{1,{1}};
        ea::Exchange exchange{variant==1?nullptr:&input,projection};
        exchange.registered=variant==2?41:variant==6?42:127;
        NmbEnumRoute rows[]{{68,39,126,1},{70,41,38,1}};
        if (variant==2 || variant==6) rows[0].process_ordinal=39;
        if (variant==3) rows[1].saved_ordinal=39;
        if (variant==4) rows[1].saved_ordinal=127;
        if (variant==5) rows[0].incoming=rows[1].incoming=0;
        ea::current=&exchange;
        const auto routeAccepted=ea::freeze(input.bytes.data(),1,rows,2);
        ea::current=nullptr;
        VERIFY(bool(routeAccepted)==(variant==0 || variant==6));
        if (variant==6) {
            VERIFY(projection.incoming(68)==39 && projection.outgoing(38)==70);
            continue;
        }
        if (routeAccepted) VERIFY(projection.incoming(67)==UINT16_MAX && projection.incoming(69)==UINT16_MAX &&
                             projection.incoming(68)==126 && projection.outgoing(38)==70 &&
                             projection.outgoing(39)==UINT16_MAX);
    }
    // The active XML prefix survives every failed or world-only confirmation.
    for (unsigned scenario=0;scenario<20;++scenario) {
        ea::Directory projected;
        nmb::save_data::Record input{1,{1}};
        ea::Exchange exchange{scenario==12?nullptr:&input,projected};
        exchange.image=plan.base;
        exchange.steam=steam;
        exchange.prefix=&trial;
        exchange.items=scenario==10 || scenario==11?nullptr:allocations;
        exchange.regionReceived=scenario!=1;
        ea::current=&exchange;
        std::array<NmbItemAllocationAddition,21> table{};
        std::copy(allocations->rows().begin(),allocations->rows().end(),table.begin());
        NmbEnumRoute rows[]{{65000,43,63,1},{57,44,43,0}};
        if (scenario==2) table[0].owner[0]='X';
        if (scenario==3) table[0].name[0]='X';
        if (scenario==4) rows[1].saved_id=65000;
        if (scenario==5) rows[1].process_ordinal=63;
        if (scenario==6) rows[0].saved_ordinal=44;
        if (scenario==7) rows[0].saved_id=56;
        if (scenario==8) rows[0].process_ordinal=64;
        if (scenario==9) {rows[0].incoming=0; rows[1].incoming=1;}
        if (scenario==11) rows[0].process_ordinal=43;
        if (scenario==13) rows[0].incoming=2;
        if (scenario==14) rows[0].saved_id=UINT16_MAX;
        auto ptr=scenario==15?reinterpret_cast<const NmbEnumRoute*>(1):rows;
        int ok{};
        if (scenario==16) ok=ea::freezeAllocations(0,nullptr,0,nullptr,0);
        else if (scenario==17) ok=ea::freezeAllocations(0,table.data(),21,nullptr,0);
        else if (scenario==18) ok=ea::freezeAllocations(1,table.data(),20,ptr,2);
        else if (scenario==19) ok=ea::freeze(&scenario,sizeof scenario,nullptr,0);
        else ok=ea::freezeAllocations(1,table.data(),scenario==11?1:21,ptr,scenario==11?1:2);
        ea::current=nullptr;
        VERIFY(bool(ok)==(scenario==0 || scenario==11 || scenario==16) && exchange.invalid==!ok);
        VERIFY(bool(projected.allocations)==(scenario==0 || scenario==11));
        if (scenario==0) {
            const auto& view=*projected.allocations;
            constexpr auto bit43=uint64_t{1}<<43,bit63=uint64_t{1}<<63;
            VERIFY(view.translate(0,true)==0 && view.translate(bit43|7,true)==(bit63|7) &&
                   view.translate(bit63|7,false)==(bit43|7) && view.translate(bit43,false)==(bit43<<1));
            VERIFY(!view.translate(bit43|(bit43<<1),true) && !view.translate(bit43|(bit43<<2),false));
            ea::current=&exchange;
            ok=ea::freezeAllocations(1,table.data(),21,rows,2);
            ea::current=nullptr;
            VERIFY(!ok && exchange.invalid);
        }
        VERIFY(allocations->rows().size()==21 && !strcmp(allocations->rows()[0].name,"North"));
    }
    VERIFY(!ea::freezeAllocations(0,nullptr,0,nullptr,0));
    VERIFY(MH_Uninitialize()==MH_OK);
    return 0;
}
