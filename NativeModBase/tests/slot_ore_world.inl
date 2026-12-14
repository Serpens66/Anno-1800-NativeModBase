// End-to-end private component lifetime. Only the admission epoch, map,
// asset service and TLS contexts are supplied by the harness.
void WorldRoundTrip(const nmb_test::OfflineImage& image, bool steam, MapInit init, MapFree release) {
    namespace provider = nmb::slot_ore::world;
    const auto allocate = reinterpret_cast<Close>(image.base + (steam ? 0x26ffe0 : 0x26ccf0));
    const auto tls = *reinterpret_cast<unsigned char**>(__readgsqword(0x58));
    const auto saved = Get<void*>(tls,0x1580);
    Manager source, target;
    source.init(init);
    target.init(init);
    Put(source.data.data(),0,provider::managerTable);
    Put(target.data.data(),0,provider::managerTable);
    Registry first(image,steam,init,release), other(image,steam,init,release);
    alignas(16) std::array<unsigned char,0x60> object{};
    Put(object.data(),0,objectMethods.data());
    Put(object.data(),8,614u);
    Put(object.data(),0xe,uint16_t{4});
    Put(object.data(),0x18,asset.data());
    Put(object.data(),0x28,oid);
    Put(object.data(),0x38,variation);
    Visitor state{{},{},source.data.data(),object.data()};
    state.key.oid = oid;
    visitor = &state;
    SelectArea(&first);
    Put(tls,0x1580,source.data.data());
    first.bind(first.storage.data(),object.data());
    Put(entitlement.data(),0xe8,enabled+1);
    capture::resolve = provider::select;
    archive::snapshot = provider::snapshot;
    archive::restore = provider::restore;
    testEpoch = 5;
    CHECK(Guard(allocate,state.manager));
    CHECK(Get<uint32_t>(object.data(),8)==original);
    CHECK(Guard(changeEntry,state.object,modOre,variation,uint8_t{}));
    const Choices expected{{oid,{original,modOre}}};
    CHECK(provider::snapshot(state.manager)==expected);
    testEpoch = 0;
    CHECK(!provider::snapshot(state.manager));
    provider::departing = +[](uint64_t id) noexcept { return id==5; };
    testEpoch = 6;
    CHECK(!provider::lookup(state.manager,true));
    CHECK(provider::snapshot(state.manager)==expected);
    Put(tls,0x1580,target.data.data());
    CHECK(!provider::snapshot(state.manager));
    Put(tls,0x1580,source.data.data());
    provider::departing = nullptr;
    CHECK(!provider::snapshot(state.manager));
    testEpoch = 5;
    namespace store = nmb::session_data;
    store::enable();
    const std::string a = "fixture.alpha", b = "fixture.beta";
    uint32_t version{}, size{};
    uint8_t value = 77;
    CHECK(store::put(1,&value,1)==NMB_SESSION_UNAVAILABLE);
    const std::vector<NmbCapability> caps{
        {sizeof(NmbCapability),NMB_CAP_ACTIVE,NMB_CAP_SESSION_DATA,1,0,0,0,"fixture"},
        {sizeof(NmbCapability),NMB_CAP_ACTIVE,"fixture.event",1,0,0,0,"fixture"}};
    nmb::Policies policies(caps);
    uint8_t alpha=13, beta=17;
    const auto writeOnce = +[](const NmbEvent*,void* user) -> uint32_t {
        uint32_t v{},n{};
        CHECK(nmb::session_data::get(&v,nullptr,0,&n)==NMB_SESSION_MISSING);
        CHECK(nmb::session_data::put(1,user,1)==NMB_SESSION_OK);
        return NMB_VOTE_NONE;
    };
    for (const auto* id : {&b,&a}) {
        CHECK(policies.begin(id->c_str()));
        CHECK(policies.subscribe(NMB_CAP_SESSION_DATA,NmbSessionNoVote,nullptr));
        CHECK(policies.subscribe("fixture.event",writeOnce,id==&a ? &alpha : &beta));
        CHECK(policies.finish(true));
    }
    policies.publish();
    CHECK(policies.dispatch({sizeof(NmbEvent),0,"fixture.event",1,nullptr})==0);
    CHECK(!nmb::Policies::currentStore);
    {
        nmb::Policies::StoreScope firstModule(&a);
        CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_OK && value==alpha);
        value=77;
        CHECK(store::put(3,&value,1)==NMB_SESSION_OK);
        CHECK(store::put(4,&value,NMB_SAVE_DATA_MAX_MODULE_BYTES+1)==NMB_SESSION_UNAVAILABLE);
        {
            nmb::Policies::StoreScope nested(&b);
            CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_OK && value==beta);
            value = 42;
            CHECK(store::put(7,&value,1)==NMB_SESSION_OK);
        }
        CHECK(store::get(&version,nullptr,0,&size)==NMB_SESSION_BUFFER_SMALL && version==3 && size==1);
        CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_OK && value==77);
    }
    if (failed) return;
    const auto initStream = reinterpret_cast<MapInit>(image.base + 0x0982f0);
    const auto finish = reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto freeStream = reinterpret_cast<Close>(image.base + 0x098580);
    const auto begin = reinterpret_cast<void(*)(void*, const char*)>(image.base + 0x098f20);
    const auto end = reinterpret_cast<Close>(image.base + 0x098ec0);
    const auto parse = reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(image.base + 0x099120);
    const auto open = reinterpret_cast<Open>(image.base + 0x09c350);
    const auto pop = reinterpret_cast<Close>(image.base + 0x09c440);
    const auto codec = reinterpret_cast<archive::Component>(image.base + (steam ? 0x26ab60 : 0x267870));
    alignas(16) std::array<unsigned char, 0xd8> writer{}, reader{}, context{};
    initStream(writer.data());
    initStream(reader.data());
    Put(writer.data(), 0x40, uint8_t{0});
    Put(writer.data(), 0x42, uint8_t{1});
    Put(writer.data(), 0x78, 1u);
    begin(writer.data(), "GameSessionManager");
    begin(writer.data(), "CSlotManager");
    Put(context.data(), 0x10, 11u);
    CHECK(Guard(codec, source.data.data(), writer.data(), context.data()));
    end(writer.data());
    end(writer.data());
    finish(writer.data());
    const auto* stream = Get<Vector*>(writer.data(), 0x58);
    const auto length = Get<uint32_t>(writer.data(), 0x70);
    std::printf("peer_stream=");
    for (uint32_t i=0; i<length; ++i) std::printf("%02x",stream->begin[i]);
    std::printf("\n");
    CHECK(parse(reader.data(), stream->begin, length));
    if (failed) return;
    auto* groups = Get<void*>(reader.data(), 0x48);
    CHECK(open(reader.data(), static_cast<uint16_t>(archive::dictionary(groups, "GameSessionManager"))));
    CHECK(open(reader.data(), static_cast<uint16_t>(archive::dictionary(groups, "CSlotManager"))));

    // A different local epoch accepts the same bytes via the MP branch.
    namespace admission = nmb::slot_ore::mode;
    auto previousEpoch = provider::epoch;
    std::array<unsigned char,0x200> globals{},mpSetup{},frames{};
    admission::sites = {8,16,0,0,0,0,32,40,48,56,0,0,64,72};
    admission::image = globals.data();
    Put(globals.data(),8,mpSetup.data()+8);
    Put(globals.data(),16,frames.data());
    Put(frames.data(),0x100,globals.data()+53);
    Put(mpSetup.data(),0x70,uint64_t{47});
    mpSetup[0x63]=1;
    admission::promote = +[](void* p) {
        Put(p,0x48,Get<uint64_t>(p,0x70));
        Put(p,0x62,Get<uint8_t>(p,0x63));
        Put(p,0x63,uint8_t{0});
    };
    admission::accept = +[](void*,void*,void*,void*,uintptr_t,void*) -> uint8_t { return 1; };
    const auto frame = reinterpret_cast<uintptr_t>(frames.data());
    admission::onPromotion(mpSetup.data(),globals.data()+37,frame+0x100);
    CHECK(admission::onAccept(frames.data(),nullptr,nullptr,nullptr,0,nullptr,globals.data()+69,frame));
    provider::epoch = admission::active;
    CHECK(provider::epoch() && admission::selected.stamp.multiplayer==1);
    state.manager = target.data.data();
    SelectArea(&other);
    Put(object.data(),8,614u);
    other.bind(other.storage.data(),object.data());
    Put(tls,0x1580,target.data.data());
    Put(context.data(),0x10,7u);
    CHECK(Guard(codec,state.manager,reader.data(),context.data()));
    pop(reader.data());
    pop(reader.data());
    freeStream(reader.data());
    freeStream(writer.data());

    CHECK(!provider::snapshot(state.manager));
    Put(tls,0x1580,target.data.data());
    CHECK(!provider::snapshot(source.data.data()));
    nmb::Policies::StoreScope secondModule(&b);
    CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_UNAVAILABLE);
    CHECK(Guard(allocate,state.manager));
    CHECK(Get<uint32_t>(object.data(),8)==modOre && provider::snapshot(state.manager)==expected);
    CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_OK && value==42 && version==7);
    CHECK(store::put(0,nullptr,0)==NMB_SESSION_OK);
    CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_MISSING);
    {
        nmb::Policies::StoreScope firstModule(&a);
        CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_OK && value==77 && version==3);
        mpSetup[0x62]=0;
        CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_UNAVAILABLE);
        mpSetup[0x62]=1;
    }
    CHECK(Guard(changeEntry,state.object,latest,variation,uint8_t{}));
    Put(entitlement.data(),0xe8,enabled+2);
    CHECK(Guard(allocate,state.manager));
    CHECK(Get<uint32_t>(object.data(),8)==latest);
    CHECK(provider::snapshot(state.manager)==Choices({{oid,{original,latest}}}));
    other.bind(other.storage.data(),object.data());
    CHECK(provider::snapshot(state.manager)==Choices{});
    // Independent second transfer with no changed deposits. Keep the
    // unmodified module and omit the deleted one even on another manager.
    Manager empty, restored;
    empty.init(init);
    restored.init(init);
    Put(empty.data.data(),0,provider::managerTable);
    Put(restored.data.data(),0,provider::managerTable);
    auto live = provider::lookup(state.manager,false);
    CHECK(live->store && live->store->size()==1 && live->store->contains(a));
    static_assert(NMB_SAVE_DATA_MAX_MODULE_BYTES==1048576 && nmb::save_data::MaxEnvelopeBytes==16777216);
    std::vector<uint8_t> block(NMB_SAVE_DATA_MAX_MODULE_BYTES+1);
    uint32_t seed=1234567;
    for (auto& byte : block) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        byte=static_cast<uint8_t>(seed);
    }
    for (unsigned i=0;i<16;++i) {
        const auto id=std::string("fixture.large")+std::to_string(i);
        nmb::Policies::StoreScope module(&id);
        // Compute framing independently of the SDK size function.
        size_t used=8+12+id.size();
        for (const auto& pair : *live->store) used+=12+pair.first.size()+pair.second.bytes.size();
        const uint32_t count=i==15 ? static_cast<uint32_t>(16777216-used) : 1048576;
        CHECK(store::put(9,block.data(),count)==NMB_SESSION_OK);
        CHECK(store::put(10,block.data(),count+1)==NMB_SESSION_UNAVAILABLE);
        CHECK(store::get(&version,nullptr,0,&size)==NMB_SESSION_BUFFER_SMALL && size==count && version==9);
        CHECK(store::put(11,block.data(),count)==NMB_SESSION_OK);
    }
    CHECK(store::put(1,nullptr,0)==NMB_SESSION_UNAVAILABLE);
    const auto retained = live->store;
    CHECK(retained && nmb::save_data::EncodedSize(*retained)==16777216);
    provider::detach(state.manager);
    provider::restore(empty.data.data(),Choices{},retained);
    provider::lookup(empty.data.data(),false)->ready();
    writer = {};
    reader = {};
    initStream(writer.data());
    initStream(reader.data());
    Put(writer.data(),0x40,uint8_t{0});
    Put(writer.data(),0x42,uint8_t{1});
    Put(writer.data(),0x78,1u);
    begin(writer.data(),"GameSessionManager");
    begin(writer.data(),"CSlotManager");
    Put(context.data(),0x10,11u);
    const auto writeStart=std::chrono::steady_clock::now();
    CHECK(Guard(codec,empty.data.data(),writer.data(),context.data()));
    end(writer.data());
    end(writer.data());
    finish(writer.data());
    const auto* plain = Get<Vector*>(writer.data(),0x58);
    const auto readStart=std::chrono::steady_clock::now();
    const auto memberSize=Get<uint32_t>(writer.data(),0x70);
    CHECK(memberSize>16777216);
    CHECK(parse(reader.data(),plain->begin,memberSize));
    if (failed) return;
    groups = Get<void*>(reader.data(),0x48);
    CHECK(open(reader.data(),static_cast<uint16_t>(archive::dictionary(groups,"GameSessionManager"))));
    CHECK(open(reader.data(),static_cast<uint16_t>(archive::dictionary(groups,"CSlotManager"))));
    Put(context.data(),0x10,7u);
    CHECK(Guard(codec,restored.data.data(),reader.data(),context.data()));
    const auto readEnd=std::chrono::steady_clock::now();
    std::printf("session_limit member=%u write_ms=%.2f read_ms=%.2f\n",memberSize,
        std::chrono::duration<double,std::milli>(readStart-writeStart).count(),
        std::chrono::duration<double,std::milli>(readEnd-readStart).count());
    pop(reader.data());
    pop(reader.data());
    freeStream(reader.data());
    freeStream(writer.data());
    auto loadedStore = provider::lookup(restored.data.data(),false);
    CHECK(loadedStore && loadedStore->store==retained);
    if (loadedStore) loadedStore->ready();
    CHECK(store::put(1,&value,1)==NMB_SESSION_UNAVAILABLE);
    provider::detach(empty.data.data());
    CHECK(store::get(&version,&value,1,&size)==NMB_SESSION_MISSING);
    {
        const std::string id="fixture.large0";
        nmb::Policies::StoreScope module(&id);
        std::vector<uint8_t> copy(1048576);
        CHECK(store::get(&version,copy.data(),1048576,&size)==NMB_SESSION_OK &&
            size==1048576 && version==11 && std::equal(copy.begin(),copy.end(),block.begin()));
    }
    provider::detach(restored.data.data());
    empty.release(release);
    restored.release(release);
    provider::detach(source.data.data());
    provider::detach(target.data.data());
    CHECK(provider::worlds.empty());
    CHECK(store::put(1,&value,1)==NMB_SESSION_UNAVAILABLE);
    archive::storesEnabled = false;
    admission::selected = {};
    admission::image = nullptr;
    provider::epoch = previousEpoch;
    source.release(release);
    target.release(release);
    Put(tls,0x1580,saved);
    SelectArea(nullptr);
    capture::resolve = Select;
    archive::snapshot = nullptr;
    archive::restore = nullptr;
    testEpoch = 0;
    visitor = nullptr;
}
