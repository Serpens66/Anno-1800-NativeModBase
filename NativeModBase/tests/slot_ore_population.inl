// Match the three measured allocation populations with synthetic full OIDs.
// Every key shares its low DWORD. Only the original allocation visitor
// may substitute a target. The measured first choices are fixture inputs.
void MixedPopulation(const nmb_test::OfflineImage& image, bool steam, MapInit init, MapFree release) {
    constexpr uint32_t ores[]{
        1372,1372,1372,1372,1372,1372,1375,1375,1375,
        1386,1386,1386,1387,1387,
        1372,1372,1372,1372,1372,1372,1372,1372,1372,1375,1375,1375,1375,
        1386,1386,1386,1386,1387,1387,1387,1387,1387
    };
    static_assert(std::size(ores) == 36);
    const auto insert = reinterpret_cast<Insert>(image.base + (steam ? 0x2be210 : 0x2baf20));
    const auto visit = reinterpret_cast<VisitOne>(image.base + (steam ? 0x270920 : 0x26d630));
    std::array<void*, 22> methods{};
    methods[21] = reinterpret_cast<void*>(Area);
    alignas(16) std::array<std::array<unsigned char, 0x60>, 36> objects{};
    const auto idFor = [](size_t i) { return oid + (static_cast<uint64_t>(i) << 48); };
    OreBySlot ledger;
    Choices staged;
    constexpr uint32_t sizes[]{9,9,14,36};
    for (unsigned pass = 0; pass < std::size(sizes); ++pass) {
        const Owner owner{90 + pass, 100 + pass, 110 + pass};
        auto session = std::make_shared<Session>(owner, staged);
        Registry bucket(image, steam, init, release);
        registry::Scope lifetime(bucket.storage.data(), session);
        CHECK(lifetime);
        SelectArea(&bucket);
        Manager manager;
        manager.init(init);
        Visitor state{session, {}, manager.data.data(), nullptr};
        visitor = &state;
        const auto count = sizes[pass];
        const auto existing = ledger.size();
        const auto add = [&](size_t i) {
            const auto id = idFor(i);
            auto* obj = objects[i].data();
            objects[i].fill(0);
            Put(obj, 0, objectMethods.data());
            Put(obj, 8, 614u);
            Put(obj, 0xe, uint16_t{4});
            Put(obj, 0x18, asset.data());
            Put(obj, 0x28, id);
            Put(obj, 0x38, variation);
            bucket.bind(bucket.storage.data(), obj);
            InsertResult row{};
            CHECK(Guard(insert, manager.ledgerMap(), &row, &id));
            CHECK(row.node && row.inserted);
            if (failed) return;
            Put(row.node, 0x18, ores[i]);
            ledger.emplace(id, ores[i]);
            if (i >= existing) {
                state.object = obj;
                const auto key = lifetime.resolve(session.get(), id, obj);
                const auto m = session->materialize(key, ores[i], true, 614, [](auto) { return false; });
                CHECK(m && m->target == ores[i]);
                CHECK(Guard(changeEntry, obj, ores[i], variation, uint8_t{0}));
                CHECK(Get<uint32_t>(obj, 8) == ores[i]);
            }
        };
        for (size_t i = 0; i < existing && !failed; ++i) add(i);
        const auto replay = [&](size_t rows, uint32_t selected) {
            alignas(16) std::array<unsigned char, 0x40> visited{}, quotas{}, closure{};
            init(visited.data());
            init(quotas.data());
            Put(closure.data(), 0, manager.data.data());
            Put(closure.data(), 0x10, visited.data());
            Put(closure.data(), 0x18, quotas.data());
            Put(closure.data(), 0x20, uint8_t{1});
            std::map<uint32_t,uint32_t> expected, actual;
            const auto calls = state.changes, partners = state.partners;
            for (size_t i = 0; i < rows; ++i) {
                state.object = objects[i].data();
                state.allocation = ores[i];
                void* wrapped[]{methods.data(), state.object};
                CHECK(Guard(visit, closure.data(), wrapped + 0));
                if (failed) break;
                const auto expectedGuid = pass == 3 && i == 1 ? 1387u : (i ? ores[i] : selected);
                CHECK(Get<uint32_t>(state.object, 8) == expectedGuid);
                ++expected[ores[i]];
            }
            CHECK(state.changes == calls + rows && state.partners == partners + rows);
            // Visitor +10 indexes the wrapper's area WORD. All our OIDs
            // share one area even when their full registry keys differ.
            CHECK(Get<uint64_t>(visited.data(), 0x10) == 1);
            CHECK(Get<uint16_t>(Get<void*>(Get<void*>(visited.data(), 8), 0), 0x10) ==
                  static_cast<uint16_t>(oid >> 32));
            auto* head = Get<void*>(quotas.data(), 8);
            for (auto* node = Get<void*>(head, 0); node != head; node = Get<void*>(node, 0))
                actual.emplace(Get<uint32_t>(node, 0x10), Get<uint32_t>(node, 0x14));
            CHECK(expected == actual && actual.size() == Get<uint64_t>(quotas.data(), 0x10));
            release(visited.data());
            release(quotas.data());
        };
        if (pass == 3) {
            // A confirmed edit on a different key beats its first replay,
            // even when the subsequent equal-GUID call makes no store.
            state.object = objects[1].data();
            state.verifiedEdit = true;
            CHECK(Guard(changeEntry, state.object, 1387u, variation, uint8_t{0}));
            state.verifiedEdit = false;
        }
        if (existing) replay(existing, pass == 3 ? 1386u : 1375u);
        if (!pass) for (size_t i = 0; i < count && !failed; ++i) add(i);
        CHECK(!session->freeze(owner) && session->publish(owner));
        state.object = objects[0].data();
        const auto edit = [&](uint32_t guid) {
            CHECK(Guard(changeEntry, state.object, guid, variation, uint8_t{0}));
            CHECK(Get<uint32_t>(state.object, 8) == guid);
        };
        if (pass == 0) edit(1375);
        if (pass == 1) {
            edit(original);
            CHECK(session->freeze(owner) == Choices{});
            edit(1375);
        }
        if (pass == 2) {
            // Different live edit from the last archive. The other eight
            // existing calls are no-ops, the five new keys stay independent.
            edit(1386);
            const auto previousEvents = events;
            replay(existing, 1386);
            CHECK(events == previousEvents);
        }
        if (pass) for (size_t i = existing; i < count && !failed; ++i) add(i);
        if (pass == 3) replay(count, 1386);
        for (size_t i = 1; i < count; ++i)
            CHECK(Get<uint32_t>(objects[i].data(), 8) == (pass == 3 && i == 1 ? 1387u : ores[i]));
        CHECK(ledger.size() == count && Get<uint64_t>(manager.ledgerMap(), 0x10) == count);
        OreBySlot nativeLedger;
        auto* head = Get<void*>(manager.ledgerMap(), 8);
        for (auto* node = Get<void*>(head, 0); node != head; node = Get<void*>(node, 0))
            nativeLedger.emplace(Get<uint64_t>(node, 0x10), Get<uint32_t>(node, 0x18));
        CHECK(nativeLedger == ledger);
        const auto snapshot = session->snapshot(owner, nativeLedger);
        Choices expectedChoices{{oid, {original, pass < 2 ? 1375u : 1386u}}};
        if (pass == 3) expectedChoices.emplace(idFor(1), Choice{original, 1387});
        CHECK(snapshot == expectedChoices);
        manager.release(release);
        visitor = nullptr;
        SelectArea(nullptr);
        if (failed) return;
        const auto bytes = EncodeChoices(*snapshot);
        const auto decoded = bytes ? DecodeChoices(*bytes, ledger) : std::nullopt;
        CHECK(bytes && decoded == snapshot);
        if (!decoded) return;
        staged = *decoded;
    }
}
