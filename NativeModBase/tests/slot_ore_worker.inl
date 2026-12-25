// Single synthetic retained pair for the worker and Init. The world
// reader stub delegates the selected member to the real component codec.
alignas(16) std::array<uint8_t, 0xa0> loader{}, descriptor{}, entry{};
alignas(16) std::array<uint8_t, 0x440> sessionContext{}, world{}, selection{};
alignas(16) std::array<uint8_t, 0x20> blob{}, control{};
void* readManager{};
bool MatchesFront() {
    if (Get<uint64_t>(loader.data(), 0x80) != 1 || Get<uint64_t>(loader.data(), 0x70) != 4)
        return false;
    const auto table = Get<void**>(loader.data(), 0x68);
    return table && table[Get<uint64_t>(loader.data(), 0x78) & 3] == entry.data() &&
        Get<void*>(entry.data(), 0) == descriptor.data() && Get<void*>(entry.data(), 8) == blob.data() &&
        Get<void*>(entry.data(), 0x10) == control.data() &&
        Get<void*>(descriptor.data(), 0) == sessionContext.data() &&
        Get<uint32_t>(descriptor.data(), 8) == restoredEntry.descriptor;
}
struct ReadJob {
    archive::Component codec;
    void *manager, *reader, *mode;
    std::span<const uint8_t> member;
    std::optional<Choices> rows;
};
bool ReadMember(void* job, void* node, void** retained) {
    CHECK(job == loader.data() && node == entry.data());
    CHECK(retained[0] == blob.data() && retained[1] == control.data());
    CHECK(Get<uint32_t>(control.data(), 8) == 3);
    CHECK(Get<void*>(sessionContext.data(), 0x28) == job && Get<uint32_t>(sessionContext.data(), 0x20) == 2);
    const auto tls = *reinterpret_cast<uint8_t**>(__readgsqword(0x58));
    CHECK(Get<void*>(tls, 0x1580) == sessionContext.data());
    CHECK(Get<void*>(sessionContext.data(), 0x208) == world.data());
    CHECK(MatchesFront());
    if (failed) return false;
    auto* task = Get<ReadJob*>(retained[0], 0);
    if (task && !failed) {
        archive::Scope codecScope(task->manager, task->reader, task->member);
        CHECK(Guard(task->codec, task->manager, task->reader, task->mode));
        CHECK(codecScope.seen && codecScope.ok && codecScope.loaded);
        task->rows = std::move(codecScope.loaded);
        if (!failed) readManager = task->manager;
    }
    Put(control.data(), 8, Get<uint32_t>(control.data(), 8) - 1); // release the worker copy
    return task && task->rows.has_value() && !failed;
}

void ReadOnWorker(const nmb_test::OfflineImage& image, bool steam, ReadJob& task, PendingLoad& handoff,
                  decltype(&ReadMember) readMember = ReadMember) {
    static std::array<void*, 4> contextMethods{};
    contextMethods[1] = reinterpret_cast<void*>(ContextId);
    contextMethods[3] = reinterpret_cast<void*>(NoRoleTest);
    Put(sessionContext.data(), 0, contextMethods.data());
    Put(sessionContext.data(), 8, descriptorId);
    Put(sessionContext.data(), 0x20, 3u);
    Put(sessionContext.data(), 0x208, world.data());
    alignas(16) static std::array<uint8_t, 0x90> clock{};
    clock[0x18] = 1;
    CHECK(InstallFixtureGlobal(image, steam ? 0x62bc248 : 0x62b6f68, clock.data()));
    if (failed) return;
    static void* entries[4]{entry.data()};
    Put(descriptor.data(), 0, sessionContext.data());
    Put(descriptor.data(), 8, descriptorId);
    Put(descriptor.data(), 0x40, uint16_t{1});
    Put(loader.data(), 0x68, entries + 0);
    Put(loader.data(), 0x70, uint64_t{4});
    Put(control.data(), 8, uint32_t{2});
    void* pair[]{blob.data(), control.data()};
    using Append = void(*)(void*, void*, void*, uint8_t);
    const auto append = reinterpret_cast<Append>(image.base + (steam ? 0x72d170 : 0x7298b0));
    CHECK(Guard(append, loader.data(), descriptor.data(), pair + 0, uint8_t{0}));
    CHECK(Get<uint64_t>(loader.data(), 0x80) == 1 && loader[0x48] == 1);
    CHECK(Get<void*>(entry.data(), 0) == descriptor.data() && Get<void*>(entry.data(), 8) == blob.data());
    CHECK(Get<void*>(entry.data(), 0x10) == control.data());
    if (failed) return;
    // The selected outer pair is independent from the per-session pair.
    Put(selection.data(), 0x198 + 0x110, selection.data());
    CHECK(InstallFixtureGlobal(image, steam ? 0x62bc250 : 0x62b6f70, selection.data() + 8));
    CHECK(InstallTestThunk(image, steam ? 0x72dc00 : 0x72a340, readMember));
    CHECK(InstallTestThunk(image, 0xd2230, None));
    if (failed) return;
    const auto execute = reinterpret_cast<Close>(image.base + (steam ? 0x731c40 : 0x72e380));
    std::thread worker([&] {
        const auto tls = *reinterpret_cast<uintptr_t*>(__readgsqword(0x58));
        const auto start = reinterpret_cast<uintptr_t>(reservedTls);
        CHECK(tls + 0x1568 >= start && tls + 0x15b0 <= start + sizeof reservedTls);
        if (failed) return;
        // Two controlled executions of the same queue front. Enqueue
        // originally set +48 true. The first reader refuses its input.
        for (unsigned pass = 0; pass < 2; ++pass) {
            Put(blob.data(), 0, pass ? &task : nullptr);
            enumWorld={};
            enumWorld.job=loader.data();
            enumWorld.queue.push_back(nmb::enum_archive::node(loader.data(),0));
            CHECK(enumWorld.enter(loader.data(),false));
            CHECK(Guard(execute, loader.data()));
            if (failed) { std::printf("Execute fault %x\n", fault); return; }
            CHECK(loader[0x48] == pass && Get<uint32_t>(loader.data(), 0x4c) == 5);
            CHECK(enumWorld.leave(loader.data(),false)==(pass!=0));
            CHECK(Get<uint32_t>(sessionContext.data(), 0x20) == 3 && !Get<void*>(sessionContext.data(), 0x28));
            CHECK(Get<uint32_t>(control.data(), 8) == 2);
            CHECK(MatchesFront());
            if (!pass) {
                PendingLoad rejected(restoredEntry);
                CHECK(!rejected.complete(restoredEntry, loader[0x48] != 0, task.rows));
            } else CHECK(handoff.complete(restoredEntry, loader[0x48] != 0, task.rows));
        }
    });
    worker.join();
    Put(blob.data(), 0, uintptr_t{0});
}
