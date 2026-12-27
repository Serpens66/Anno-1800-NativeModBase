#include "world_directory.h"
#include "region_menus.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <thread>

namespace {
namespace fs = std::filesystem;
using nee::SourceRegistration;
using nee::registration::Source;

void Require(bool pass, const char* message) {
    if (!pass) throw std::runtime_error(message);
}

struct Host {
    std::vector<NmbEnumAddition> table;
    std::vector<Source> mods;
    std::vector<std::string> log;
    unsigned calls{}, last{}; uint64_t sequence{}, eventSequence{};
    int failSource = -1;
    bool reject{};
    static inline Host* current{};
    static void __cdecl Log(const char* line) { current->log.emplace_back(line); }
    static int __cdecl SourceAt(uint32_t i, char* id, uint32_t bytes, wchar_t* path, uint32_t chars) {
        if (i >= current->mods.size() || int(i) == current->failSource) return 0;
        const auto& mod = current->mods[i];
        return bytes == 256 && chars == 32768 && !strcpy_s(id, bytes, mod.modId.c_str()) &&
            !wcscpy_s(path, chars, mod.root.c_str());
    }
    static int __cdecl Entry(uint32_t i, NmbEnumAddition* out) {
        if (i >= current->table.size()) return 0;
        *out = current->table[i];
        return 1;
    }
    static int __cdecl Submit(const NmbEnumAddition* rows, uint32_t count) {
        ++current->calls;
        current->last = count;
        if ((!count) != (!rows) || current->reject) return 0;
        if (count) current->table.insert(current->table.end(), rows, rows + count);
        return 1;
    }
    nee::saved::Bytes input, output;
    unsigned freezes{};
    std::vector<NmbEnumRoute> routes;
    nee::WorldDirectory* duringPin{};
    static int __cdecl Copy(void* out,uint32_t bytes) {
        if (bytes!=current->input.size() || bool(bytes)!=bool(out)) return 0;
        if (bytes) std::memcpy(out,current->input.data(),bytes);
        if (auto* next=current->duringPin) {
            current->duringPin=nullptr;
            std::thread load([&]{ current->Exchange(*next,4,NMB_ENUM_STAGE); });
            load.join();
        }
        return 1;
    }
    static int __cdecl Freeze(const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) {
        if (bool(data)!=bool(bytes) || bool(routes)!=bool(count) ||
            (!bytes && (count || !current->input.empty()))) return 0;
        ++current->freezes;
        auto first=static_cast<const uint8_t*>(data);
        current->output.clear();
        if (bytes) current->output.assign(first,first+bytes);
        current->routes.clear();
        if (count) current->routes.assign(routes,routes+count);
        return 1;
    }
    bool Pin(nee::WorldDirectory& directory,uint64_t generation,NmbEnumPin pin) {
        output.clear();
        pin.header={sizeof pin,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_PIN,0,generation,sequence,
            1,static_cast<uint32_t>(input.size()),nullptr,Copy,nullptr,Freeze};
        NmbEvent event{sizeof event,sizeof pin,NMB_CAP_ENUM_ARCHIVE,++eventSequence,&pin};
        Require(nee::WorldDirectory::Receive(&event,&directory)==NMB_VOTE_NONE,"pin vote");
        return !output.empty();
    }
    std::vector<NmbEnumRoute> regionRoutes;
    std::vector<NmbRegionAddition> regionNames;
    unsigned confirmations{};
    bool compatible{};
    static int __cdecl Regions(uint32_t valid,const NmbRegionAddition* names,uint32_t entries,
                               const NmbEnumRoute* rows,uint32_t count) {
        if (valid>1 || (bool(entries)!=bool(names)) || (bool(count)!=bool(rows)) ||
            count>entries || entries>24 || (!valid && entries)) return 0;
        ++current->confirmations;
        current->compatible=valid!=0;
        current->regionNames.clear();
        current->regionRoutes.clear();
        if (entries) current->regionNames.assign(names,names+entries);
        if (count) current->regionRoutes.assign(rows,rows+count);
        return 1;
    }
    bool allocationConflict{};
    std::vector<NmbEnumRoute> allocationRoutes;
    std::vector<NmbItemAllocationAddition> allocationNames;
    static int __cdecl Allocations(uint32_t valid,const NmbItemAllocationAddition* names,uint32_t entries,
                                   const NmbEnumRoute* rows,uint32_t count) {
        if (!valid && !entries && !names && !rows && !count) {
            current->allocationConflict=true;
            return 1;
        }
        if (valid!=1 || entries>21 || bool(names)!=bool(entries) || bool(rows)!=bool(count) || count>entries) return 0;
        if (count) current->allocationRoutes.assign(rows,rows+count);
        if (entries) current->allocationNames.assign(names,names+entries);
        return 1;
    }
    void Exchange(nee::WorldDirectory& directory,uint64_t generation,uint32_t phase) {
        bool stage=phase==NMB_ENUM_STAGE;
        NmbEnumArchive pass{sizeof pass,NMB_ENUM_ARCHIVE_VERSION,phase,static_cast<uint32_t>(table.size()),
            generation,sequence,input.empty()?0u:1u,static_cast<uint32_t>(input.size()),Entry,
            stage?Copy:nullptr,stage?Submit:nullptr,stage?nullptr:Freeze};
        NmbEvent event{sizeof event,sizeof pass,NMB_CAP_ENUM_ARCHIVE,++eventSequence,&pass};
        NmbRegionArchive regional{pass,1,static_cast<uint32_t>(prefix.size()),Regions};
        if (trial && !stage) {
            if (!malformed) regional.header.size=sizeof regional;
            event.payload=&regional;
            event.payload_size=sizeof regional;
        }
        NmbAllocationArchive combined{regional,1,static_cast<uint32_t>(items.size()),Allocations};
        if (trial && allocationTrial && !stage) {
            allocationConflict=false;
            allocationNames.clear();
            allocationRoutes.clear();
            if (!malformed) combined.regional.header.size=sizeof combined;
            event.payload=&combined;
            event.payload_size=sizeof combined;
        }
        NmbFreeAreaArchive fourth{combined,1,static_cast<uint32_t>(trees.size()),TreeFreeze};
        if (treeTrial && !stage) {
            if (!malformed) fourth.combined.regional.header.size=sizeof fourth;
            event.payload=&fourth;
            event.payload_size=sizeof fourth;
        }
        Require(nee::WorldDirectory::Receive(&event,&directory)==NMB_VOTE_NONE,"archive vote");
    }
    Host() {
        current = this;
        constexpr const char* fixed[]{"None","VisitorHarbor","Monument01","Headquarter","CoalHarbor","OilHarbor",
            "WorkforceConnector","Palace","PalaceMinistry","ResearchCenter","Dockland","TourismMonument",
            "HighLifeMonument","Hacienda","AirshipPlatform","PostModule","AirshipPlatformItemTransferModule",
            "AirshipPlatformWorkforceTransferModule"};
        constexpr uint16_t ids[]{0,1,2,7,17,18,21,30,33,34,36,37,38,39,41,42,43,44};
        for (unsigned i = 0; i < nee::saved::FirstOrdinal; ++i) {
            NmbEnumAddition row{};
            if (i < std::size(fixed)) {
                strcpy_s(row.name, fixed[i]);
                row.id = ids[i];
            } else {
                sprintf_s(row.name, "Mod%u", i - 17);
                row.id = static_cast<uint16_t>(i + 27);
            }
            table.push_back(row);
        }
    }
    std::vector<NmbRegionAddition> prefix;
    bool trial{}, malformed{}, allocationTrial{}, treeTrial{}, treeConflict{};
    bool radiusTrial{},groupTrial{},rejectGroups{};
    uint32_t sourceMode{};
    std::vector<NmbExclusiveAddition> groups;
    static int __cdecl GroupEntry(uint32_t i,NmbExclusiveAddition* row) {
        if (i>=current->groups.size()) return 0;
        *row=current->groups[i];
        return 1;
    }
    static int __cdecl GroupSubmit(const NmbExclusiveAddition* rows,uint32_t count) {
        if (current->rejectGroups || bool(count)!=bool(rows)) return 0;
        if (count) current->groups.insert(current->groups.end(),rows,rows+count);
        return 1;
    }
    std::vector<NmbOverlapAddition> radii;
    static int __cdecl RadiusEntry(uint32_t i,NmbOverlapAddition* row) {
        if (i>=current->radii.size()) return 0;
        *row=current->radii[i];
        return 1;
    }
    static int __cdecl RadiusSubmit(const NmbOverlapAddition* rows,uint32_t count) {
        if (bool(count)!=bool(rows)) return 0;
        if (count) current->radii.insert(current->radii.end(),rows,rows+count);
        return 1;
    }
    std::vector<NmbFreeAreaAddition> trees;
    std::vector<NmbEnumRoute> treeRoutes;
    static int __cdecl TreeEntry(uint32_t i,NmbFreeAreaAddition* row) {
        if (i>=current->trees.size()) return 0;
        *row=current->trees[i];
        return 1;
    }
    static int __cdecl TreeSubmit(const NmbFreeAreaAddition* rows,uint32_t count) {
        if (bool(count)!=bool(rows)) return 0;
        if (count && !current->reject) current->trees.insert(current->trees.end(),rows,rows+count);
        return 1;
    }
    static int __cdecl TreeFreeze(uint32_t compatible,const NmbFreeAreaAddition*,uint32_t,
                                  const NmbEnumRoute* routes,uint32_t count) {
        current->treeConflict=!compatible;
        current->treeRoutes.clear();
        if (count) current->treeRoutes.assign(routes,routes+count);
        return 1;
    }
    std::vector<NmbItemAllocationAddition> items;
    static int __cdecl AllocationEntry(uint32_t i,NmbItemAllocationAddition* row) {
        if (i>=current->items.size()) return 0;
        *row=current->items[i];
        return 1;
    }
    static int __cdecl AllocationSubmit(const NmbItemAllocationAddition* rows,uint32_t count) {
        if (bool(count)!=bool(rows)) return 0;
        if (count && !current->reject) current->items.insert(current->items.end(),rows,rows+count);
        return 1;
    }
    static int __cdecl RegionEntry(uint32_t i,NmbRegionAddition* row) {
        if (i>=current->prefix.size()) return 0;
        *row=current->prefix[i];
        return 1;
    }
    static int __cdecl RegionSubmit(const NmbRegionAddition* rows,uint32_t count) {
        if (bool(count)!=bool(rows)) return 0;
        if (count && !current->reject) current->prefix.insert(current->prefix.end(),rows,rows+count);
        return 1;
    }
    void Send(SourceRegistration& receiver, uint32_t limit = 127, bool bad = false) {
        calls = last = 0;
        log.clear();
        NmbEnumSources pass{sizeof pass, NMB_ENUM_SOURCES_VERSION, static_cast<uint32_t>(mods.size()),
            static_cast<uint32_t>(table.size()), limit, SourceAt, Entry, Submit};
        sequence=++eventSequence;
        NmbEvent event{sizeof event, sizeof pass, NMB_CAP_ENUM_SOURCES, sequence, &pass};
        NmbRegionSources extended{pass,1,static_cast<uint32_t>(prefix.size()),RegionEntry,RegionSubmit};
        if (trial) {
            if (!malformed) extended.base.size=sizeof extended;
            event.payload=&extended;
            event.payload_size=sizeof extended;
        }
        NmbAllocationSources combined{extended,1,static_cast<uint32_t>(items.size()),AllocationEntry,AllocationSubmit};
        if (trial && allocationTrial) {
            if (!malformed) combined.regional.base.size=sizeof combined;
            event.payload=&combined;
            event.payload_size=sizeof combined;
        }
        NmbFreeAreaSources fourth{combined,1,static_cast<uint32_t>(trees.size()),TreeEntry,TreeSubmit};
        if (treeTrial) {
            if (!malformed) fourth.combined.regional.base.size=sizeof fourth;
            event.payload=&fourth;
            event.payload_size=sizeof fourth;
        }
        NmbOverlapSources fifth{fourth,1,static_cast<uint32_t>(radii.size()),RadiusEntry,RadiusSubmit};
        if (radiusTrial) {
            fifth.fourth.combined.regional.base.size=sizeof fifth;
            event.payload=&fifth;
            event.payload_size=sizeof fifth;
        }
        NmbExclusiveSources sixth{fifth,1,static_cast<uint32_t>(groups.size()),GroupEntry,GroupSubmit,sourceMode};
        if (groupTrial) {
            sixth.fifth.fourth.combined.regional.base.size=sizeof sixth;
            event.payload=&sixth;
            event.payload_size=sizeof sixth;
        }
        if (bad) --event.payload_size;
        Require(SourceRegistration::Receive(&event, &receiver) == NMB_VOTE_NONE, "unexpected policy vote");
    }
};

void ColdConflict(const Source& mod) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.mods={mod};
    host.Send(sources);
    const auto published=sources.ProposedProcess();
    Require(published.size()==1,"cold start fixture");
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    Directory prior=published;
    prior.front().definition={"old\"owner","UniqueType","nORTH"};
    Require(Encode(prior,reserved,host.input)==Status::Ok,"foreign directory");
    const auto original=host.input;
    for (unsigned generation=1;generation<=2;++generation) {
        if (generation==2) {
            host.mods.clear();
            host.Send(sources);
            Require(host.calls==1 && !host.last && sources.ProposedActive().empty(),"owner remained active");
        }
        host.calls=0;
        host.Exchange(worlds,generation,NMB_ENUM_STAGE);
        host.Exchange(worlds,generation,NMB_ENUM_CONFIRM);
        Require(host.calls==1 && host.output==original && host.routes.empty() && host.input==original &&
                sources.ProposedProcess()==published,"foreign owner published");
        Require(host.log.size()==1 && host.log.front().find(
            "category=UniqueType reason=owner conflict name=nORTH savedOwner=\"old?owner\" processOwner=\""+
            mod.modId+"\"")!=std::string::npos,"missing owner diagnostic");
    }
    Require(Encode(published,reserved,host.input)==Status::Ok,"compatible directory");
    host.Exchange(worlds,3,NMB_ENUM_STAGE);
    host.Exchange(worlds,3,NMB_ENUM_CONFIRM);
    Require(host.output==host.input && host.routes.size()==1 && host.routes.front().incoming &&
            host.routes.front().saved_id==published.front().id &&
            host.routes.front().saved_ordinal==published.front().ordinal &&
            host.routes.front().process_ordinal==published.front().ordinal,
            "conflict poisoned subsequent load");
    prior.push_back({{"second","UniqueType","Other"},68,39});
    Require(Encode(prior,reserved,host.input)==Status::Ok,"mixed owner directory");
    host.Exchange(worlds,4,NMB_ENUM_STAGE);
    host.Exchange(worlds,4,NMB_ENUM_CONFIRM);
    Require(host.output==host.input && host.routes.size()==1 && host.routes.front().incoming &&
            host.routes.front().saved_id==68 && host.routes.front().saved_ordinal==39 &&
            host.routes.front().process_ordinal==39,"conflict removed unrelated owner");
}

void WheelEvents(const Source& mod) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory world(sources);
    host.mods={mod};
    host.Send(sources);
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    const Directory unique{{{mod.modId,"UniqueType","North"},67,38,0}};
    const Directory regions{{{"owner","Region","North"},12,8,256}};
    const Directory allocations{{{"absent","ItemAllocation","North"},67,43,1ull<<43}};
    std::vector<SavedMenu> menus{{0,12,{}},{15,12,{}}};
    menus.front().value.buttons[8]={711,1};
    auto& target=menus.back().value;
    target.lockPosition=0x0102030405060708ull;
    target.buttons[0]={111,1};
    target.buttons[8]={888,1};
    target.left={{321,1}};
    target.right={{456,0},{789,1}};
    auto expected=[&] {
        Bytes bytes;
        Require(EncodeWorld(unique,regions,menus,reserved,bytes,allocations)==Status::Ok,"wheel fixture");
        return bytes;
    };
    host.input=expected();
    host.Exchange(world,3,NMB_ENUM_STAGE);
    host.Exchange(world,3,NMB_ENUM_CONFIRM);
    Require(host.output==host.input,"wheel load changed initial bytes");

    NmbEnumWheel button{};
    auto& pin=button.target;
    pin.header={sizeof button,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_PIN,0,3,host.sequence,
        1,static_cast<uint32_t>(host.input.size()),nullptr,Host::Copy,nullptr,Host::Freeze};
    strcpy_s(pin.owner,"owner");
    strcpy_s(pin.name,"nOrTh");
    pin.peer=15;
    pin.index=8;
    pin.building=0x81234567u;
    button.operation=NMB_WHEEL_BUTTON;
    auto position=button;
    position.operation=NMB_WHEEL_POSITION;
    position.target.index=0;
    position.target.building=0;
    position.position=0xfedcba9876543210ull;

    auto send=[&](NmbEnumWheel edit,bool accept,uint32_t size=sizeof(NmbEnumWheel)) {
        // Leave storage for a malformed oversized envelope without reading past the fixture.
        struct Envelope { NmbEnumWheel edit; uint64_t tail; } payload{edit,0};
        NmbEvent event{sizeof event,size,NMB_CAP_ENUM_ARCHIVE,++host.eventSequence,&payload};
        const auto before=host.freezes;
        host.output.clear();
        Require(nee::WorldDirectory::Receive(&event,&world)==NMB_VOTE_NONE,"wheel vote");
        if (!accept) {
            Require(host.freezes==before && host.output.empty(),"invalid wheel edit published");
            return;
        }
        // Compare the entire record, including the other peer, both pin lists,
        // dormant allocation owner and the production-chain bytes.
        Require(host.freezes==before+1 && host.routes.empty() && host.output==expected(),
                "wheel edit changed unrelated bytes or lost a prior edit");
        host.input=host.output;
    };
    for (auto edit:{button,position}) {
        auto reject=[&](auto change) { auto bad=edit; change(bad); send(bad,false); };
        reject([](auto& v){ v.operation=0; });
        reject([](auto& v){ v.operation=3; });
        reject([](auto& v){ v.reserved=1; });
        reject([](auto& v){ v.target.reserved=1; });
        reject([](auto& v){ v.target.left=1; });
        reject([](auto& v){ v.target.production_chain=1; });
        reject([](auto& v){ v.target.peer=16; });
        reject([](auto& v){ v.target.peer=1; }); // valid peer, no menu
        reject([](auto& v){ v.target.owner[0]='O'; });
        reject([](auto& v){ memset(v.target.name,'x',sizeof v.target.name); });
        reject([](auto& v){ --v.target.header.generation; });
        reject([](auto& v){ ++v.target.header.source_sequence; });
        reject([](auto& v){ v.target.header.size=sizeof(NmbEnumPin); });
        send(edit,false,sizeof(NmbEnumPin));
        for (auto size:{sizeof(NmbEnumWheel)-1,sizeof(NmbEnumWheel)+1}) {
            send(edit,false,static_cast<uint32_t>(size));
            auto bad=edit;
            bad.target.header.size=static_cast<uint32_t>(size);
            send(bad,false,bad.target.header.size);
        }
    }
    auto bad=button;
    bad.target.index=-1;
    send(bad,false);
    bad.target.index=9;
    send(bad,false);
    bad=button;
    bad.position=1;
    send(bad,false);
    bad=position;
    bad.target.index=1;
    send(bad,false);
    bad=position;
    bad.target.building=1;
    send(bad,false);
    host.input.back()^=1;
    send(position,false);
    host.input.back()^=1;

    // Same byte count and valid checksum, but a different directory owner.
    auto foreign=regions;
    foreign.front().definition.modId="other";
    Require(EncodeWorld(unique,foreign,menus,reserved,host.input,allocations)==Status::Ok &&
            host.input.size()==pin.header.bytes,"foreign wheel record fixture");
    send(button,false);
    send(position,false);
    host.input=expected();

    target.buttons[8].building=pin.building;
    send(button,true);
    target.lockPosition=position.position;
    send(position,true);
    pin.index=4;
    pin.building=777;
    target.buttons[4].building=777;
    send(button,true);
    pin.index=0;
    pin.building=0;
    target.buttons[0].building=0;
    send(button,true);

    // Copy starts generation four before the old callback can publish.
    position.position=0;
    host.duringPin=&world;
    send(position,false);
    Require(!host.duringPin,"wheel edit skipped the overlapping load");
    host.Exchange(world,4,NMB_ENUM_CONFIRM);
    Require(host.output==expected(),"rejected wheel edit changed next world");
    send(position,false);
    position.target.header.generation=4;
    target.lockPosition=0;
    send(position,true);
}

void MenuEvents(const Source& mod) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory world(sources);
    host.mods={mod};
    host.Send(sources);
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    const Directory unique{{{mod.modId,"UniqueType","North"},67,38,0}};
    const Directory regions{{{"owner","Region","North"},12,8,256}};
    std::vector<SavedMenu> menus{{15,12,{}}};
    menus.reserve(3);
    auto& saved=menus.front().value;
    saved.lockPosition=0x1234567887654321ull;
    saved.buttons[0]={111,255};
    saved.buttons[1]={222,128};
    saved.buttons[2]={333,37};
    saved.left={{777,254}};
    auto expected=[&] {
        Bytes bytes;
        Require(EncodeWorld(unique,regions,menus,reserved,bytes)==Status::Ok,"menu fixture");
        return bytes;
    };
    host.input=expected();
    host.Exchange(world,3,NMB_ENUM_STAGE);
    host.Exchange(world,3,NMB_ENUM_CONFIRM);
    Require(host.output==host.input,"menu load changed initial bytes");

    // The callback ABI has no context. Trace every phase, including refused submissions.
    static std::string trace;
    static std::vector<NmbMenuButton> defaults{{11,0,1},{},{0,0,1},{44,0,1},
                                               {},{0,0,1},{55,0,1},{66,0,1},{}};
    static const RegionMenu* answer;
    static char fail;
    NmbEnumMenu lookup{};
    auto& pin=lookup.target;
    pin.header={sizeof lookup,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_PIN,0,3,host.sequence,
        1,0,nullptr,[](void* out,uint32_t bytes) {
            trace+='C';
            return fail=='C'?0:Host::Copy(out,bytes);
        },nullptr,[](const void* data,uint32_t bytes,const NmbEnumRoute* routes,uint32_t count) {
            trace+='F';
            return Host::Freeze(data,bytes,routes,count);
        }};
    strcpy_s(pin.owner,"owner");
    strcpy_s(pin.name,"nOrTh");
    pin.peer=15;
    lookup.submit=[](uint64_t position,const NmbMenuButton* buttons,uint32_t left,uint32_t right) {
        trace+='S';
        if (!answer || !buttons || position!=answer->lockPosition ||
            left!=answer->left.size() || right!=answer->right.size()) return 0;
        auto matches=[&](const auto& slots) {
            for (auto slot:slots) {
                auto b=*buttons++;
                if (b.present!=1 || b.reserved || b.building!=slot.building ||
                    b.production_chain!=slot.productionChain) return false;
            }
            return true;
        };
        return int(matches(answer->buttons) && matches(answer->left) && matches(answer->right) && fail!='S');
    };
    auto create=lookup;
    create.mode=NMB_MENU_DEFAULTS;
    create.wheel=4;
    create.left=3;
    create.right=2;
    create.defaults=[](NmbMenuButton* out,uint32_t count) {
        trace+='D';
        if (!out || count!=defaults.size() || fail=='D') return 0;
        std::copy(defaults.begin(),defaults.end(),out);
        return 1;
    };
    auto repair=create;
    repair.mode=NMB_MENU_REPAIR;
    repair.valid=[](uint32_t guid) {
        trace+=guid==111?'1':guid==222?'2':guid==333?'3':'?';
        return fail=='V'?-1:int(guid==111);
    };
    auto send=[&](NmbEnumMenu request,const char* order=nullptr,uint32_t size=sizeof(NmbEnumMenu)) {
        request.target.header.bytes=static_cast<uint32_t>(host.input.size());
        struct Envelope { NmbEnumMenu request; uint64_t tail; } payload{request,0};
        NmbEvent event{sizeof event,size,NMB_CAP_ENUM_ARCHIVE,++host.eventSequence,&payload};
        auto before=host.freezes;
        host.output.clear();
        trace.clear();
        Require(nee::WorldDirectory::Receive(&event,&world)==NMB_VOTE_NONE,"menu vote");
        if (order) Require(trace==order,"menu callback order");
        else Require(trace.find('S')==std::string::npos,"unexpected menu submission");
        if (!order || trace.back()!='F') {
            Require(host.freezes==before && host.output.empty(),"failed menu published");
            return;
        }
        Require(host.freezes==before+1 && host.routes.empty() && host.output==expected(),"menu bytes");
        host.input=host.output;
    };
    answer=&saved;
    auto reject=[&](auto change) { auto malformed=create; change(malformed); send(malformed); };
    reject([](auto& v){ v.mode=3; });
    reject([](auto& v){ v.target.index=1; });
    reject([](auto& v){ v.target.left=1; });
    reject([](auto& v){ v.target.building=1; });
    reject([](auto& v){ v.target.production_chain=1; });
    reject([](auto& v){ v.target.reserved=1; });
    reject([](auto& v){ v.target.peer=16; });
    reject([](auto& v){ v.target.owner[0]='O'; });
    reject([](auto& v){ ++v.target.header.source_sequence; });
    reject([](auto& v){ --v.target.header.size; });
    reject([](auto& v){ v.defaults=nullptr; });
    reject([](auto& v){ v.submit=nullptr; });
    for (unsigned i=0;i<3;++i) {
        auto malformed=create;
        if (!i) malformed.wheel=10;
        if (i==1) malformed.left=NMB_ENUM_RECORD_LIMIT/5;
        if (i==2) malformed.right=UINT32_MAX;
        send(malformed);
        Require(trace.find('D')==std::string::npos,"out-of-range defaults requested");
    }
    reject([&](auto& v){ v.valid=repair.valid; });
    auto bad=repair;
    bad.valid=nullptr;
    send(bad);
    bad=lookup;
    bad.defaults=create.defaults;
    send(bad);
    bad=lookup;
    bad.right=1;
    send(bad);
    send(lookup,nullptr,sizeof lookup+1);
    send(lookup,nullptr,sizeof lookup-1);
    for (NmbMenuButton invalid:std::array<NmbMenuButton,4>{{{1,0,0},{0,0,2},{1,1,1},{1,0,1,1}}}) {
        defaults.back()=invalid;
        send(create,"CD");
    }
    defaults.back()={};
    fail='C'; send(create,"C");
    fail='D'; send(create,"CD");
    fail='V'; send(repair,"CD1");
    fail='S'; send(lookup,"CS");
    fail=0;
    send(lookup,"CSF");
    send(create,"CDSF");
    // Valid choice survives, absent fallback leaves 222 alone, resolved zero clears 333.
    saved.buttons[2]={};
    saved.buttons[3]={44,0};
    saved.right={{66,0}};
    send(repair,"CD123SF");
    send(lookup,"CSF");

    pin.peer=0;
    send(lookup);
    create.target.peer=0;
    menus.insert(menus.begin(),SavedMenu{0,12,{}});
    answer=&menus.front().value;
    menus.front().value.buttons[0]={11,0};
    menus.front().value.buttons[3]={44,0};
    menus.front().value.left={{0,0},{55,0}};
    menus.front().value.right={{66,0}};
    send(create,"CDSF");
    send(lookup,"CSF");
    auto empty=create;
    empty.target.peer=1;
    empty.wheel=empty.left=empty.right=0;
    menus.insert(menus.begin()+1,SavedMenu{1,12,{}});
    answer=&menus[1].value;
    send(empty,"CSF");
    answer=&menus.front().value;
    host.duringPin=&world;
    send(create,"C");
    Require(!host.duringPin,"menu skipped overlapping load");
    host.Exchange(world,4,NMB_ENUM_CONFIRM);
    Require(host.output==expected(),"menu changed next world");
    send(lookup);
    pin.header.generation=4;
    send(lookup,"CSF");

    // A region can be registered before any peer has opened a menu.
    const auto first=menus.front();
    menus.clear();
    host.input=expected();
    host.Exchange(world,5,NMB_ENUM_STAGE);
    host.Exchange(world,5,NMB_ENUM_CONFIRM);
    Require(host.output==host.input,"empty menu load changed bytes");
    pin.header.generation=create.target.header.generation=5;
    answer=nullptr;
    send(lookup,"C");
    menus.push_back(first);
    answer=&menus.front().value;
    send(create,"CDSF");
    send(lookup,"CSF");
    answer=nullptr;
}

void CarryRegion(const Source& mod) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.Send(sources);
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    const Directory regions{{{"owner","Region","North"},12,8,256}};
    Require(EncodeAll({},regions,reserved,host.input)==Status::Ok,"fixture region");
    host.Exchange(worlds,1,NMB_ENUM_STAGE);
    host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
    Require(host.output==host.input && host.routes.empty() && host.table.size()==38,"spurious route");

    Directory incoming{{{mod.modId,"UniqueType","North"},67,38,0}};
    Require(EncodeAll(incoming,regions,reserved,host.input)==Status::Ok,"fixture both");
    host.output.clear();
    host.Exchange(worlds,2,NMB_ENUM_STAGE);
    host.Exchange(worlds,2,NMB_ENUM_CONFIRM);
    Require(host.output==host.input && host.routes.size()==1 && host.routes[0].saved_id==67 &&
        host.routes[0].incoming && host.table.size()==39,"lost inactive region");

    Host active;
    SourceRegistration source(Host::Log);
    nee::WorldDirectory first(source);
    active.mods={mod};
    active.Send(source);
    Require(active.table.size()==39,"active source");
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=active.table[i].name;
    Require(EncodeAll({},regions,reserved,active.input)==Status::Ok,"inactive region input");
    active.Exchange(first,1,NMB_ENUM_STAGE);
    active.Exchange(first,1,NMB_ENUM_CONFIRM);
    Directory uniqueRows,regionRows;
    Require(active.routes.size()==1 && !active.routes[0].incoming &&
            DecodeAll(active.output,reserved,uniqueRows,regionRows)==Status::Ok &&
            uniqueRows==incoming && regionRows==regions && active.output==host.input,"new source lost region");

    std::vector<SavedMenu> menus{{15,12,{}}};
    menus[0].value.right.resize(8200,{964,1});
    Require(EncodeWorld({},regions,menus,reserved,active.input)==Status::Ok &&
            active.input.size()>NMB_ENUM_DIRECTORY_LIMIT,"large menu input");
    active.output.clear();
    active.Exchange(first,2,NMB_ENUM_STAGE);
    active.Exchange(first,2,NMB_ENUM_CONFIRM);
    std::vector<SavedMenu> recovered;
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered)==Status::Ok &&
            recovered==menus && uniqueRows==incoming && regionRows==regions,"menu carry");
    active.input=active.output;
    active.output.clear();
    active.Exchange(first,3,NMB_ENUM_STAGE);
    active.Exchange(first,3,NMB_ENUM_CONFIRM);
    Require(active.output==active.input,"menu re-encoding changed bytes");
    NmbEnumPin pin{};
    strcpy_s(pin.owner,"owner");
    strcpy_s(pin.name,"nOrTh");
    pin.peer=15;
    pin.index=8199;
    pin.building=123;
    Require(!active.Pin(first,2,pin),"old generation edited a menu");
    auto bad=pin;
    bad.owner[0]='O';
    Require(!active.Pin(first,3,bad),"foreign owner edited a menu");
    bad=pin;
    memset(bad.name,'x',sizeof bad.name);
    Require(!active.Pin(first,3,bad),"unterminated name accepted");
    bad=pin;
    bad.left=1;
    Require(!active.Pin(first,3,bad),"empty side edited");
    Require(active.Pin(first,3,pin) && active.routes.empty(),"named pin rejected");
    menus[0].value.right.back()={123,0};
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered)==Status::Ok &&
        uniqueRows==incoming && regionRows==regions && recovered==menus,"pin changed another row");
    active.input=active.output;
    pin.index=0;
    pin.production_chain=1;
    Require(active.Pin(first,3,pin),"second pin rejected");
    menus[0].value.right.front()={123,1};
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered)==Status::Ok &&
        recovered==menus,"second edit lost prior update");
    active.input.back()^=1;
    Require(!active.Pin(first,3,pin),"corrupt pin input accepted");
    active.input.back()^=1;
    active.duringPin=&first;
    Require(!active.Pin(first,3,pin) && !active.duringPin,"edit survived overlapping world load");
    active.Exchange(first,4,NMB_ENUM_CONFIRM);
    Require(active.output==active.input,"edit prevented next world confirmation");
    active.input.back()^=1;
    active.output.clear();
    active.Exchange(first,5,NMB_ENUM_STAGE);
    active.Exchange(first,5,NMB_ENUM_CONFIRM);
    Require(active.output.empty(),"corrupt menu record published");

    // A dormant allocation owner shares a name with both active domains.
    const Directory allocations{{{"absent","ItemAllocation","North"},67,43,1ull<<43}};
    Directory carried;
    Require(EncodeWorld({},regions,menus,reserved,active.input,allocations)==Status::Ok,"allocation fixture");
    active.Exchange(first,6,NMB_ENUM_STAGE);
    active.Exchange(first,6,NMB_ENUM_CONFIRM);
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried)==Status::Ok &&
        carried==allocations && recovered==menus && uniqueRows==incoming && regionRows==regions,
        "active unique claim lost allocation");
    active.input=active.output;
    pin.building=965;
    Require(active.Pin(first,6,pin),"pin with dormant allocation rejected");
    menus[0].value.right.front()={965,1};
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried)==Status::Ok &&
        carried==allocations && recovered==menus && uniqueRows==incoming && regionRows==regions,
        "pin lost allocation");
    carried[0].definition.modId="foreign";
    Require(EncodeWorld(incoming,regions,menus,reserved,active.input,carried)==Status::Ok &&
            !active.Pin(first,6,pin),"pin accepted changed allocation owner");

    // The fourth directory can be present without its content mod. Neither
    // a new UniqueType nor a pin edit may rewrite its identities.
    const Directory trees{{{"absent","FreeAreaType","North"},401,20},
                          {{"absent","FreeAreaType","Willow"},21,21}};
    Directory retained;
    active.output.clear();
    Require(EncodeWorld({},regions,menus,reserved,active.input,allocations,trees)==Status::Ok,"tree fixture");
    active.Exchange(first,7,NMB_ENUM_STAGE);
    active.Exchange(first,7,NMB_ENUM_CONFIRM);
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried,&retained)==Status::Ok &&
        retained==trees && carried==allocations && recovered==menus && uniqueRows==incoming && regionRows==regions,
        "active unique claim lost trees");
    active.input=active.output;
    pin.building=966;
    Require(active.Pin(first,7,pin),"pin with dormant trees rejected");
    menus[0].value.right.front()={966,1};
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried,&retained)==Status::Ok &&
        retained==trees && carried==allocations && recovered==menus && uniqueRows==incoming && regionRows==regions,
        "pin lost trees");
    const auto edited=active.output;
    retained.back().definition.modId="foreign";
    Require(EncodeWorld(incoming,regions,menus,reserved,active.input,allocations,retained)==Status::Ok &&
            !active.Pin(first,7,pin),"pin accepted changed tree owner");
    Require(EncodeWorld(incoming,regions,menus,reserved,active.input,allocations)==Status::Ok &&
            !active.Pin(first,7,pin),"pin accepted removed tree directory");
    const auto other=active.input;
    for (unsigned generation=8;generation<=9;++generation) {
        active.input=generation==8 ? other : edited;
        active.output.clear();
        active.Exchange(first,generation,NMB_ENUM_STAGE);
        active.Exchange(first,generation,NMB_ENUM_CONFIRM);
        Require(active.output==active.input,"tree directory leaked across worlds");
    }
    const Directory radii{{{"absent","SocketScopeRadiusOverlapCategory","North"},65534,26}};
    Directory restoredRadii;
    Require(EncodeWorld({},regions,menus,reserved,active.input,allocations,trees,radii)==Status::Ok,"radius fixture");
    active.output.clear();
    active.Exchange(first,10,NMB_ENUM_STAGE);
    active.Exchange(first,10,NMB_ENUM_CONFIRM);
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried,&retained,&restoredRadii)==Status::Ok &&
            restoredRadii==radii && retained==trees && carried==allocations && recovered==menus &&
            uniqueRows==incoming && regionRows==regions,"active unique claim lost radius");
    active.input=active.output;
    pin.building=967;
    Require(active.Pin(first,10,pin),"pin with dormant radius rejected");
    menus[0].value.right.front()={967,1};
    Require(DecodeWorld(active.output,reserved,uniqueRows,regionRows,recovered,&carried,&retained,&restoredRadii)==Status::Ok &&
            restoredRadii==radii && recovered==menus,"pin lost radius");
    const auto five=active.output;
    restoredRadii.front().definition.modId="foreign";
    Require(EncodeWorld(incoming,regions,menus,reserved,active.input,allocations,trees,restoredRadii)==Status::Ok &&
            !active.Pin(first,10,pin),"pin accepted changed radius owner");
    for (unsigned generation=11;generation<=12;++generation) {
        active.input=generation==11 ? edited : five;
        active.output.clear();
        active.Exchange(first,generation,NMB_ENUM_STAGE);
        active.Exchange(first,generation,NMB_ENUM_CONFIRM);
        Require(active.output==active.input,"radius directory leaked across worlds");
    }
}

struct Fixture {
    fs::path directory = fs::current_path() / ("enum-source-" + std::to_string(GetCurrentProcessId()));
    Source a{"alpha", directory / "one"}, b{"beta", directory / "two"};
    Fixture() {
        Require(fs::create_directory(directory), "fixture already exists");
        for (const auto* mod : {&a, &b}) fs::create_directory(mod->root);
    }
    ~Fixture() {
        std::error_code ec;
        for (const auto* mod : {&a, &b}) {
            fs::remove(mod->root / L"enums.xml", ec);
            fs::remove(mod->root, ec);
        }
        fs::remove(directory, ec);
    }
    void Write(const Source& source, const std::string& xml) {
        std::ofstream out(source.root / L"enums.xml", std::ios::binary);
        out << xml;
        out.close();
        Require(out.good(), "could not write fixture");
    }
};

void SocketSources(Fixture& files,bool trees,bool items=false) {
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.trial=host.allocationTrial=host.treeTrial=host.radiusTrial=host.groupTrial=true;
    host.mods={files.a};
    files.Write(files.a,R"(<Enums><UniqueType Name="Joint"/><Region Name="Joint"/><ItemAllocation Name="Joint"/>
        <FreeAreaType Name="Joint"/><SocketScopeRadiusOverlapCategory Name="Joint"/>
        <SocketExclusiveGroup Name="Joint"/></Enums>)");
    host.sourceMode=NMB_SOURCE_SOCKETS_TREES_ITEMS+1;
    host.Send(sources);
    Require(!host.calls && !host.log.empty(),"invalid socket policy");
    host.sourceMode=items?(trees?NMB_SOURCE_SOCKETS_TREES_ITEMS:NMB_SOURCE_SOCKETS_ITEMS):
                          (trees?NMB_SOURCE_SOCKETS_TREES:NMB_SOURCE_SOCKETS);
    host.Send(sources);
    Require(host.calls==1 && host.last==1 && host.radii.size()==1 && host.groups.size()==1 &&
            host.prefix.empty() && host.items.size()==unsigned(items) && host.trees.size()==unsigned(trees) &&
            std::count_if(host.log.begin(),host.log.end(),[](const auto& line) {
                return line.find("unsupported category")!=std::string::npos;
            })==3-int(trees)-int(items),"restricted mixed source");
    host.Exchange(worlds,1,NMB_ENUM_STAGE);
    host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
    Require(host.freezes==1 && !host.output.empty() && host.treeRoutes.size()==unsigned(trees) &&
            host.allocationRoutes.size()==unsigned(items),"restricted directory");
    host.input=host.output;
    host.mods.clear();
    host.Send(sources);
    Require(host.calls==1 && !host.last,"socket-only removal");
    host.Exchange(worlds,2,NMB_ENUM_STAGE);
    host.Exchange(worlds,2,NMB_ENUM_CONFIRM);
    Require(host.freezes==2 && host.output==host.input && host.treeRoutes.size()==unsigned(trees) &&
            host.allocationRoutes.size()==unsigned(items),"restricted passive directory");
}

void LegacyMenuBudget(Fixture& files) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.trial=host.allocationTrial=host.treeTrial=host.radiusTrial=host.groupTrial=true;
    host.mods={files.a};
    files.Write(files.a,R"(<Enums><UniqueType Name="Keep"/><ItemAllocation Name="NewSlot"/>
        <FreeAreaType Name="NewTree"/></Enums>)");
    host.Send(sources);
    Require(host.calls==1 && host.log.empty() && host.trees.size()==1 && host.items.size()==1,"legacy source");
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    const Directory regions{{{"owner","Region","North"},12,8,256}};
    std::vector<SavedMenu> menus{{15,12,{}}},restored;
    Directory unique,archived,items,trees;
    Bytes itemWorld;
    // The first allocation or tree raises the reserved maximum for old formats.
    for (unsigned i=0;i<3;++i) {
        menus.front().value.left.resize(i==0?201871:i==1?190000:100,{962,1});
        Require(EncodeWorld({},regions,menus,reserved,host.input)==Status::Ok,"legacy menu fixture");
        host.log.clear();
        host.Exchange(worlds,i+1,NMB_ENUM_STAGE);
        host.Exchange(worlds,i+1,NMB_ENUM_CONFIRM);
        Require(host.freezes==i+1 && host.routes.size()==1 && host.compatible &&
                !host.allocationConflict && !host.treeConflict && host.log.size()==2-i &&
                DecodeWorld(host.output,reserved,unique,archived,restored,&items,&trees)==Status::Ok &&
                archived==regions && restored==menus && unique.size()==1 &&
                items.size()==unsigned(i>=1) && trees.size()==unsigned(i==2) &&
                host.allocationRoutes.size()==items.size() && host.treeRoutes.size()==trees.size(),
                "legacy directory version change displaced menus");
        if (i==1) itemWorld=host.output;
    }
    host.input=itemWorld;
    host.Exchange(worlds,4,NMB_ENUM_STAGE);
    host.Exchange(worlds,4,NMB_ENUM_CONFIRM);
    Require(host.freezes==4 && host.output==itemWorld && host.allocationRoutes.size()==1 &&
            host.allocationRoutes.front().incoming && host.treeRoutes.empty() && host.log.size()==1 &&
            host.log.front().find("category=FreeAreaType ")!=std::string::npos,"legacy item reload");
    host.log.clear();
    // A socket declaration switches to actual sizes. All three additions now fit.
    files.Write(files.b,R"(<Enums><SocketExclusiveGroup Name="Twin"/></Enums>)");
    host.mods.push_back(files.b);
    host.Send(sources);
    menus.front().value.left.resize(201871,{962,1});
    Require(EncodeWorld({},regions,menus,reserved,host.input)==Status::Ok,"socket menu fixture");
    host.Exchange(worlds,5,NMB_ENUM_STAGE);
    host.Exchange(worlds,5,NMB_ENUM_CONFIRM);
    Directory radii,groups;
    Require(host.freezes==5 && host.log.empty() && host.allocationRoutes.size()==1 && host.treeRoutes.size()==1 &&
            DecodeWorld(host.output,reserved,unique,archived,restored,&items,&trees,&radii,&groups)==Status::Ok &&
            archived==regions && restored==menus && unique.size()==1 && items.size()==1 && trees.size()==1 &&
            groups.size()==1 && radii.empty(),"legacy reservation applied to socket directory");
}

void SocketBudget(Fixture& files,bool groups) {
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.trial=host.allocationTrial=host.treeTrial=host.radiusTrial=true;
    host.groupTrial=groups;
    host.sourceMode=groups?NMB_SOURCE_SOCKETS:NMB_SOURCE_ALL;
    host.mods={{std::string(255,'a'),files.a.root}};
    const std::string kind=groups?"SocketExclusiveGroup":"SocketScopeRadiusOverlapCategory";
    std::string xml=R"(<Enums><UniqueType Name="North"/>)";
    for(unsigned i=0;i<3500;++i)
        xml+="<"+kind+" Name=\""+(groups?"Group":"Radius")+std::to_string(1000+i)+"\"/>";
    if (groups) xml+=R"(<SocketScopeRadiusOverlapCategory Name="RadiusLast"/>)";
    files.Write(files.a,xml+"</Enums>");
    host.Send(sources);
    // Independent wire lengths. The 255-byte owner occurs in every row.
    const size_t count=groups?3459:3317;
    const auto cost=groups?303u:316u;
    Require(host.calls==1 && host.last==1 && host.groups.size()+host.radii.size()==count &&
            host.log.size()==3500-count+unsigned(groups) && host.log.front().find("category="+kind)!=std::string::npos &&
            (!groups || (host.radii.empty() && host.log.back().find("category=SocketScopeRadiusOverlapCategory")!=std::string::npos)) &&
            host.log.back().find("record budget")!=std::string::npos,"socket overflow blocked source");
    host.Exchange(worlds,1,NMB_ENUM_STAGE);
    host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
    Require(host.freezes==1 && host.routes.size()==1 && host.routes[0].saved_id==67 &&
            host.output.size()==16+289+cost*count,"socket budget lost UniqueType");
    host.input=host.output;
    // A small replacement source fits on its own. Neither addition fits
    // beside the dormant rows, but the original route must remain usable.
    files.Write(files.a,"<Enums><UniqueType Name=\"South\"/><"+kind+" Name=\"Replacement\"/></Enums>");
    host.Send(sources);
    Require(host.calls==1 && host.last==1 && host.log.empty(),"replacement selection");
    host.Exchange(worlds,2,NMB_ENUM_STAGE);
    host.Exchange(worlds,2,NMB_ENUM_CONFIRM);
    Require(host.freezes==2 && host.output==host.input && host.routes.size()==1 &&
            host.routes[0].incoming && host.routes[0].saved_id==67 && host.routes[0].process_ordinal==38 &&
            host.log.size()==2 && host.log[0].find("category=UniqueType")!=std::string::npos &&
            host.log[1].find("category="+kind)!=std::string::npos,"old socket directory became opaque");

    if (!groups) return;
    // A cold process proposes three fixed-width additions. The loaded
    // world has only 174 bytes free, less than any of the new rows.
    Host cold;
    SourceRegistration fresh(Host::Log);
    nee::WorldDirectory selected(fresh);
    cold.trial=cold.allocationTrial=cold.treeTrial=cold.radiusTrial=cold.groupTrial=true;
    cold.mods=host.mods;
    cold.input=host.input;
    files.Write(files.a,R"(<Enums><UniqueType Name="North"/><Region Name="NewMap"/>
        <ItemAllocation Name="NewSlot"/><FreeAreaType Name="NewTree"/></Enums>)");
    cold.Send(fresh);
    Require(cold.calls==1 && cold.prefix.size()==1 && cold.items.size()==1 && cold.trees.size()==1 &&
            cold.log.empty(),"mixed budget fixture");
    auto exchange=[&](unsigned generation) {
        cold.Exchange(selected,generation,NMB_ENUM_STAGE);
        cold.Exchange(selected,generation,NMB_ENUM_CONFIRM);
    };
    exchange(1);
    Require(cold.freezes==1 && cold.output==cold.input && cold.routes.size()==1 && cold.routes[0].incoming &&
            cold.compatible && !cold.allocationConflict && !cold.treeConflict &&
            cold.regionRoutes.empty() && cold.allocationRoutes.empty() && cold.treeRoutes.empty() &&
            cold.log.size()==3,"fixed-width additions displaced a full socket directory");
    for (auto category:{"Region","ItemAllocation","FreeAreaType"})
        Require(std::count_if(cold.log.begin(),cold.log.end(),[&](const auto& line) {
            return line.find(std::string("category=")+category+" ")!=std::string::npos &&
                   line.find("record budget exceeded")!=std::string::npos;
        })==1,"missing fixed-width overflow diagnostic");
    cold.input.clear();
    exchange(2);
    Require(cold.freezes==2 && cold.regionRoutes.size()==1 && cold.allocationRoutes.size()==1 &&
            cold.treeRoutes.size()==1,"world-local budget rejection changed the process");
    // A shorter, independent claim still fits beside the unchanged rows.
    cold.input=host.input;
    cold.mods.push_back(files.b);
    files.Write(files.b,R"(<Enums><FreeAreaType Name="Willow"/></Enums>)");
    cold.Send(fresh);
    exchange(3);
    Require(cold.freezes==3 && cold.routes.size()==1 && cold.routes[0].incoming &&
            cold.output.size()==cold.input.size()+19+4+12+6 && cold.treeRoutes.size()==1 &&
            cold.treeRoutes[0].process_ordinal==21 && cold.treeRoutes[0].saved_ordinal==20 &&
            !cold.treeRoutes[0].incoming && cold.log.size()==3,"short tree lost after returning to full world");
    using namespace nee::saved;
    std::array<const char*,FirstOrdinal> reserved{};
    for (size_t i=0;i<reserved.size();++i) reserved[i]=cold.table[i].name;
    Directory unique,regions,items,trees,radii,exclusive;
    std::vector<SavedMenu> menus;
    Require(DecodeWorld(cold.output,reserved,unique,regions,menus,&items,&trees,&radii,&exclusive)==Status::Ok &&
            trees==Directory{{{"beta","FreeAreaType","Willow"},21,20}} && regions.empty() && items.empty() &&
            menus.empty() && radii.empty() && exclusive.size()==count,"unexpected mixed directory");
    Bytes previous;
    Require(EncodeWorld(unique,regions,menus,reserved,previous,items,{},radii,exclusive)==Status::Ok &&
            previous==cold.input,"unrelated IDs changed beside Willow");
}

void ExclusiveSources(Fixture& files) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.trial=host.allocationTrial=host.treeTrial=host.radiusTrial=host.groupTrial=true;
    host.mods={files.a,files.b};
    files.Write(files.a,"<Enums><SocketExclusiveGroup Name=\"Twin\"/><SocketExclusiveGroup Name=\"Mod20\"/>"
        "<SocketExclusiveGroup Name=\"Specialist\"/><SocketExclusiveGroup Name=\"North\"/>"
        "<SocketScopeRadiusOverlapCategory Name=\"North\"/></Enums>");
    files.Write(files.b,"<Enums><SocketExclusiveGroup Name=\"Twin\"/><SocketExclusiveGroup Name=\"South\"/></Enums>");
    host.Send(sources,127,true);
    Require(!host.calls && host.groups.empty(),"short group event");
    host.rejectGroups=true;
    host.Send(sources);
    Require(!host.calls && host.groups.empty(),"rejected groups");
    host.radii.clear(); // The real host discards every staged tail.
    host.rejectGroups=false;
    host.Send(sources);
    Require(host.calls==1 && host.radii.size()==1 && host.groups.size()==2 &&
            host.groups[0].ordinal==80 && host.groups[0].id==85 && host.groups[1].ordinal==81 &&
            host.groups[1].id==86 && !std::strcmp(host.groups[0].owner,"alpha") &&
            !std::strcmp(host.groups[1].owner,"beta") && !std::strcmp(host.groups[0].name,"North") &&
            !std::strcmp(host.groups[1].name,"South"),"group ownership and reserved names");
    host.radii.clear();
    host.groups.clear();
    host.Send(sources);
    Require(host.calls==1 && host.groups.size()==2 && host.radii.size()==1,"group proposal rollback");
    host.Exchange(worlds,1,NMB_ENUM_STAGE);
    host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
    Require(host.freezes==1 && !host.output.empty(),"group world");
    auto original=host.output;
    host.input=original;
    host.mods.clear();
    host.Send(sources);
    Require(host.calls==1 && host.groups.size()==2,"group prefix removal");
    host.Exchange(worlds,2,NMB_ENUM_STAGE);
    host.Exchange(worlds,2,NMB_ENUM_CONFIRM);
    Require(host.freezes==2 && host.output==original,"passive group world");
    host.mods={files.a,files.b};
    host.Send(sources);
    std::array<const char*,FirstOrdinal> reserved{};
    for (size_t i=0;i<reserved.size();++i) reserved[i]=host.table[i].name;
    Directory old{{{"absent","SocketExclusiveGroup","NORTH"},85,80}};
    Require(EncodeAll({},{},reserved,host.input,{},{},{},old)==Status::Ok,"group conflict setup");
    host.Exchange(worlds,3,NMB_ENUM_STAGE);
    host.Exchange(worlds,3,NMB_ENUM_CONFIRM);
    Directory unique,regions,allocations,trees,radii,groups;
    Require(host.freezes==3 && DecodeAll(host.output,reserved,unique,regions,&allocations,&trees,&radii,&groups)==Status::Ok
            && groups.size()==2 && groups.front()==old.front() && groups.back().definition.name=="South"
            && groups.back().definition.modId=="beta" && groups.back().id==86 && groups.back().ordinal==81
            && radii.size()==1,"group conflict dropped unrelated claim");
    host.groups.back().id=81;
    host.Send(sources);
    Require(!host.calls,"ordinal used as group ID");
    host.groups.back().id=86;
    host.groups.back().owner[0]='x';
    host.Send(sources);
    Require(!host.calls,"changed group owner");
    host.groups.clear();
    host.Send(sources);
    Require(!host.calls,"confirmed group rollback");
}

void RadiusSources(Fixture& files) {
    Host host;
    SourceRegistration sources(Host::Log);
    host.trial=host.allocationTrial=host.treeTrial=host.radiusTrial=true;
    host.mods={{std::string(255,'a'),files.a.root}};
    files.Write(files.a,"<Enums><SocketScopeRadiusOverlapCategory Name=\"North\"/></Enums>");
    host.Send(sources,127,true);
    Require(!host.calls && host.radii.empty(),"short radius event");
    host.Send(sources);
    Require(host.calls==1 && host.radii.size()==1 && host.radii.front().ordinal==26,"radius recovery");
    host.radii.clear();
    host.Send(sources);
    Require(host.calls==1 && host.radii.size()==1,"tentative radius rollback");
    host.Send(sources);
    host.radii[0].owner[0]='x';
    host.Send(sources);
    Require(!host.calls,"changed radius owner");
    host.radii[0].owner[0]='a';
    host.radii[0].id=65535;
    host.Send(sources);
    Require(!host.calls,"invalid radius prefix");
    host.radii[0].id=26;
    host.mods.clear();
    host.Send(sources);
    Require(host.calls==1 && host.radii.size()==1,"inactive radius prefix");
    host.radii.clear();
    host.Send(sources);
    Require(!host.calls,"confirmed radius rollback");
}

void FreeAreaSources(Fixture& files) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    host.trial=host.allocationTrial=host.treeTrial=true;
    std::string xml="<Enums>";
    for (unsigned i=100;i<=336;++i)
        xml+="<FreeAreaType Name=\"Tree"+std::to_string(i)+"\"/>";
    files.Write(files.a,xml+"</Enums>");
    host.mods={files.a};
    host.Send(sources);
    Require(host.calls==1 && host.trees.size()==236 && !host.log.empty() &&
            host.trees.front().id==21 && host.trees.back().ordinal==255 &&
            !std::strcmp(host.trees.back().name,"Tree335"),"tree source range");
    // The unconfirmed tree-only proposal may still roll back.
    host.trees.clear();
    host.Send(sources);
    Require(host.calls==1 && host.trees.size()==236,"tree rollback");
    host.Send(sources);
    auto prior=host.trees;
    host.trees.back().owner[0]='x';
    host.Send(sources);
    Require(!host.calls,"changed tree prefix");
    host.trees.clear();
    host.Send(sources);
    Require(!host.calls,"confirmed tree prefix shrank");
    host.trees=prior;
    host.Send(sources);
    Require(host.calls==1,"tree prefix recovery");
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    auto exchange=[&](unsigned generation) {
        host.output.clear();
        host.Exchange(worlds,generation,NMB_ENUM_STAGE);
        host.Exchange(worlds,generation,NMB_ENUM_CONFIRM);
    };
    exchange(1);
    Directory unique,regions,items,trees;
    Require(DecodeAll(host.output,reserved,unique,regions,&items,&trees)==Status::Ok &&
        trees.size()==236 && host.treeRoutes.size()==236 && !host.treeRoutes.back().incoming &&
        host.treeRoutes.back().saved_id==256,"tree registration archive");
    host.input=host.output;
    host.mods.clear();
    host.Send(sources);
    exchange(2);
    Require(host.input==host.output && host.treeRoutes.size()==236 &&
            host.treeRoutes.back().incoming,"tree owner removal");
    trees.front().definition.modId="foreign";
    Require(EncodeAll({}, {},reserved,host.input,{},trees)==Status::Ok,"tree conflict input");
    exchange(3);
    Require(host.treeConflict && host.treeRoutes.empty() && host.output==host.input,
            "incompatible trees were mapped");
    host.treeTrial=false;
    const auto frozen=host.freezes;
    exchange(4);
    Require(host.freezes==frozen,"three-category confirmation accepted");
}

void CombinedRollback(Fixture& files,bool trees) {
    Host host;
    SourceRegistration sources(Host::Log);
    host.trial=host.allocationTrial=true;
    host.mods={files.a};
    host.treeTrial=trees;
    files.Write(files.a,std::string(R"(<Enums><UniqueType Name="Joint"/><Region Name="Joint"/><ItemAllocation Name="Joint"/>)")+
                (trees?R"(<FreeAreaType Name="Joint"/></Enums>)":"</Enums>"));
    host.malformed=true;
    host.Send(sources);
    Require(!host.calls,"malformed joint proposal accepted");
    host.malformed=false;
    host.Send(sources);
    const auto table=host.table;
    const auto regions=host.prefix;
    const auto items=host.items;
    Require(table.size()==nee::saved::FirstOrdinal+1 && regions.size()==1 && items.size()==1,"joint proposal");
    const auto treeRows=host.trees;
    Require(treeRows.size()==unsigned(trees),"missing tree proposal");
    for (unsigned mask=1;mask<(trees?15u:7u);++mask) {
        host.trees=treeRows;
        if (mask&8) host.trees.clear();
        host.table=table;
        host.prefix=regions;
        host.items=items;
        if (mask&1) host.table.pop_back();
        if (mask&2) host.prefix.clear();
        if (mask&4) host.items.clear();
        host.Send(sources);
        Require(!host.calls && !host.log.empty(),"partial category rollback accepted");
    }
    host.table.resize(nee::saved::FirstOrdinal);
    host.prefix.clear();
    host.items.clear();
    host.trees.clear();
    host.failSource=0;
    host.Send(sources);
    Require(!host.calls,"incomplete source list during rollback");
    host.failSource=-1;
    host.prefix=regions;
    host.items=items;
    host.Send(sources);
    Require(!host.calls,"mixed prefix after interrupted rollback");
    host.prefix.clear();
    host.items.clear();
    host.Send(sources);
    Require(host.calls==1 && host.table.size()==table.size() && host.items.size()==1 &&
            host.prefix.size()==1 && host.trees.size()==treeRows.size(),"joint retry after rollback");
    host.Send(sources);
    Require(host.calls==1 && !host.last,"confirmed joint prefix");
    host.table.pop_back();
    host.items.clear();
    host.trees.clear();
    host.prefix.clear();
    host.Send(sources);
    Require(!host.calls,"lost confirmed joint prefix");
}

void AllocationRestart(Fixture& files) {
    using namespace nee::saved;
    files.Write(files.a,R"(<Enums><ItemAllocation Name="Group100"/></Enums>)");
    std::string xml=R"(<Enums><UniqueType Name="Group100"/><Region Name="Group100"/>)";
    for (unsigned i=101;i<=121;++i)
        xml+="<ItemAllocation Name=\"Group"+std::to_string(i)+"\"/>";
    files.Write(files.b,xml+"</Enums>");
    Bytes single,full,swapped;
    for (unsigned run=0;run<4;++run) {
        Host host;
        SourceRegistration sources(Host::Log);
        nee::WorldDirectory worlds(sources);
        host.trial=host.allocationTrial=true;
        if (run!=2) host.mods={files.a};
        if (run==1 || run==3) host.mods.push_back(files.b);
        host.malformed=true;
        host.Send(sources);
        Require(!host.calls,"malformed combined payload");
        host.malformed=false;
        host.reject=true;
        host.Send(sources);
        Require(host.calls==1 && host.items.empty() && host.prefix.empty(),"rejected triple");
        host.reject=false;
        host.Send(sources);
        host.Send(sources);
        const bool all=run==1 || run==3;
        Require(host.calls==1 && host.items.size()==(all?21u:run==2?0u:1u) &&
                host.prefix.size()==unsigned(all) && host.table.size()==FirstOrdinal+unsigned(all),
                "combined source count");
        if (all) {
            Require(!host.log.empty(),"missing allocation overflow log");
            host.items.back().owner[0]='x';
            host.Send(sources);
            Require(!host.calls,"changed allocation owner");
            host.items.back().owner[0]='b';
            host.Send(sources);
            Require(host.calls==1,"recovered allocation prefix");
        }
        std::array<const char*,FirstOrdinal> reserved{};
        for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
        for (unsigned generation=1;generation<=(run>=2?3u:1u);++generation) {
            const bool other=run==3 && generation==2;
            if (run>=2) host.input=other?swapped:generation==2?single:full;
            host.output.clear();
            host.Exchange(worlds,generation,NMB_ENUM_STAGE);
            host.Exchange(worlds,generation,NMB_ENUM_CONFIRM);
            Directory unique,regions,items;
            std::vector<SavedMenu> menus;
            const bool large=run && (generation!=2 || other);
            Require(host.allocationRoutes.size()==(large?21u:1u) &&
                    host.allocationNames.size()==host.allocationRoutes.size(),"missing allocation confirmation");
            Require(DecodeWorld(host.output,reserved,unique,regions,menus,&items)==Status::Ok &&
                    items.size()==(large?21u:1u) && unique.size()==unsigned(large) &&
                    regions.size()==unsigned(large),"allocation archive count");
            for (unsigned i=0;i<items.size();++i) {
                const auto& row=items[i];
                const auto name=other && (i==0 || i==20)?20-i:i;
                const auto& route=host.allocationRoutes[i];
                Require(route.saved_id==57+i && route.saved_ordinal==43+i && route.process_ordinal==43+name &&
                        route.incoming==unsigned(run>=2) && row.definition.name==host.allocationNames[name].name &&
                        row.definition.modId==host.allocationNames[name].owner,"world allocation route");
                Require(row.definition.modId==(name?"beta":"alpha") &&
                        row.definition.name=="Group"+std::to_string(100+name) && row.id==57+i &&
                        row.ordinal==43+i && row.mask==(uint64_t{1}<<(43+i)),"saved allocation identity");
            }
            if (!run) single=host.output;
            if (run==1) {
                full=host.output;
                // The second world assigns the same two names to opposite mask ends.
                std::swap(items.front().definition,items.back().definition);
                Require(EncodeWorld(unique,regions,menus,reserved,swapped,items)==Status::Ok &&
                        swapped!=full,"alternate allocation world");
            }
            Require(host.output==(other?swapped:large?full:single),"allocation archive changed across worlds");
        }
        if (run==3) {
            Directory unique,regions,items;
            std::vector<SavedMenu> menus;
            Require(DecodeWorld(full,reserved,unique,regions,menus,&items)==Status::Ok,"allocation conflict setup");
            items.back().definition.modId="another-owner";
            Require(EncodeWorld(unique,regions,menus,reserved,host.input,items)==Status::Ok,"conflicting owner");
            host.output.clear();
            host.Exchange(worlds,4,NMB_ENUM_STAGE);
            host.Exchange(worlds,4,NMB_ENUM_CONFIRM);
            Require(host.allocationConflict && host.allocationNames.empty() && host.allocationRoutes.empty() &&
                    host.compatible && host.regionRoutes.size()==1 && host.routes.size()==1 &&
                    host.output==host.input,"allocation conflict lost unrelated routes or changed payload");
            host.input=full;
            host.Exchange(worlds,5,NMB_ENUM_STAGE);
            host.Exchange(worlds,5,NMB_ENUM_CONFIRM);
            Require(!host.allocationConflict && host.allocationRoutes.size()==21 && host.output==full,
                    "allocation conflict leaked into next world");
        }
    }
}

void FullRegionRestart(Fixture& files) {
    using namespace nee::saved;
    files.Write(files.a,R"(<Enums><Region Name="TestRegion100"/></Enums>)");
    std::string xml="<Enums>";
    for (unsigned i=101;i<=123;++i)
        xml+="<Region Name=\"TestRegion"+std::to_string(i)+"\"/>";
    files.Write(files.b,xml+"</Enums>");

    Bytes original;
    for (unsigned run=0;run<3;++run) {
        Host host;
        SourceRegistration sources(Host::Log);
        nee::WorldDirectory worlds(sources);
        host.trial=true;
        host.mods={files.b};
        if (run!=1) host.mods.push_back(files.a);
        host.Send(sources);
        // Read the published prefix back, including bit 31 on a full pass.
        host.Send(sources);
        Require(host.calls==1 && host.prefix.size()==(run==1?23u:24u),"full Region prefix");
        host.input=original;
        host.Exchange(worlds,1,NMB_ENUM_STAGE);
        host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
        Require(host.compatible && host.regionNames.size()==24 && host.regionRoutes.size()==24,
                "incomplete Region routes after restart");
        std::array<const char*,FirstOrdinal> reserved{};
        for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
        Directory unique,regions;
        Require(DecodeAll(host.output,reserved,unique,regions)==Status::Ok && unique.empty() &&
            regions.size()==24,"full Region save");
        if (!run) original=host.output;
        Require(host.output==original,"Region directory changed after restart");
        for (unsigned i=0;i<24;++i) {
            // Without alpha its saved name follows the 23 active beta names.
            const auto slot=run==1 ? (i+23)%24 : i;
            const auto& route=host.regionRoutes[i];
            const auto& name=host.regionNames[slot];
            const auto& row=regions[i];
            Require(route.saved_id==12+i && route.saved_ordinal==8+i &&
                route.process_ordinal==8+slot && route.incoming==(run!=0) &&
                name.ordinal==8+slot && name.id==12+slot &&
                row.definition.name=="TestRegion"+std::to_string(100+i) &&
                row.definition.name==name.name && row.definition.modId==(i?"beta":"alpha") &&
                row.definition.modId==name.owner && row.mask==(uint64_t{1}<<(8+i)),
                "wrong Region owner, mask or route after restart");
        }
    }
}

void RegionSources(Fixture& files) {
    using namespace nee::saved;
    Host host;
    SourceRegistration sources(Host::Log);
    nee::WorldDirectory worlds(sources);
    files.Write(files.a,R"(<Enums><Region Name="South"/></Enums>)");
    files.Write(files.b,R"(<Enums><UniqueType Name="South"/><Region Name="North"/><Region Name="SOUTH"/></Enums>)");
    host.trial=true;
    host.mods={files.a};
    host.reject=true;
    host.Send(sources);
    Require(host.calls==1 && host.prefix.empty(),"failed transaction published");
    host.reject=false;
    host.Send(sources);
    Require(host.prefix.size()==1 && host.table.size()==38,"region-only registration");
    host.Exchange(worlds,1,NMB_ENUM_STAGE);
    host.Exchange(worlds,1,NMB_ENUM_CONFIRM);
    std::array<const char*,FirstOrdinal> reserved{};
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    Directory unique,regions;
    const Directory south{{{"alpha","Region","South"},12,8,256}};
    Require(DecodeAll(host.output,reserved,unique,regions)==Status::Ok && unique.empty() &&
            regions==south && host.routes.empty(),"region-only save omitted");
    Require(host.compatible && host.confirmations==1 && host.regionNames.size()==1 &&
        host.regionRoutes.size()==1 && !host.regionRoutes[0].incoming,"new claim became input");
    host.input=host.output;
    auto first=host.prefix;
    host.prefix.clear();
    host.Send(sources);
    Require(!host.calls,"lost confirmed region");
    host.prefix=first;
    strcpy_s(host.prefix[0].owner,"beta");
    host.Send(sources);
    Require(!host.calls,"owner changed");
    host.prefix=first;
    host.malformed=true;
    host.Send(sources);
    Require(!host.calls,"payload downgrade");
    host.malformed=false;
    host.mods={files.b,files.a};
    host.Send(sources);
    Require(host.prefix.size()==2 && host.table.size()==39 && host.log.size()==1,"mixed categories");
    for (unsigned i=0;i<FirstOrdinal;++i) reserved[i]=host.table[i].name;
    host.Exchange(worlds,2,NMB_ENUM_STAGE);
    host.Exchange(worlds,2,NMB_ENUM_CONFIRM);
    Require(DecodeAll(host.output,reserved,unique,regions)==Status::Ok && unique.size()==1 &&
            regions.size()==2 && regions[0]==south.front() && regions[1].definition.name=="North","append");
    Require(host.confirmations==2 && host.compatible && host.regionRoutes.size()==2 &&
        host.regionRoutes[0].incoming && !host.regionRoutes[1].incoming,"append routes");
    for (unsigned i=0;i<3;++i) {
        Directory prior;
        if (i==0) prior={{{"other","Region","South"},12,8,256}};
        else if (i==2) prior={{{"other","Region","Last"},65534,8,256}};
        else for (unsigned j=0;j<24;++j)
            prior.push_back({{"other","Region","Other"+std::to_string(j)},12+j,8+j,uint64_t{1}<<(8+j)});
        std::vector<SavedMenu> menus{{0,prior.front().id,{}}};
        menus.front().value.left={{962,0}};
        Require(EncodeWorld({},prior,menus,reserved,host.input)==Status::Ok,"conflict input");
        host.output.clear();
        host.Exchange(worlds,3+i,NMB_ENUM_STAGE);
        const char* reasons[]{"owner conflict","table full","ID space exhausted"};
        Require(host.log.size()>=2 && host.log[host.log.size()-2].find(
            std::string("category=Region reason=")+reasons[i])!=std::string::npos,"Region diagnostic");
        host.Exchange(worlds,3+i,NMB_ENUM_CONFIRM);
        std::vector<SavedMenu> recovered;
        Require(DecodeWorld(host.output,reserved,unique,regions,recovered)==Status::Ok && prior==regions &&
                menus==recovered && unique.size()==1 && host.routes.size()==1,"Region conflict lost UniqueType");
        Require(host.confirmations==3+i && !host.compatible && host.regionRoutes.empty() &&
            host.regionNames.empty(),"incompatible regions exposed");
        host.input=host.output;
        NmbEnumPin change{};
        strcpy_s(change.name,prior.front().definition.name.c_str());
        strcpy_s(change.owner,"other");
        change.left=1;
        change.building=964;
        Require(!host.Pin(worlds,3+i,change),"incompatible Region menu edited");
    }
    const Directory absent{{{"other","Region","Remote"},120,8,256}};
    Require(EncodeAll({},absent,reserved,host.input)==Status::Ok,"absent fixture");
    host.output.clear();
    host.Exchange(worlds,6,NMB_ENUM_STAGE);
    host.malformed=true;
    host.Exchange(worlds,6,NMB_ENUM_CONFIRM);
    Require(host.output.empty() && host.confirmations==5,"downgraded confirm");
    host.malformed=false;
    host.Exchange(worlds,7,NMB_ENUM_STAGE);
    host.Exchange(worlds,7,NMB_ENUM_CONFIRM);
    Require(host.compatible && host.regionNames.size()==3 && host.prefix.size()==2 &&
        host.regionRoutes.size()==3 && host.regionRoutes[0].saved_id==120 &&
        host.regionRoutes[0].process_ordinal==10 && host.regionRoutes[0].incoming &&
        !host.regionRoutes[1].incoming && !host.regionRoutes[2].incoming,"world-only definition");
    host.input.clear();
    host.Exchange(worlds,8,NMB_ENUM_STAGE);
    host.Exchange(worlds,8,NMB_ENUM_CONFIRM);
    Require(host.compatible && host.confirmations==7 && host.regionNames.size()==2 &&
        host.regionRoutes.size()==2 && !host.regionRoutes[0].incoming,"world-only tail leaked");
}

void Worlds(Fixture& files) {
    using namespace nee;
    Host host;
    SourceRegistration receiver(Host::Log);
    WorldDirectory worlds(receiver);
    files.Write(files.a,R"(<Enums><UniqueType Name="Zulu"/></Enums>)");
    files.Write(files.b,R"(<Enums><UniqueType Name="Apple"/></Enums>)");
    host.mods={files.a};
    host.Send(receiver);
    auto missing=[](uint64_t id) { return NmbSaveDataRecord{sizeof(NmbSaveDataRecord),NMB_SAVE_DATA_MISSING,id}; };
    auto present=[](uint64_t id,const saved::Bytes& data) {
        return NmbSaveDataRecord{sizeof(NmbSaveDataRecord),NMB_SAVE_DATA_PRESENT,id,1,
            static_cast<uint32_t>(data.size()),data.data(),0};
    };
    auto capture=[&](NmbSaveDataRecord input,bool replace) {
        saved::Bytes bytes(4096);
        input.snapshot_id=77;
        uint32_t length{},version{};
        auto result=WorldDirectory::Capture(&input,bytes.data(),static_cast<uint32_t>(bytes.size()),
                                            &length,&version,&worlds);
        Require(replace ? result==NMB_SAVE_DATA_REPLACE && version==1 && length :
            result==NMB_SAVE_DATA_KEEP && !length && !version,"capture result");
        bytes.resize(length);
        return bytes;
    };
    auto fresh=missing(1);
    Require(worlds.Stage(fresh,host.table,host.sequence) && worlds.Tail(1).empty(),"fresh stage");
    auto initial=worlds.Confirm(1,host.table,host.sequence);
    Require(initial && !initial->mapping.ReadId(67) && worlds.Commit(fresh,host.sequence),"fresh world");
    auto a=capture(fresh,true);
    Require(a==initial->encoded,"fresh capture");
    auto broken=a;
    broken.back()^=1;
    Require(!worlds.Stage(present(2,broken),host.table,host.sequence) && worlds.Active(1)==initial,"bad archive");
    auto future=present(3,a);
    future.payload_version=2;
    Require(!worlds.Stage(future,host.table,host.sequence),"future directory");
    auto unreadable=missing(4);
    unreadable.status=NMB_SAVE_DATA_UNREADABLE;
    Require(!worlds.Stage(unreadable,host.table,host.sequence),"unreadable directory");

    // Simulate a clean launch with only Apple, which now occupies ID 67.
    Host restarted;
    SourceRegistration sources(Host::Log);
    WorldDirectory loaded(sources);
    restarted.mods={files.b};
    restarted.Send(sources);
    auto loadA=present(5,a);
    Require(loaded.Stage(loadA,restarted.table,restarted.sequence),"stage missing mod");
    auto tail=loaded.Tail(5);
    Require(tail.size()==1 && tail[0].id==68 && !strcmp(tail[0].name,"Zulu"),"restore missing Zulu");
    Require(!loaded.Confirm(5,restarted.table,restarted.sequence) && !loaded.Commit(loadA,restarted.sequence),"unpublished tail");
    loadA.world_generation=6;
    Require(loaded.Stage(loadA,restarted.table,restarted.sequence),"retry load");
    tail=loaded.Tail(6);
    restarted.table.push_back(tail.front());
    auto privateA=loaded.Confirm(6,restarted.table,restarted.sequence);
    Require(privateA && privateA->mapping.ReadId(67)==saved::Numbers{68,39} &&
        !privateA->mapping.ReadId(68) && !loaded.Active(6),"private translation before children");
    loaded.Abort(6);
    Require(!loaded.Commit(loadA,restarted.sequence) && sources.ProposedProcess().size()==2,"aborted publication");
    auto b=missing(7);
    Require(loaded.Stage(b,restarted.table,restarted.sequence) && loaded.Confirm(7,restarted.table,restarted.sequence) && loaded.Commit(b,restarted.sequence),"world B");
    auto activeB=loaded.Active(7);
    Require(activeB->mapping.Saved().size()==1 && !activeB->mapping.FromProcessOrdinal(39),"B inherited A");
    loadA.world_generation=8;
    Require(loaded.Stage(loadA,restarted.table,restarted.sequence) && loaded.Tail(8).empty() && loaded.Confirm(8,restarted.table,restarted.sequence),
            "reuse canceled slot");
    loaded.Abort(6);
    Require(loaded.Active(7)==activeB && !loaded.Active(8),"old world changed before commit");
    loaded.Retire(7);
    Require(loaded.Commit(loadA,restarted.sequence) && !loaded.Active(7) && loaded.Active(8)->encoded==privateA->encoded,
            "B to A publication");
    uint32_t length{},version{};
    auto snapshot=loadA;
    snapshot.snapshot_id=89;
    saved::Bytes extended(4096);
    Require(WorldDirectory::Capture(&snapshot,extended.data(),1,&length,&version,&loaded)==NMB_SAVE_DATA_KEEP &&
        !length && !version,"short output");
    Require(WorldDirectory::Capture(&snapshot,extended.data(),4096,&length,&version,&loaded)==NMB_SAVE_DATA_REPLACE &&
        length && version==1,"capture restored owner");
    extended.resize(length);
    Require(extended==privateA->encoded && !loaded.Frozen(snapshot),"capture mismatch");
    auto frozen=present(8,extended);
    frozen.snapshot_id=89;
    Require(loaded.Frozen(frozen),"verified snapshot rejected");
    frozen.world_generation=7;
    Require(!loaded.Frozen(frozen),"stale frozen bytes");
    restarted.mods={files.a,files.b};
    restarted.Send(sources);
    auto returned=present(9,extended);
    Require(loaded.Stage(returned,restarted.table,restarted.sequence) && loaded.Confirm(9,restarted.table,restarted.sequence),"owner return");
    loaded.Retire(8);
    Require(loaded.Commit(returned,restarted.sequence) && loaded.Active(9)->mapping.ReadId(68)==saved::Numbers{67,38} &&
            loaded.Active(9)->mapping.ReadId(67)==saved::Numbers{68,39},"stable identity");
    auto changed=present(10,extended);
    Require(loaded.Stage(changed,restarted.table,restarted.sequence),"source reload fixture");
    restarted.Send(sources);
    Require(!loaded.Confirm(10,restarted.table,restarted.sequence),"stale source generation");
    changed.world_generation=11;
    Require(loaded.Stage(changed,restarted.table,restarted.sequence) && loaded.Confirm(11,restarted.table,restarted.sequence),"stage mismatch");
    loaded.Retire(9);
    Require(!loaded.Commit(present(11,a),restarted.sequence) && !loaded.Active(11),"changed record at publication");
    Require(!loaded.Stage(returned,restarted.table,restarted.sequence),"old generation reused");
    auto pending=present(12,extended);
    Require(loaded.Stage(pending,restarted.table,restarted.sequence) &&
            loaded.Confirm(12,restarted.table,restarted.sequence),"confirmed before source switch");
    restarted.Send(sources);
    Require(!loaded.Commit(pending,restarted.sequence),"changed sources after confirmation");
    Host rollback;
    SourceRegistration retried(Host::Log);
    rollback.mods={files.a,files.b};
    rollback.Send(retried);
    Require(rollback.table.size()==40,"proposal");
    rollback.table.resize(39);
    rollback.Send(retried);
    Require(!rollback.calls,"partial rollback accepted");
    rollback.table.resize(38);
    rollback.mods={files.a};
    rollback.Send(retried);
    Require(rollback.calls==1 && rollback.table.size()==39 && rollback.table[38].id==67 &&
        !strcmp(rollback.table[38].name,"Zulu"),"complete rollback prevented retry");
    WorldDirectory accepted(retried);
    Require(accepted.Stage(missing(1),rollback.table,rollback.sequence),"verified source prefix");
    rollback.table.resize(38);
    rollback.Send(retried);
    Require(!rollback.calls,"confirmed prefix shortened");
    Host constrained;
    SourceRegistration limited(Host::Log);
    WorldDirectory blank(limited);
    constrained.Send(limited,38);
    Require(!blank.Stage(present(1,a),constrained.table,constrained.sequence),"ignored host limit");
    Require(!blank.Stage(missing(2),constrained.table,0),"missing host receipt");
    auto empty=missing(3);
    Require(blank.Stage(empty,constrained.table,constrained.sequence) &&
        blank.Confirm(3,constrained.table,constrained.sequence) &&
        blank.Commit(empty,constrained.sequence),"empty world");
    empty.snapshot_id=1;
    Require(blank.Frozen(empty),"empty missing record rejected");
    auto previous=constrained.sequence;
    constrained.reject=true;
    constrained.Send(limited);
    Require(!blank.Stage(missing(4),constrained.table,previous) &&
        !blank.Stage(missing(5),constrained.table,constrained.sequence),"rejected submission reused");
}

void FullArchive(Fixture& files) {
    using namespace nee;
    Host first;
    SourceRegistration sources(Host::Log);
    WorldDirectory directory(sources);
    std::string xml="<Enums>";
    for (unsigned i=1;i<=87;++i)
        xml+="<UniqueType Name=\"Capacity"+std::to_string(1000+i).substr(1)+"\"/>";
    xml+=R"(<UniqueType Name="Terminal"/><UniqueType Name="ZZOverflow"/><UniqueType Name="Mod1"/><UniqueType Name="Duplicate"/></Enums>)";
    files.Write(files.a,xml);
    files.Write(files.b,R"(<Enums><UniqueType Name="AnotherFamily"/><UniqueType Name="duplicate"/></Enums>)");
    first.mods={files.a,files.b};
    first.Send(sources);
    Require(first.log.size()==4 && first.last==89 && first.table.size()==127 &&
            !std::strcmp(first.table[126].name,"Terminal"),"full source selection");
    first.Exchange(directory,1,NMB_ENUM_STAGE);
    Require(first.calls==2 && !first.last && first.output.empty(),"fresh stage");
    first.Exchange(directory,1,NMB_ENUM_CONFIRM);
    Require(first.routes.size()==89 && !first.output.empty(),"fresh directory");

    // Two saved-only names no longer fit the full process table, and
    // the two active replacements cannot take their saved slots.
    {
        std::array<const char*,saved::FirstOrdinal> reserved{};
        for (unsigned i=0;i<reserved.size();++i) reserved[i]=first.table[i].name;
        saved::Directory prior;
        Require(saved::Decode(first.output,reserved,prior)==saved::Status::Ok,"full fixture");
        prior[0].definition={"old","UniqueType","AbsentFirst"};
        prior[44].definition={"old","UniqueType","AbsentMiddle"};
        Host full;
        SourceRegistration names(Host::Log);
        WorldDirectory selected(names);
        full.mods=first.mods;
        full.Send(names);
        full.log.clear();
        Require(saved::Encode(prior,reserved,full.input)==saved::Status::Ok,"overflow input");
        full.Exchange(selected,1,NMB_ENUM_STAGE);
        full.Exchange(selected,1,NMB_ENUM_CONFIRM);
        Require(full.input==full.output && full.routes.size()==87 && full.log.size()==4,
                "overflow must retain definitions and unrelated routes");
        for (const auto& error:full.log)
            Require(error.find("ERROR")!=std::string::npos && error.find("ModID=")!=std::string::npos &&
                    error.find("category=UniqueType name=")!=std::string::npos,"missing error detail");
        for (const auto& route:full.routes)
            Require(route.incoming && route.saved_ordinal!=38 && route.saved_ordinal!=82 &&
                    route.saved_ordinal==route.process_ordinal && route.saved_id==route.saved_ordinal+29,
                    "overflow shifted a surviving key");
        for (auto& row:prior)
            row.definition={"old","UniqueType","Absent"+std::to_string(row.ordinal)};
        Require(saved::Encode(prior,reserved,full.input)==saved::Status::Ok,"disjoint input");
        full.log.clear();
        full.Exchange(selected,2,NMB_ENUM_STAGE);
        full.Exchange(selected,2,NMB_ENUM_CONFIRM);
        Require(full.input==full.output && full.routes.empty() && full.log.size()==178,
                "disjoint archives must retain all saved definitions without routes");
    }

    // Restart with no content mods. All incoming routes must come from the
    // save, even when the previous world filled the entire physical suffix.
    Host empty;
    SourceRegistration receiver(Host::Log);
    WorldDirectory restored(receiver);
    empty.Send(receiver);
    Require(empty.calls==1 && !empty.last && empty.table.size()==38,"empty startup");
    empty.input=first.output;
    empty.Exchange(restored,1,NMB_ENUM_STAGE);
    Require(empty.calls==2 && empty.last==89 && empty.output.empty() && empty.table.size()==127,
            "restore full suffix");
    empty.Exchange(restored,1,NMB_ENUM_CONFIRM);
    Require(empty.output==first.output && empty.routes.size()==89,"directory changed without owners");
    for (unsigned i=0;i<89;++i) {
        const auto& out=first.routes[i];
        const auto& in=empty.routes[i];
        Require(out.saved_id==67+i && out.saved_ordinal==38+i && out.process_ordinal==38+i && !out.incoming &&
                in.saved_id==out.saved_id && in.saved_ordinal==out.saved_ordinal &&
                in.process_ordinal==out.process_ordinal && in.incoming==1 &&
                empty.table[38+i].id==67+i && !std::strcmp(first.table[38+i].name,empty.table[38+i].name),
                "full restore route mismatch");
    }
    empty.output.clear();
    empty.Exchange(restored,1,NMB_ENUM_CONFIRM);
    Require(empty.output.empty(),"replayed confirmation");

    // Two worlds can use the same ID for different names. Reproduce the
    // 155/68 collision at the new limit without depending on private game saves.
    files.Write(files.a,R"(<Enums><UniqueType Name="Terminal"/></Enums>)");
    files.Write(files.b,R"(<Enums><UniqueType Name="AnotherFamily"/></Enums>)");
    Host small;
    SourceRegistration shortSources(Host::Log);
    WorldDirectory shortDirectory(shortSources);
    small.mods={files.a,files.b};
    small.Send(shortSources);
    small.Exchange(shortDirectory,1,NMB_ENUM_STAGE);
    small.Exchange(shortDirectory,1,NMB_ENUM_CONFIRM);
    Require(small.routes.size()==2 && small.routes[1].saved_id==68 &&
            !std::strcmp(small.table[39].name,"Terminal"),"short world fixture");
    for (bool active:{false,true}) for (bool shortFirst:{false,true}) {
        Host game;
        SourceRegistration current(Host::Log);
        WorldDirectory worlds(current);
        if (active) game.mods={files.a};
        game.Send(current);
        const unsigned terminal=active?38:shortFirst?39:126;
        for (unsigned generation=1;generation<=3;++generation) {
            const bool two=generation==2?!shortFirst:shortFirst;
            game.input=two?small.output:first.output;
            game.output.clear();
            game.routes.clear();
            game.Exchange(worlds,generation,NMB_ENUM_STAGE);
            game.Exchange(worlds,generation,NMB_ENUM_CONFIRM);
            Require(game.output==game.input && game.routes.size()==(two?2u:89u) &&
                    game.table.size()==(generation==1 && two?40u:127u),"world directory leaked");
            const auto& original=two?small:first;
            for (size_t i=0;i<game.routes.size();++i) {
                const auto& route=game.routes[i];
                Require(route.incoming==1 && route.saved_id==67+i && route.saved_ordinal==38+i &&
                        route.process_ordinal<game.table.size() &&
                        !std::strcmp(game.table[route.process_ordinal].name,original.table[38+i].name),
                        "world selected a different process name");
            }
            Require(game.routes.back().process_ordinal==terminal &&
                    game.routes.back().saved_id==(two?68:155),"unstable terminal key");
        }
        // A fresh world receives only active families. An empty successful
        // freeze must be distinguishable from a missing provider callback.
        game.input.clear();
        const auto before=game.freezes;
        game.Exchange(worlds,4,NMB_ENUM_STAGE);
        game.Exchange(worlds,4,NMB_ENUM_CONFIRM);
        Require(game.freezes==before+1,"missing fresh world confirmation");
        if (active) {
            std::array<const char*,saved::FirstOrdinal> reserved{};
            for (size_t i=0;i<reserved.size();++i) reserved[i]=game.table[i].name;
            saved::Directory rows,areas,items;
            std::vector<saved::SavedMenu> menus;
            Require(saved::DecodeWorld(game.output,reserved,rows,areas,menus,&items)==saved::Status::Ok &&
                    areas.empty() && items.empty() && menus.empty() && rows.size()==1 &&
                    rows.front().definition.name=="Terminal" && rows.front().definition.modId==files.a.modId &&
                    rows.front().ordinal==38 && rows.front().id==67 &&
                    game.routes.size()==1 && !game.routes[0].incoming &&
                    game.routes[0].process_ordinal==terminal && game.routes[0].saved_id==67,
                    "fresh world inherited a dormant registration");
        } else Require(game.output.empty() && game.routes.empty(),"empty world retained registrations");
    }
}
}

int main() try {
    Fixture files;
    files.Write(files.a,R"(<Enums><UniqueType Name="North"/></Enums>)");
    ColdConflict(files.a);
    CarryRegion(files.a);
    WheelEvents(files.a);
    MenuEvents(files.a);
    CombinedRollback(files,false);
    CombinedRollback(files,true);
    AllocationRestart(files);
    SocketSources(files,false);
    SocketSources(files,true);
    SocketSources(files,false,true);
    SocketSources(files,true,true);
    LegacyMenuBudget(files);
    SocketBudget(files,true);
    SocketBudget(files,false);
    ExclusiveSources(files);
    RadiusSources(files);
    FreeAreaSources(files);
    FullRegionRestart(files);
    RegionSources(files);
    Worlds(files);
    FullArchive(files);
    {
        Host demo;
        SourceRegistration claims(Host::Log);
        files.Write(files.a,R"(<Enums><UniqueType Name="Mod22"/><UniqueType Name="Mod20"/><UniqueType Name="Mod21"/></Enums>)");
        demo.mods={files.a};
        demo.Send(claims);
        Require(demo.calls==1 && demo.last==2 && demo.log.size()==1 && demo.table.size()==40 &&
                !strcmp(demo.table[38].name,"Mod21") && demo.table[38].id==67 &&
                !strcmp(demo.table[39].name,"Mod22") && demo.table[39].id==68,
                "only Mod20 is reserved among these three names");
    }
    Host host;
    SourceRegistration receiver(Host::Log);
    files.Write(files.a, R"(<Enums><UniqueType Name="Zulu"/><UniqueType Name="Mod20"/></Enums>)");
    files.Write(files.b, R"(<Enums><UniqueType Name="Apple"/></Enums>)");
    host.mods = {files.a, files.b};
    host.Send(receiver, 127, true);
    Require(!host.calls && !host.log.empty(), "short event");
    host.Send(receiver, 128);
    Require(!host.calls && !host.log.empty(), "out of range limit");
    host.failSource = 1;
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "submitted a partial list");
    host.failSource = -1;
    host.reject = true;
    host.Send(receiver);
    Require(host.calls == 1 && host.last == 2 && receiver.ProposedProcess().empty() &&
        receiver.ProposedActive().empty(), "rejected state leaked");
    host.reject = false;
    host.Send(receiver);
    Require(host.calls == 1 && host.table.size() == 40 && host.log.size() == 1, "initial transaction");
    Require(!strcmp(host.table[38].name, "Apple") && host.table[38].id == 67 &&
            !strcmp(host.table[39].name, "Zulu") && host.table[39].id == 68, "wrong assignment");
    auto first = receiver.ProposedProcess();
    Require(first.size() == 2 && first[0].definition.modId == "beta" && first[0].ordinal == 38 &&
        first[1].definition.modId == "alpha" && first[1].ordinal == 39, "lost owners");
    std::reverse(host.mods.begin(), host.mods.end());
    host.Send(receiver);
    Require(host.calls == 1 && !host.last && receiver.ProposedProcess() == first, "order-dependent reload");

    host.mods.clear();
    host.Send(receiver);
    Require(host.calls == 1 && !host.last && receiver.ProposedActive().empty() &&
        receiver.ProposedProcess() == first, "removed source reused");
    host.mods = {files.a};
    files.Write(files.a, R"(<Enums><UniqueType Name="apple"/><UniqueType Name="zULU"/><UniqueType Name="Aardvark"/></Enums>)");
    host.Send(receiver, 40);
    Require(host.calls == 1 && !host.last && host.log.size() == 2 &&
        receiver.ProposedActive().size() == 1 && receiver.ProposedActive()[0] == first[1].definition,
        "owner, spelling or capacity");
    host.Send(receiver);
    Require(host.calls == 1 && host.last == 1 && host.table[40].id == 69 &&
        !strcmp(host.table[40].name, "Aardvark") && receiver.ProposedActive().size() == 2, "append");
    auto process = receiver.ProposedProcess();
    host.mods.clear();
    host.table[38].id = 82;
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed dynamic ID");
    host.table[38].id = 67;
    host.table[39].name[0] = 'Y';
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed dynamic name");
    host.table[39].name[0] = 'Z';
    std::swap(host.table[1], host.table[2]);
    host.Send(receiver);
    Require(!host.calls && !host.log.empty(), "changed base order");
    std::swap(host.table[1], host.table[2]);
    host.table.pop_back();
    host.Send(receiver);
    Require(!host.calls && !host.log.empty() && receiver.ProposedProcess() == process &&
        receiver.ProposedActive().size() == 2, "shortened host prefix");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "%s\n", e.what());
    return 1;
}
