// Exercise callback delivery without an externally supplied member span.
// The synthetic manager is the only one approved by this fixture.
namespace auto_archive {
void* writerOwner{};
void* readerOwner{};
unsigned writes{}, reads{};
std::optional<Choices> frozen, restored;
std::optional<Choices> Snapshot(void* manager, archive::Store*) noexcept {
    CHECK(manager == writerOwner);
    ++writes;
    return std::move(frozen);
}
void Restore(void* manager, std::optional<Choices> rows, archive::Store) noexcept {
    CHECK(manager == readerOwner);
    ++reads;
    restored = std::move(rows);
}
} // namespace auto_archive

void AutomaticArchive(const nmb_test::OfflineImage& image, bool steam, Manager& source,
                      MapInit init, MapFree release) {
    namespace probe = auto_archive;
    const auto initStream = reinterpret_cast<MapInit>(image.base + 0x0982f0);
    const auto finish = reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto freeStream = reinterpret_cast<Close>(image.base + 0x098580);
    const auto begin = reinterpret_cast<void(*)(void*, const char*)>(image.base + 0x098f20);
    const auto end = reinterpret_cast<Close>(image.base + 0x098ec0);
    const auto parse = reinterpret_cast<bool(*)(void*,const void*,uint32_t)>(image.base + 0x099120);
    const auto open = reinterpret_cast<Open>(image.base + 0x09c350);
    const auto pop = reinterpret_cast<Close>(image.base + 0x09c440);
    const auto codec = reinterpret_cast<archive::Component>(image.base + (steam ? 0x26ab60 : 0x267870));
    CHECK(!archive::current && !archive::snapshot && !archive::restore);
    nmb::HookRegistry incomplete;
    CHECK(!archive::Prepare({image.base, image.size}, steam, incomplete, probe::Snapshot));
    CHECK(!archive::Prepare({image.base, image.size}, steam, incomplete, nullptr, probe::Restore));
    CHECK(incomplete.hooks().empty());

    // No other worker runs while this private test replaces the callbacks.
    archive::snapshot = probe::Snapshot;
    archive::restore = probe::Restore;
    for (unsigned pass = 0; pass < 4; ++pass) {
        Manager target;
        target.init(init);
        probe::writerOwner = source.data.data();
        probe::readerOwner = target.data.data();
        probe::writes = probe::reads = 0;
        probe::restored.reset();
        const Choices expected{{oid, {original, modOre}}};
        if (pass == 0) probe::frozen = Choices{};
        else if (pass == 1) probe::frozen.reset();
        else {
            probe::frozen = expected;
            probe::frozen->emplace(oid + 1, Choice{original, latest});
        }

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
        CHECK(probe::writes == 1 && !probe::reads && !archive::current);
        end(writer.data());
        end(writer.data());
        finish(writer.data());
        const auto* stream = Get<Vector*>(writer.data(), 0x58);
        const auto length = Get<uint32_t>(writer.data(), 0x70);
        CHECK(parse(reader.data(), stream->begin, length));
        if (failed) break;
        auto* groups = Get<void*>(reader.data(), 0x48);
        CHECK(open(reader.data(), static_cast<uint16_t>(archive::dictionary(groups, "GameSessionManager"))));
        CHECK(open(reader.data(), static_cast<uint16_t>(archive::dictionary(groups, "CSlotManager"))));
        if (failed) break;
        const auto member = archive::CurrentMember(reader.data());
        CHECK(member.data() == stream->begin && member.size() == length);
        const auto field = archive::dictionary(Get<void*>(reader.data(), 0x50), FieldName);
        CHECK((field == UINT32_MAX) == (pass < 2));
        if (pass == 3) {
            // Simulate legacy scratch storage. Never dereference that pointer.
            Put(reader.data(), 0x68, uintptr_t{1});
            CHECK(archive::CurrentMember(reader.data()).empty());
        }
        Put(context.data(), 0x10, 7u);
        CHECK(Guard(codec, target.data.data(), reader.data(), context.data()));
        if (pass == 3) Put(reader.data(), 0x68, uintptr_t{0});
        CHECK(probe::writes == 1 && probe::reads == 1 && !archive::current);
        if (pass < 2) CHECK(probe::restored == Choices{});
        else if (pass == 2) CHECK(probe::restored == expected);
        else CHECK(!probe::restored);
        CheckAllocation(target);
        pop(reader.data());
        pop(reader.data());
        freeStream(reader.data());
        freeStream(writer.data());
        target.release(release);
        if (failed) break;
    }
    probe::writerOwner = probe::readerOwner = nullptr;
    archive::snapshot = nullptr;
    archive::restore = nullptr;
}
