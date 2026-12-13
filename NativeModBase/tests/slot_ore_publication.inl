// Extend the original Init run through publication. Only the fixture has
// one expected session and no teardown, reentry or outstanding worker.
uint8_t *publishingJob{}, *publishingWorld{}, *publishingOwner{};
unsigned starts{}, notifications{}, sdkLoads{};
void MetaVisit(void*, void*) {}
void VisibleWorld(void*, void*, uint32_t) {}
void SessionStarted(void* target, uint8_t last) {
    ++starts;
    CHECK(target == publishingWorld && last == 1);
    CHECK(Get<uint64_t>(publishingJob, 0x80) == 1);
    CHECK(!visitor->session->freeze(restoredEntry.owner) && !sdkLoads);
}
void MetaLoaded(void* copy, uint32_t fresh) {
    ++notifications;
    CHECK(Get<void*>(copy, 0) == publishingOwner && !fresh);
    CHECK(Get<uint64_t>(publishingJob, 0x80) == 0 && !publishingOwner[8]);
    CHECK(!visitor->session->freeze(restoredEntry.owner) && !sdkLoads);
}

void PublishWorld(const nmb_test::OfflineImage& image, bool steam, PendingLoad& handoff,
                  uint8_t* meta, uint8_t* context, uint8_t* world, uint8_t* job,
                  uint8_t* descriptor, uint8_t* entry) {
    namespace save = nmb::save_data;
    const auto publish = reinterpret_cast<Close>(image.base + (steam ? 0x72cb60 : 0x7292a0));
    using Dispatch = void(*)(void*, bool);
    const auto dispatch = reinterpret_cast<Dispatch>(image.base + (steam ? 0x3654e0 : 0x3621f0));
    const auto tick = reinterpret_cast<Dispatch>(image.base + (steam ? 0xa89400 : 0xa85a60));
    alignas(16) static std::array<uint8_t, 0x200> owner{}, reader{}, visible{}, subscriber{};
    alignas(16) static std::array<uint8_t, 0x20> head{}, item{};
    publishingJob = job;
    publishingWorld = world;
    publishingOwner = owner.data();
    static std::array<void*, 54> methods{};
    methods[50] = reinterpret_cast<void*>(MetaVisit);
    methods[53] = reinterpret_cast<void*>(VisibleWorld);
    Put(meta, 0, methods.data());
    owner[8] = 1;
    Put(subscriber.data(), 0, owner.data());
    Put(subscriber.data(), 0x18, &MetaLoaded);
    const size_t list = steam ? 0x62c2838 : 0x62bd568;
    CHECK(InstallFixtureGlobal(image, list, subscriber.data()));
    CHECK(InstallFixtureGlobal(image, list + 8, subscriber.data() + 0x20));
    CHECK(InstallFixtureGlobal(image, steam ? 0x62d5b98 : 0x62d08c8, reader.data() + 8));
    CHECK(InstallFixtureGlobal(image, steam ? 0x62da2c0 : 0x62d4ff0, visible.data()));
    CHECK(InstallFixtureGlobal(image, steam ? 0x62bc258 : 0x62b6f78, world + 8));
    CHECK(InstallTestThunk(image, steam ? 0x893120 : 0x88f7d0, SessionStarted));
    CHECK(InstallTestThunk(image, steam ? 0x756920 : 0x753060, None));
    if (failed) return;
    auto* control = Get<void*>(entry, 0x10);
    static void* holder[]{descriptor, Get<void*>(entry, 8), control};
    CHECK(Get<void*>(entry, 0) == descriptor && holder[1] && control);
    if (failed) return;
    Put(meta, 0x298, head.data());
    Put(meta, 0x2d0, job);
    Put(head.data(), 0, item.data());
    Put(item.data(), 0, head.data());
    Put(item.data(), 0x18, holder + 0);
    const std::vector<NmbCapability> caps{{sizeof(NmbCapability), NMB_CAP_ACTIVE,
        NMB_CAP_SAVE_DATA, NMB_SAVE_DATA_VERSION, NMB_VOTE_NONE, NMB_EVIDENCE_OFFLINE, 0, "fixture"}};
    nmb::Policies policies(caps);
    const auto load = [](const NmbSaveDataRecord* view, void*) {
        ++sdkLoads;
        CHECK(view->status == NMB_SAVE_DATA_MISSING && !view->snapshot_id);
        CHECK(notifications == 1 && starts == 1);
    };
    const auto capture = [](const NmbSaveDataRecord*, void*, uint32_t, uint32_t*, uint32_t*, void*) -> uint32_t {
        return NMB_SAVE_DATA_KEEP;
    };
    CHECK(policies.begin("world.test") && policies.subscribe_save_data(load, capture, nullptr) &&
          policies.finish(true));
    policies.publish();
    save::Provider provider(policies, nullptr);
    const auto token = provider.accept_load();
    const uint64_t tickets[]{restoredEntry.owner.node};
    CHECK(provider.stage(token, save::FieldStatus::Missing, {}, tickets));
    if (failed) return;
    // The mapped data globals are private pages normally initialized by the loader.
    auto* globals = image.base + (steam ? 0x62bc2a0 : 0x62b6fc0);
    DWORD old = 0, ignored = 0;
    CHECK(VirtualProtect(globals, 0x28, PAGE_READWRITE, &old));
    if (failed) return;
    CHECK(Guard(publish, job));
    CHECK(VirtualProtect(globals, 0x28, old, &ignored));
    if (failed) { std::printf("Publish fault %x\n", fault); return; }
    CHECK(Get<uint32_t>(job, 0x4c) == 15 && Get<uint32_t>(context, 0x20) == 4);
    CHECK(meta[0x250] == 1 && visible[0xc8] == 1);
    CHECK(Guard(dispatch, meta, true));
    if (failed) { std::printf("Start fault %x\n", fault); return; }
    CHECK(starts == 1 && !Get<uint64_t>(job, 0x80) && Get<uint32_t>(control, 8) == 1);
    CHECK(provider.consumed(token, tickets[0], starts == 1));
    CHECK(Guard(tick, owner.data(), true));
    if (failed) { std::printf("Scheduler fault %x\n", fault); return; }
    CHECK(notifications == 1 && !sdkLoads && !owner[8]);
    if (failed) return;
    CHECK(handoff.publish(restoredEntry));
    CHECK(provider.commit(token) && sdkLoads == 1);
    publishingJob = publishingWorld = publishingOwner = nullptr;
}
