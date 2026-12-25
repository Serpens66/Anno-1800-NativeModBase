#include "offline_image.h"
#include "../profiles.h"
#include "../enum_archive_live.h"
#include "../enum_archive_session.h"
#include "../enum_archive_session_writer.h"
#include "../region_pins.h"
#include "../region_active_archive.h"
#include <cstdio>
#include <thread>

#define VERIFY(x) do { if (!(x)) { std::printf("failure line %d\n",__LINE__); return __LINE__; } } while(false)

namespace es=nmb::enum_sources;
namespace {
unsigned logs{},mode{},calls{};
bool failed{};
std::string lastLog;
void __cdecl report(const char* line) { ++logs; lastLog=line; }
uint64_t receive(const char* id,const void* bytes,uint32_t size) noexcept {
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
        strcmp(owner,"MyMod") || api.registered!=40 || api.limit!=127 ||
        !api.entry(39,&row) || strcmp(row.name,"Mod22") || row.id!=66 ||
        api.entry(40,&row)) failed=true;
    NmbEnumAddition tail{"Verified",67};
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
    if (api.generation!=44 || api.source_sequence!=501 || api.registered!=41 || api.bytes) return 0;
    if (api.phase==NMB_ENUM_STAGE) {
        if (fault==1) return 0;
        if (!api.copy_record(nullptr,0) || !api.extend(nullptr,0)) return 0;
        if (fault==2) api.copy_record(nullptr,0);
        return 502;
    }
    if (api.phase!=NMB_ENUM_CONFIRM || fault==3) return 0;
    NmbEnumRoute route{67,40,40,0};
    if (fault==4) route.incoming=1;
    if (fault==5) route.process_ordinal=41;
    if (fault==6) route.saved_id=66;
    if (fault==7) route.saved_ordinal=41;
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
es::Pass* interruptRestore{};
unsigned restores{},restoreFault{};
uint64_t restoreEvent(const char* id,const void* bytes,uint32_t size) noexcept {
    ++restores;
    if (strcmp(id,NMB_CAP_ENUM_SOURCES) || size!=sizeof(NmbEnumSources)) return 0;
    const auto& api=*static_cast<const NmbEnumSources*>(bytes);
    NmbEnumAddition row{};
    if (api.sources || api.registered!=40 || !api.entry(39,&row) || strcmp(row.name,"Mod22")) return 0;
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
        VERIFY(plan.count==40 && !failed && !es::running.test() && !es::current);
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
                result.regions->active.outgoing(8)==121 && result.regions->active.outgoing(9)==120);
        }
        ea::current=nullptr;
        VERIFY(pass.invalid==(scenario<8));
    }
    return 0;
}
int archiveTest(es::Plan& plan,uintptr_t live) {
    VERIFY(projectionTest()==0);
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
    VERIFY(world && world->receipt==501 && world->outgoing(40)==67 && world->incoming(67)==UINT16_MAX);
    sd::Records records;
    VERIFY(sd::Decode(world->envelope,records) && records.size()==1 && records.contains("test.owner"));
    std::vector<uint8_t> data;
    records.at("test.owner").version=2;
    VERIFY(sd::Encode(records,data) && !create({sd::FieldStatus::Present,0,0,data}));
    auto opaque=ea::preserveField({sd::FieldStatus::Present,0,0,data},44,501);
    VERIFY(opaque && opaque->opaque && opaque->envelope==data && opaque->incoming(67)==UINT16_MAX &&
        opaque->outgoing(40)==UINT16_MAX && !ea::preserveField(missing,44,501) &&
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
    if (strcmp(id,NMB_CAP_ENUM_ARCHIVE) || size!=sizeof(NmbEnumPin)) return 0;
    const auto& pin=*static_cast<const NmbEnumPin*>(bytes);
    const auto& api=pin.header;
    if (api.phase!=NMB_ENUM_PIN || api.generation!=8 || api.source_sequence!=9 ||
        api.entry || api.extend || !api.copy_record || !api.freeze ||
        api.bytes!=1 || api.registered || api.record_version!=1 ||
        pin.index!=1 || pin.peer!=15 || strcmp(pin.name,"West") || strcmp(pin.owner,"mod") ||
        pin.left!=1 || pin.building!=962 || pin.production_chain!=1) return 0;
    borrowed=api;
    ++pinCalls;
    uint8_t value=42;
    if (pinFault==1) api.freeze(&value,1,nullptr,0);
    if (!api.copy_record(&value,1) || value!=41) return 0;
    if (pinFault==2) api.copy_record(&value,1);
    if (pinFault==3) return 1;
    if (pinFault==4) {
        NmbEnumRoute route{67,40,40,1};
        api.freeze(&value,1,&route,1);
    }
    value=42;
    if (!api.freeze(&value,1,nullptr,0)) return 0;
    if (pinFault==5) api.freeze(&value,1,nullptr,0);
    if (pinFault==6) return 0;
    return 1;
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
    auto old=std::make_shared<ea::World>(outer);
    directory->recordOwner="test.owner";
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
    es::pass.complete(token,9);
    VERIFY(live::stageWorld(old) && !live::stageWorld(old));
    VERIFY(!live::currentArchive().snapshot);
    live::active=std::move(live::candidate);
    VERIFY(live::stillActive(world.key,directory,9));
    VERIFY(!live::stillActive(other,directory,9) && !live::stillActive(world.key,directory,10));
    VERIFY(!live::beginWorld(8) && !live::beginWorld(7));
    VERIFY(live::stillActive(world.key,directory,9));
    const auto original=live::currentArchive();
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
    const auto revised=live::currentArchive();
    VERIFY(won && caller.snapshot==revised.snapshot && revised.snapshot && revised.snapshot->id==9 && revised.directory==original.directory);
    sd::Records decoded;
    VERIFY(sd::Decode(original.snapshot->bytes,decoded) && decoded==records);
    records.at("test.owner").bytes[0]=42;
    VERIFY(sd::Decode(revised.snapshot->bytes,decoded) && decoded==records);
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
    VERIFY(live::stageWorld(next) && next->beginNotification(next->key,9));
    VERIFY(!live::stillActive(next->key,replacement,9));
    VERIFY(next->publish(next->key,9));
    live::active=std::move(live::candidate);
    VERIFY(!live::stillActive(world.key,directory,9));
    VERIFY(!live::stillActive(next->key,directory,9));
    VERIFY(live::stillActive(next->key,replacement,9) && !live::stageWorld(next));
    VERIFY(routes.apply(live::currentArchive(),assets[1],click,pinDispatch)==Result::Rejected);
    VERIFY(live::beginWorld(10) && !live::active);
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
#include "region_pools.inl"
#include "region_xml.inl"
int wmain(int argc,wchar_t** argv) {
    VERIFY(queueTest()==0);
    const bool withCalls=argc==4 && !wcscmp(argv[3],L"index_calls");
    const bool guarded=withCalls || (argc==4 && !wcscmp(argv[3],L"index_guarded"));
    const bool index=argc==4 && (guarded || !wcscmp(argv[3],L"index") || !wcscmp(argv[3],L"index_original"));
    if(!index && argc!=3 && (argc!=4 || (wcscmp(argv[3],L"pools") && wcscmp(argv[3],L"bounds") && wcscmp(argv[3],L"xml")))) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    if(!steam && wcscmp(argv[2],L"ubisoft")) return 1;
    nmb_test::OfflineImage file;
    VERIFY(file.Load(argv[1],nmb::Profiles[steam].hash,true));
    if(index) return region_xml_test::index(file,steam,guarded || !wcscmp(argv[3],L"index"),guarded,withCalls);
    if(argc==4 && !wcscmp(argv[3],L"xml")) return region_xml_test::run(file,steam);
    if(argc==4) return pool_test::run(file,steam,!wcscmp(argv[3],L"bounds"));
    auto b=file.base;
    VERIFY(!es::prepare(nullptr,!steam,b) && es::prepare(nullptr,steam,b));
    VERIFY(MH_Initialize()==MH_OK);
    nmb::HookRegistry registry;
    for(const auto& site:es::hooks(nullptr)) {
        VERIFY(registry.require(site));
        VERIFY(MH_CreateHook(site.target,site.detour,site.original)==MH_OK);
    }
    VERIFY(registry.hooks().size()==2);
    VERIFY(!ea::live::prepare(nullptr,!steam,b) && ea::live::prepare(nullptr,steam,b));
    for (const auto& site:ea::live::hooks(nullptr)) {
        VERIFY(registry.require(site));
        VERIFY(MH_CreateHook(site.target,site.detour,site.original)==MH_OK);
        const auto* code=static_cast<const unsigned char*>(*site.original);
        VERIFY(code && !memcmp(code,site.target,5) && code[5]==0xff && code[6]==0x25 &&
            ea::read<void*>(code,11)==static_cast<unsigned char*>(site.target)+5);
    }
    VERIFY(registry.hooks().size()==14 && ea::live::verified(b,steam));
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
    f.sub=L"..\\bad"; f.copy();
    VERIFY(!es::capture(f.object,result,report));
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
    p.complete(token,502);
    VERIFY(p.published()==501);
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
    VERIFY(plan.build() && NmbStartupEdit(plan.apply,&plan)==MH_OK);
    es::logLine=report; es::dispatch=receive;
    uintptr_t live=reinterpret_cast<uintptr_t>(&f);
    DWORD old{},ignored{};
    if(!VirtualProtect(b+plan.l.registry,sizeof live,PAGE_READWRITE,&old)) return 101;
    memcpy(b+plan.l.registry,&live,sizeof live);
    if(!VirtualProtect(b+plan.l.registry,sizeof live,old,&ignored)) return 102;
    VERIFY(restoreTest(plan,live)==0);
    es::publish(selection,plan,0);
    VERIFY(!calls && plan.count==40);
    // Do not dereference an altered live name pointer in an SDK callback.
    auto cell=&plan.table->text[1];
    const auto originalName=*cell;
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=nullptr;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    es::publish(selection,plan,live);
    VERIFY(!calls && plan.count==40);
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READWRITE,&old));
    *cell=originalName;
    VERIFY(VirtualProtect(cell,sizeof *cell,old,&ignored));
    nmb::region::RegionTable trial;
    for (mode=3;mode<=5;++mode) {
        VERIFY(!es::publish(selection,plan,live,&trial));
        VERIFY(!failed && !trial.count && plan.count==40);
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
    mode=1; VERIFY(!es::publish(selection,plan,live));
    VERIFY(!failed && plan.count==40);
    mode=2; VERIFY(!es::publish(selection,plan,live));
    VERIFY(!failed && plan.count==40);
    mode=0; VERIFY(es::publish(selection,plan,live)==501);
    VERIFY(!failed && calls==3 && plan.count==41 && !es::current && !es::submit(nullptr,0));
    VERIFY(nmb::module_parent::typeCount.load()==41 && !strcmp(plan.table->text[40],"Verified"));
    VERIFY(archiveTest(plan,live)==0);
    VERIFY(MH_Uninitialize()==MH_OK);
    return 0;
}
