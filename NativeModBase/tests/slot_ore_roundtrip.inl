// Included in the private, hash-checked image harness. Stock component
// serialization and the complete existing-allocation visitor run here.
// The live world and asset/property machinery are supplied by fixtures.
namespace ore_test {
using namespace nmb::slot_ore;
constexpr uint64_t oid = 0x80e0012312345678ull;
constexpr uint32_t original = 1372, modOre = 1900000000, latest = 1900000001;
constexpr uint64_t partner = 0x8000012312345679ull;
constexpr uint32_t variation = 7;

struct Visitor {
    Session* session;
    Binding key;
    void* manager;
    void* object;
    void* caller;
    bool available = true;
    unsigned changes = 0, partners = 0;
};
Visitor* visitor = nullptr;

__declspec(noinline) void Change(void* object, uint32_t requested, uint32_t variant, uint8_t flag) {
    auto& v = *visitor;
    ++v.changes;
    CHECK(_ReturnAddress() == v.caller);
    CHECK(object == v.object && Get<uint64_t>(object, 0x28) == v.key.oid);
    CHECK(requested == original && variant == variation && flag == 0);
    const auto selected = v.session->materialize(v.key, requested, false,
        Get<uint32_t>(object, 8), [&](uint32_t) { return v.available; });
    CHECK(selected);
    if (!selected) return;
    // Simulate only the accepted setter write. The original visitor still
    // owns the ledger hit, partner resolution, visited set and quota update.
    Put(object, 8, selected->target);
    CHECK(v.session->installed(*selected, Get<uint32_t>(object, 8)));
}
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
    void* allocate() { return data.data() + 0x60; }
    void* processed() { return data.data() + 0xa0; }
    void init(MapInit initMap) {
        auto* head = HostAlloc(0x30);
        Put(head, 0, head);
        Put(head, 8, head);
        Put(head, 0x10, head);
        Put(head, 0x18, uint16_t{0x101});
        Put(data.data(), 0x38, head);
        initMap(allocate());
        initMap(processed());
    }
    void release(MapFree freeMap) {
        HostFree(Get<void*>(data.data(), 0x38));
        freeMap(allocate());
        freeMap(processed());
    }
};

void ExerciseVisitor(const nmb_test::OfflineImage& image, bool steam, Manager& manager,
                     const Choices& loaded, MapInit init, MapFree release) {
    using Visit = bool(*)(void*, void*);
    const auto visit = reinterpret_cast<Visit>(image.base + (steam ? 0x270920 : 0x26d630));
    const auto call = image.base + (steam ? 0x2709ac : 0x26d6bc);
    CHECK(call[0] == 0xe8 && call + 5 + Get<int32_t>(call, 1) ==
        image.base + (steam ? 0xc19cb0 : 0xc16310));
    CHECK(InstallTestThunk(image, steam ? 0xc19cb0 : 0xc16310, Change));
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
    Session pending(next, loaded);
    Visitor state{&pending, pending.bind(oid), manager.data.data(), object.data(), call + 5};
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
            CHECK(pending.publish(next));
            Put(object.data(), 8, latest);
            CHECK(pending.installed({state.key, latest}, latest));
        }
        const Owner missingOwner{7, 8, 9};
        Session missing(missingOwner, loaded);
        if (pass == 2) {
            state.key = pending.bind(oid); // same pointer and key, different object
            Put(object.data(), 8, modOre);
        }
        if (pass == 3) {
            state.session = &missing;
            state.key = missing.bind(oid);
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
    const auto insert = reinterpret_cast<Insert>(image.base + (steam ? 0x2be210 : 0x2baf20));
    const auto initStream = reinterpret_cast<MapInit>(image.base + 0x0982f0);
    const auto finish = reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto freeStream = reinterpret_cast<Close>(image.base + 0x098580);
    const auto begin = reinterpret_cast<void(*)(void*, const char*)>(image.base + 0x098f20);
    const auto end = reinterpret_cast<Close>(image.base + 0x098ec0);
    const auto parse = reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(image.base + 0x099120);
    const auto open = reinterpret_cast<Open>(image.base + 0x09c350);
    const auto pop = reinterpret_cast<Close>(image.base + 0x09c440);
    const auto lookup = reinterpret_cast<Lookup>(image.base + 0x0b1f40);
    const auto blob = reinterpret_cast<BlobWriter>(image.base + 0x0b1840);
    const auto codec = reinterpret_cast<Component>(image.base + (steam ? 0x26ab60 : 0x267870));

    const Owner owner{1,2,3};
    Session session(owner);
    const auto key = session.bind(oid);
    const auto assignment = session.materialize(key, original, true, 614, [](uint32_t) { return false; });
    CHECK(assignment && assignment->target == original);
    if (!assignment) return;
    CHECK(session.installed(*assignment, original));
    CHECK(session.publish(owner));
    CHECK(session.installed({key, modOre}, modOre));

    Manager source, loaded;
    source.init(init);
    loaded.init(init);
    InsertResult first{};
    insert(source.allocate(), &first, &oid);
    CHECK(first.node && first.inserted);
    if (failed) return;
    Put(first.node, 0x18, original);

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
    CHECK(Guard(codec, source.data.data(), writer.data(), context.data()));
    if (failed) { std::printf("component write fault %x\n", fault); return; }
    const auto* stream = Get<Vector*>(writer.data(), 0x58);
    const auto count = Get<uint32_t>(writer.data(), 0x70);
    const auto ledgerId = lookup(Get<void*>(writer.data(), 0x48), &ledger);
    auto emitted = FindLedger({stream->begin + start, count - start}, ledgerId, false);
    const OreBySlot expected{{oid, original}};
    CHECK(emitted && *emitted == expected);
    if (!emitted) return;
    auto snapshot = session.snapshot(owner, *emitted);
    CHECK(snapshot && snapshot->size() == 1);
    if (!snapshot) return;
    CHECK(session.installed({key, latest}, latest)); // frozen bytes must keep modOre
    snapshot->emplace(oid + 1, Choice{original, latest}); // absent from the actual output
    CHECK(AppendChoices(blob, writer.data(), *snapshot, *emitted));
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
    CHECK(Guard(codec, loaded.data.data(), reader.data(), context.data()));
    if (failed) { std::printf("component read fault %x\n", fault); return; }
    const auto* row = Get<void*>(Get<void*>(loaded.allocate(), 8), 0);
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
    const auto choices = ReadChoices({stream->begin, length}, offset, groupId,
        lookup(Get<void*>(reader.data(), 0x50), &field), *restored);
    CHECK(choices && choices->size() == 1 && choices->at(oid).current == modOre);
    CHECK(frame->cursor == cursor);
    pop(reader.data());
    freeStream(reader.data());
    freeStream(writer.data());
    source.release(release);
    if (!failed) ExerciseVisitor(image, steam, loaded, *choices, init, release);
    CHECK(Get<uint32_t>(row, 0x18) == original);
    loaded.release(release);
}
