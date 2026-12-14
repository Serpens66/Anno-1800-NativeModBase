// Same private image and services as the persistence fixture. No selection
// callbacks or archive extensions are installed in this process.
#include "../slot_trace.h"
namespace tr = nmb::trace;
namespace {
bool InstallTrace(const nmb_test::OfflineImage& image, bool steam, const wchar_t* directory) {
    const std::span<unsigned char> bytes{image.base,image.size};
    CHECK(!tr::verified(bytes.first(16),steam) && !tr::verified(bytes,!steam));
    CHECK(tr::verified(bytes,steam));
    if (failed) {
        for (auto& site : tr::sites)
            if (!tr::match(bytes,steam ? site.s : site.u,site.bytes)) std::printf("site %s\n",site.name);
        for (auto& g : tr::guards)
            if (!tr::match(bytes,steam ? g.s : g.u,steam && g.alt ? g.alt : g.bytes))
                std::printf("guard %zx\n",steam ? g.s : g.u);
        return false;
    }
    for (auto& site : tr::sites) {
        auto* entry = image.base + (steam ? site.s : site.u);
        DWORD old{}, unused{};
        if (!VirtualProtect(entry,1,PAGE_READWRITE,&old)) return false;
        *entry ^= 1;
        CHECK(!tr::verified(bytes,steam));
        *entry ^= 1;
        if (!VirtualProtect(entry,1,old,&unused)) return false;
    }
    nmb::HookRegistry registry;
    if (!tr::prepare(bytes,steam,registry) || registry.hooks().size()!=12 || MH_Initialize()!=MH_OK ||
        !registry.create_all([](const nmb::HookSpec& spec) {
            return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK && tr::trampoline(spec);
        }) || !tr::verified(bytes,steam)) return false;
    const auto& profile = nmb::Profiles[steam];
    if (!tr::openLog(directory,profile.id,profile.hash,false)) return false;
    for (const auto& spec : registry.hooks())
        if (MH_QueueEnableHook(spec.target)!=MH_OK) return false;
    if (MH_ApplyQueued()!=MH_OK) return false;
    for (const auto& spec : registry.hooks()) {
        nmb::HookPatch patch{spec};
        nmb::PatchBytes live{};
        CHECK(NmbMinHookGetPatch(spec.target,&patch.address,patch.expected.data(),
            patch.expected.size(),&patch.size));
        CHECK(patch.address==spec.target && patch.size==5);
        CHECK(nmb::read_patch(patch,live)==nmb::PatchIntegrity::matching);
    }
    return !failed;
}

bool PlainRead(void* job, void* node, void** retained) {
    using namespace ore_test;
    CHECK(job==loader.data() && node==entry.data() && MatchesFront());
    CHECK(retained[0]==blob.data() && retained[1]==control.data());
    auto* task = Get<ReadJob*>(retained[0],0);
    if (task) {
        CHECK(Guard(task->codec,task->manager,task->reader,task->mode));
        task->rows = Choices{};
        readManager = task->manager;
    }
    Put(control.data(),8,Get<uint32_t>(control.data(),8)-1);
    return task && !failed;
}

// The enclosing save scheduler is simulated. The actual component runs
// on a second thread and only the holder value connects it to the request.
ore_test::ReadJob* writing{};
unsigned writers{}, producers{}, workers{};
void FixtureWorker(void*) {
    ++workers;
    CHECK(Guard(writing->codec,writing->manager,writing->reader,writing->mode));
}
void FixtureProducer(void* holder) {
    ++producers;
    struct Payload { void* holder; uint32_t guid; } payload{holder,ore_test::descriptorId};
    std::thread thread([&]{tr::SaveWorker(&payload);});
    thread.join();
}
uint8_t FixtureWriter(void* owner, void*) {
    ++writers;
    CHECK(GetLastError()==77);
    if (owner) tr::Produce(owner);
    SetLastError(99);
    return owner!=nullptr;
}
void SimulateSave(ore_test::ReadJob& task) {
    const auto writer=tr::writer;
    const auto producer=tr::producer, worker=tr::worker;
    tr::writer=FixtureWriter;
    tr::producer=FixtureProducer;
    tr::worker=FixtureWorker;
    writing=&task;
    void* pair[]{&task,&writing};
    SetLastError(77);
    CHECK(tr::Write(nullptr,pair)==0 && GetLastError()==99);
    SetLastError(77);
    CHECK(tr::Write(&task,pair)==1 && GetLastError()==99);
    CHECK(writers==2 && producers==1 && workers==1 && !tr::parent);
    writing=nullptr;
    tr::writer=writer;
    tr::producer=producer;
    tr::worker=worker;
}
void TraceRun(const nmb_test::OfflineImage& image, bool steam, const wchar_t* directory) {
    const ScratchArena arena;
    CHECK(scratchHeap!=nullptr);
    if (failed) return;
    RedirectHeap(image,steam);
    if (failed) return;
    using namespace ore_test;
    using Component = void(*)(void*, void*, void*);
    using Lookup = uint32_t(*)(void*, const std::string*);
    const auto init = reinterpret_cast<MapInit>(image.base + 0x0d2d80);
    const auto release = reinterpret_cast<MapFree>(image.base + 0x073ac0);
    const auto allocate = reinterpret_cast<Close>(image.base + (steam ? 0x26ffe0 : 0x26ccf0));
    const auto initStream = reinterpret_cast<MapInit>(image.base + 0x0982f0);
    const auto finish = reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto freeStream = reinterpret_cast<Close>(image.base + 0x098580);
    const auto begin = reinterpret_cast<void(*)(void*, const char*)>(image.base + 0x098f20);
    const auto end = reinterpret_cast<Close>(image.base + 0x098ec0);
    const auto parse = reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(image.base + 0x099120);
    const auto open = reinterpret_cast<Open>(image.base + 0x09c350);
    const auto pop = reinterpret_cast<Close>(image.base + 0x09c440);
    const auto lookup = reinterpret_cast<Lookup>(image.base + 0x0b1f40);
    const auto codec = reinterpret_cast<Component>(image.base + (steam ? 0x26ab60 : 0x267870));

    alignas(16) std::array<unsigned char, 0x60> object{};
    Put(object.data(), 0x28, oid);
    Put(object.data(), 0x38, variation);
    Put(object.data(), 0xe, uint16_t{4});
    Put(object.data(), 8, uint32_t{614});
    CHECK(SetupSetterEnvironment(image,steam,object.data()));
    CHECK(PrepareAllocator(image,steam));
    if (failed) return;
    CHECK(InstallTrace(image,steam,directory));
    if (failed) return;
    changeEntry = reinterpret_cast<capture::Change>(image.base + (steam ? 0xc19cb0 : 0xc16310));
    Manager source, loaded;
    source.init(init);
    loaded.init(init);
    Put(object.data(),0x18,asset.data());
    Visitor initial{{}, {}, source.data.data(), object.data()};
    initial.key.oid=oid;
    visitor=&initial;
    CHECK(Guard(changeEntry,object.data(),614u,variation,uint8_t{0}));
    CHECK(!tr::reserved.load());
    tr::Probe{}.emit("active",{12});
    nmb::deliveryEnabled.store(true);
    CHECK(!tr::enabled());
    tr::epoch.store(1); // Fixture only, no game setup is loaded.
    CHECK(Guard(allocate,source.data.data()));
    if (failed) return;
    CheckAllocation(source);
    CHECK(events==1 && Get<uint32_t>(object.data(),8)==original);
    missing=latest;
    CHECK(Guard(changeEntry,object.data(),latest,variation,uint8_t{0}));
    CHECK(events==1 && Get<uint32_t>(object.data(),8)==original);
    missing=0;
    // A non-research caller is sufficient. No command or permit is present.
    CHECK(Guard(changeEntry, object.data(), modOre, variation, uint8_t{0}));
    CHECK(Get<uint32_t>(object.data(), 8) == modOre && events == 2);
    beforeStore = true;
    CHECK(Guard(changeEntry, object.data(), original, variation, uint8_t{0}));
    CHECK(!beforeStore && events == 4 && Get<uint32_t>(object.data(), 8) == original);
    beforePack = true;
    CHECK(Guard(changeEntry, object.data(), modOre, variation, uint8_t{0}));
    CHECK(!beforePack && events == 6 && Get<uint32_t>(object.data(), 8) == latest);
    CHECK(Guard(changeEntry,object.data(),modOre,variation,uint8_t{0}));
    CHECK(events==7 && Get<uint32_t>(object.data(),8)==modOre);
    alignas(16) std::array<unsigned char, 0xd8> writer{}, reader{}, context{};
    initStream(writer.data());
    initStream(reader.data());
    Put(writer.data(), 0x40, uint8_t{0});
    Put(writer.data(), 0x42, uint8_t{1});
    Put(writer.data(), 0x78, 1u);
    const std::string group = "CSlotManager", ledger = "ReplacedDLCSlots", field = FieldName;
    begin(writer.data(), group.c_str());
    const auto start = Get<uint32_t>(writer.data(), 0x70);
    Put(context.data(), 0x10, 11u);
    ReadJob save{codec,source.data.data(),writer.data(),context.data(),{},{}};
    SimulateSave(save);
    if (failed) return;
    CHECK(lookup(Get<void*>(writer.data(),0x50), &field)==UINT32_MAX);
    const auto* stream = Get<Vector*>(writer.data(), 0x58);
    const auto count = Get<uint32_t>(writer.data(), 0x70);
    const auto ledgerId = lookup(Get<void*>(writer.data(), 0x48), &ledger);
    auto emitted = FindLedger({stream->begin + start, count - start}, ledgerId, false);
    const OreBySlot expected{{oid, original}};
    CHECK(emitted && *emitted == expected);
    if (!emitted) return;
    end(writer.data());
    finish(writer.data());
    const uint32_t length = Get<uint32_t>(writer.data(), 0x70);
    CHECK(parse(reader.data(), stream->begin, length));
    if (failed) return;
    auto* groups = Get<void*>(reader.data(), 0x48);
    const auto groupId = lookup(groups, &group);
    CHECK(open(reader.data(), static_cast<uint16_t>(groupId)));
    if (failed) return;
    Put(context.data(), 0x10, 7u);
    PendingLoad handoff(restoredEntry);
    ReadJob task{codec, loaded.data.data(), reader.data(), context.data(), {stream->begin, length}, {}};
    ReadOnWorker(image,steam,task,handoff,PlainRead);
    if (failed) return;
    CHECK(task.rows==Choices{});
    pop(reader.data());
    freeStream(reader.data());
    freeStream(writer.data());
    CheckAllocation(loaded);
    source.release(release);
    if (!failed) WorldHandoff(image,steam,loaded,handoff,true);
    loaded.release(release);
    CHECK(allocCount==freeCount);
}
void InspectRows() {
    unsigned changes{}, stores{}, replay{}, codecs{}, drivers{}, nested{};
    const auto count=tr::reserved.load();
    CHECK(count && count<tr::capacity && !tr::parent && !tr::watching);
    for (size_t i=0;i<count;++i) {
        const auto& row=tr::cells[i].row;
        CHECK(tr::cells[i].ready.load() && !row.errors && row.parent<=i);
        if (failed) return;
        const std::string_view event=row.event;
        if (event=="change") ++changes;
        if (event=="codec") ++codecs;
        if (event=="driver") ++drivers;
        if (event!="store") continue;
        ++stores;
        CHECK(row.parent);
        if (!row.parent) return;
        const auto& setter=tr::cells[row.parent-1].row;
        CHECK(std::string_view(setter.event)=="change" && setter.values.b==ore_test::oid);
        if (tr::is(setter.caller,0x26d6c1,0x2709b1)) ++replay;
        if (setter.parent && std::string_view(tr::cells[setter.parent-1].row.event)=="change") ++nested;
    }
    std::printf("changes %u stores %u replay %u codecs %u drivers %u nested %u\n",
        changes,stores,replay,codecs,drivers,nested);
    CHECK(changes==11 && stores==10 && replay==2 && codecs==2 && drivers==3 && nested==2);
    CHECK(tr::drain() && tr::drained==count && CloseHandle(tr::output));
    tr::output=INVALID_HANDLE_VALUE;
    tr::Probe invalid;
    CHECK(!invalid.get<uint32_t>(UINTPTR_MAX,8) && invalid.errors==1);
    auto* owner=ore_test::setup.data();
    tr::promote=+[](void*) {};
    Put(owner,0x70,uint64_t{0x100000001});
    Put(owner,0x48,uint64_t{1});
    const auto caller=tr::steam ? 0x34ff5a : 0x34cc6a;
    tr::ObservePromotion(owner,caller);
    CHECK(!tr::enabled());
    Put(owner,0x48,uint64_t{0x100000001});
    tr::ObservePromotion(owner,0);
    CHECK(!tr::enabled());
    tr::ObservePromotion(owner,caller);
    CHECK(tr::enabled());
    owner[0x63]=1;
    tr::Promote(owner);
    CHECK(tr::excluded && !tr::enabled());
    nmb::deliveryEnabled.store(false);
    const auto start=tr::reserved.load();
    std::thread emitters[4];
    for (auto& t:emitters) t=std::thread([] {
        for (size_t i=0;i<tr::capacity/4;++i) tr::Probe{}.emit("stress");
    });
    for (auto& t:emitters) t.join();
    CHECK(tr::dropped.load()==start && tr::reserved.load()==tr::capacity+start);
    for (size_t i=start;i<tr::capacity;++i)
        if (!tr::cells[i].ready.load() || std::strcmp(tr::cells[i].row.event,"stress")) {
            CHECK(false);
            break;
        }
}
}
int wmain(int argc,wchar_t**argv) {
    if (argc==3 && !std::wcscmp(argv[1],L"--pump")) {
        const auto& profile=nmb::Profiles[0];
        if (!tr::openLog(argv[2],profile.id,profile.hash,true)) return 2;
        tr::Probe{}.emit("active",{12});
        for (int i=0;i<150 && !tr::reported.load() && !tr::failed;++i) Sleep(100);
        return tr::reported.load()==1 ? 0 : 1;
    }
    if (argc==3 && !std::wcscmp(argv[1],L"--reject-host")) {
        const auto module=LoadLibraryW(argv[2]);
        if (!module) return 2;
        uint32_t (*check)() noexcept{};
        using Initialize=void(*)();
        Initialize initialize{};
        const auto initProc=GetProcAddress(module,"InitializeASI");
        const auto checkProc=GetProcAddress(module,"NativeModBaseCheckHooksV1");
        if (!initProc || !checkProc) return 2;
        std::memcpy(&initialize,&initProc,sizeof initialize);
        std::memcpy(&check,&checkProc,sizeof check);
        initialize();
        initialize();
        return check()==UINT32_MAX ? 0 : 1;
    }
    if (argc!=4) return 2;
    const bool steam=std::wcscmp(argv[2],L"steam")==0;
    if (!steam && std::wcscmp(argv[2],L"ubisoft")) return 2;
    nmb_test::OfflineImage image;
    if (!image.Load(argv[1],nmb::Profiles[steam].hash,true)) return 2;
    TraceRun(image,steam,argv[3]);
    if (!failed) InspectRows();
    std::printf("DLC trace fixture (%s): %d passed, %d failed, fault %x\n",
        steam?"steam":"ubisoft",checks-failed,failed,fault);
    return failed?1:0;
}
