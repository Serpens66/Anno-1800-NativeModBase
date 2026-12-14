// Included in the private, hash-checked image harness. Stock component
// serialization and the complete existing-allocation visitor run here.
// The live world and asset/property machinery are supplied by fixtures.
namespace ore_test {
using namespace nmb::slot_ore;
constexpr uint64_t oid = 0x80a8208300000002ull;
constexpr uint32_t original = 1372, modOre = 1900000000, latest = 1900000001;
constexpr uint64_t partner = 0x8000208300000003ull;
constexpr uint32_t variation = 7;

struct Visitor {
    std::shared_ptr<Session> session;
    Binding key;
    void* manager;
    void* object;
    bool available = true;
    unsigned changes = 0, partners = 0;
    uint32_t allocation = original;
    bool verifiedEdit = false;
};
Visitor* visitor = nullptr;

#include "slot_ore_registry.inl"
#include "slot_ore_setter.inl"
#include "slot_ore_assets.inl"

void RegisterPartner(void* manager, uint64_t id, uint64_t other) {
    ++visitor->partners;
    CHECK(manager == visitor->manager && id == oid && other == partner);
}
uint16_t* Area(void*, uint16_t* out) {
    *out = static_cast<uint16_t>(oid >> 32);
    return out;
}

struct Manager {
    alignas(16) std::array<unsigned char, 0xe0> data{};
    void* ledgerMap() { return data.data() + 0x60; }
    void* processed() { return data.data() + 0xa0; }
    void init(MapInit initMap) {
        auto* head = HostAlloc(0x30);
        Put(head, 0, head);
        Put(head, 8, head);
        Put(head, 0x10, head);
        Put(head, 0x18, uint16_t{0x101});
        Put(data.data(), 0x38, head);
        initMap(ledgerMap());
        initMap(processed());
    }
    void release(MapFree freeMap) {
        HostFree(Get<void*>(data.data(), 0x38));
        freeMap(ledgerMap());
        freeMap(processed());
    }
};

#include "slot_ore_allocator.inl"
#include "slot_ore_loader.inl"
#include "slot_ore_archive.inl"
#include "slot_ore_world.inl"
#include "slot_ore_population.inl"

void ExerciseVisitor(const nmb_test::OfflineImage& image, bool steam, Manager& manager,
                     const Choices& loaded, MapInit init, MapFree release) {
    using Visit = bool(*)(void*, void*);
    const auto visit = reinterpret_cast<Visit>(image.base + (steam ? 0x270920 : 0x26d630));
    const auto call = image.base + (steam ? 0x2709ac : 0x26d6bc);
    CHECK(call[0] == 0xe8 && call + 5 + Get<int32_t>(call, 1) ==
        image.base + (steam ? 0xc19cb0 : 0xc16310));
    CHECK(InstallTestThunk(image, steam ? 0x26d0e0 : 0x269df0, RegisterPartner));
    if (failed) return;

    alignas(16) std::array<unsigned char, 0x60> object{}, node{};
    auto* head = Get<void*>(manager.data.data(), 0x38);
    Put(head, 8, node.data());
    Put(node.data(), 0, head);
    Put(node.data(), 0x10, head);
    Put(node.data(), 0x1c, oid);
    Put(node.data(), 0x24, partner);
    Put(object.data(), 0x28, oid);
    Put(object.data(), 0x38, variation);
    std::array<void*, 22> methods{};
    methods[21] = reinterpret_cast<void*>(Area);
    void* wrapped[]{methods.data(), object.data()};

    const Owner next{4, 5, 6};
    auto pending = std::make_shared<Session>(next, loaded);
    Put(object.data(), 0, objectMethods.data());
    events = 0;
    Visitor state{pending, pending->bind(oid), manager.data.data(), object.data()};
    visitor = &state;
    for (unsigned pass = 0; pass < 4; ++pass) {
        alignas(16) std::array<unsigned char, 0x40> visited{}, quotas{}, closure{};
        init(visited.data());
        init(quotas.data());
        Put(closure.data(), 0, manager.data.data());
        Put(closure.data(), 0x10, visited.data());
        Put(closure.data(), 0x18, quotas.data());
        Put(closure.data(), 0x20, uint8_t{1});
        if (!pass) {
            Put(object.data(), 8, uint32_t{614});
            Put(object.data(), 0xe, uint16_t{3});
            CHECK(visit(closure.data(), wrapped));
            CHECK(!state.changes && !state.partners);
            Put(object.data(), 0xe, uint16_t{4});
        }
        if (pass == 1) {
            CHECK(pending->publish(next));
            missing = latest;
            CHECK(Guard(changeEntry, object.data(), latest, variation, uint8_t{0}));
            CHECK(Get<uint32_t>(object.data(), 8) == modOre && events == 1);
            missing = 0;
            nest = true;
            CHECK(Guard(changeEntry, object.data(), original, variation, uint8_t{0}));
            CHECK(events == 3 && !nest);
            const auto saved = pending->snapshot(next, {{oid, original}});
            CHECK(saved && saved->size() == 1 && saved->at(oid).current == latest);
        }
        const Owner missingOwner{7, 8, 9};
        auto absent = std::make_shared<Session>(missingOwner, loaded);
        if (pass == 2) {
            state.key = pending->bind(oid); // same pointer and key, different object
            Put(object.data(), 8, modOre);
        }
        if (pass == 3) {
            state.session = absent;
            state.key = absent->bind(oid);
            state.available = false;
            Put(object.data(), 8, uint32_t{614});
        }
        CHECK(Guard(visit, closure.data(), wrapped + 0));
        if (failed) { std::printf("visitor fault %x pass %u\n", fault, pass); return; }
        CHECK(state.changes == pass + 1 && state.partners == pass + 1);
        CHECK(Get<uint32_t>(object.data(), 8) == (pass == 0 ? modOre : pass == 1 ? latest : original));
        CHECK(Get<uint64_t>(visited.data(), 0x10) == 1);
        CHECK(Get<uint64_t>(quotas.data(), 0x10) == 1);
        const auto* counted = Get<void*>(Get<void*>(quotas.data(), 8), 0);
        CHECK(Get<uint32_t>(counted, 0x10) == original);
        CHECK(Get<uint32_t>(counted, 0x14) == 1);
        release(visited.data());
        release(quotas.data());
    }
    nmb::deliveryEnabled.store(false);
    CHECK(events == 5); // second visit was an equal-GUID no-op
    visitor = nullptr;
    Put(head, 8, head);
}
} // namespace ore_test

void SlotRoundTrip(const nmb_test::OfflineImage& image, bool steam) {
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

    const Owner owner{1,2,3};
    auto session = std::make_shared<Session>(owner);
    alignas(16) std::array<unsigned char, 0x60> object{};
    Put(object.data(), 0x28, oid);
    Put(object.data(), 0x38, variation);
    Put(object.data(), 0xe, uint16_t{4});
    Put(object.data(), 8, uint32_t{614});
    CheckOreAssets(image, steam);
    if (failed) return;
    CHECK(SetupSetter(image, steam, object.data()));
    if (failed) return;
    CHECK(PrepareAllocator(image, steam));
    if (failed) return;
    Manager source, loaded, rejected;
    source.init(init);
    loaded.init(init);
    rejected.init(init);
    Put(object.data(), 0x18, asset.data());
    auto failure = std::make_shared<Session>(Owner{7,8,9});
    Visitor refused{failure, failure->bind(oid), rejected.data.data(), object.data()};
    visitor = &refused;
    missing = original;
    CHECK(Guard(allocate, rejected.data.data()));
    if (failed) { std::printf("allocator fault %x\n", fault); return; }
    CheckAllocation(rejected);
    CHECK(!events && refused.changes == 1 && refused.partners == 1);
    CHECK(Get<uint32_t>(object.data(), 8) == 614);
    CHECK(failure->publish({7,8,9}) && failure->freeze({7,8,9}) == Choices{});
    failure->retire();
    rejected.release(release);
    missing = 0;
    Registry bindings(image, steam, init, release);
    SelectArea(&bindings);
    registry::Scope sourceScope(bindings.storage.data(), session);
    CHECK(sourceScope);
    CHECK(Guard(bindings.bind, bindings.storage.data(), object.data()));
    CHECK(bindings.effective() == object.data());
    CHECK(registry::bindingFor(session.get(), object.data()).incarnation);
    SelectArea(nullptr);
    CHECK(!registry::bindingFor(session.get(), object.data()).incarnation);
    {
        Registry parallel(image, steam, init, release);
        auto alternate = std::make_shared<Session>(Owner{71,72,73});
        registry::Scope secondArea(parallel.storage.data(), alternate);
        CHECK(secondArea);
        auto copy = object;
        parallel.bind(parallel.storage.data(), copy.data());
        SelectArea(&parallel);
        CHECK(registry::bindingFor(alternate.get(), copy.data()).incarnation);
        CHECK(!registry::bindingFor(session.get(), copy.data()).incarnation);
        CHECK(!registry::bindingFor(alternate.get(), object.data()).incarnation);
        SelectArea(&bindings);
        CHECK(!registry::bindingFor(alternate.get(), copy.data()).incarnation);
        CHECK(registry::bindingFor(session.get(), object.data()).incarnation);
    }
    Put(object.data(), 0xe, uint16_t{3});
    CHECK(!registry::bindingFor(session.get(), object.data()).incarnation);
    Put(object.data(), 0xe, uint16_t{4});
    Visitor initial{session, {}, source.data.data(), object.data()};
    visitor = &initial;
    CHECK(Guard(allocate, source.data.data()));
    if (failed) return;
    CheckAllocation(source);
    CHECK(initial.changes == 1 && initial.partners == 1);
    CHECK(Get<uint32_t>(object.data(), 8) == original && events == 1);
    CHECK(session->publish(owner));
    // A non-research caller is sufficient. No command or permit is present.
    CHECK(Guard(changeEntry, object.data(), modOre, variation, uint8_t{0}));
    CHECK(Get<uint32_t>(object.data(), 8) == modOre && events == 2);
    beforeStore = true;
    CHECK(Guard(changeEntry, object.data(), original, variation, uint8_t{0}));
    CHECK(!beforeStore && events == 4 && Get<uint32_t>(object.data(), 8) == original);
    CHECK(session->freeze(owner) == Choices{});
    beforePack = true;
    CHECK(Guard(changeEntry, object.data(), modOre, variation, uint8_t{0}));
    CHECK(!beforePack && events == 6 && Get<uint32_t>(object.data(), 8) == latest);
    const Choices newest{{oid, {original, latest}}};
    CHECK(session->freeze(owner) == newest);
    CHECK(Guard(changeEntry, object.data(), modOre, variation, uint8_t{0}));
    CHECK(events == 7 && Get<uint32_t>(object.data(), 8) == modOre);
    if (failed) return;

    // A second entitlement becomes active after an unsaved change.
    Put(entitlement.data(), 0xe8, enabled + 2);
    CHECK(Guard(allocate, source.data.data()));
    if (failed) return;
    CheckAllocation(source);
    CHECK(initial.changes == 2 && initial.partners == 2);
    CHECK(Get<uint32_t>(object.data(), 8) == modOre && events == 7);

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
    auto snapshot = session->freeze(owner);
    CHECK(snapshot && snapshot->size() == 1);
    if (!snapshot) return;
    CHECK(Guard(changeEntry, object.data(), latest, variation, uint8_t{0}));
    snapshot->emplace(oid + 1, Choice{original, latest}); // absent from actual ledger
    {
        archive::Scope job(source.data.data(), writer.data(), *snapshot);
        CHECK(Guard(codec, source.data.data(), writer.data(), context.data()));
        CHECK(job.seen && job.ok && !job.loaded);
    }
    if (failed) { std::printf("component write fault %x\n", fault); return; }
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
    ReadOnWorker(image, steam, task, handoff);
    const auto& staged = task.rows;
    if (failed) { std::printf("component read fault %x\n", fault); return; }
    const auto* row = Get<void*>(Get<void*>(loaded.ledgerMap(), 8), 0);
    CHECK(Get<uint64_t>(row, 0x10) == oid && Get<uint32_t>(row, 0x18) == original);
    const auto* frame = Get<Frame*>(reader.data(), 0x90) - 1;
    const auto* cursor = frame->cursor;
    const auto offset = static_cast<size_t>(frame->parent->atom - stream->begin);
    const auto records = nmb::save_data::CurrentFileDbRecords({stream->begin, length});
    CHECK(offset + 8 == start && start < records.size());
    if (failed) return;
    auto restored = FindLedger(records.subspan(start), lookup(groups, &ledger), true);
    CHECK(restored && *restored == expected);
    if (!restored) return;
    CHECK(!ReadChoices({stream->begin, length}, offset + 8, groupId,
        lookup(Get<void*>(reader.data(), 0x50), &field), *restored));
    const auto choices = ReadChoices({stream->begin, length}, offset, groupId,
        lookup(Get<void*>(reader.data(), 0x50), &field), *restored);
    CHECK(choices && choices->size() == 1 && choices->at(oid).current == modOre);
    CHECK(staged && staged == choices);
    CHECK(frame->cursor == cursor);
    pop(reader.data());
    freeStream(reader.data());
    freeStream(writer.data());
    CheckAllocation(loaded);
    if (!failed) AutomaticArchive(image, steam, source, init, release);
    if (!failed) RegistryTransitions(image, steam, initial, changeEntry, owner, sourceScope);
    SelectArea(nullptr);
    session->retire();
    visitor = nullptr;
    source.release(release);
    if (!failed) WorldHandoff(image, steam, loaded, handoff);
    if (!failed) RegistryHandoff(image, steam, init, release);
    if (!failed) WorldRoundTrip(image, steam, init, release);
    if (!failed) MixedPopulation(image, steam, init, release);
    if (!failed) ExerciseVisitor(image, steam, loaded, *staged, init, release);
    CHECK(Get<uint32_t>(row, 0x18) == original);
    loaded.release(release);
}
