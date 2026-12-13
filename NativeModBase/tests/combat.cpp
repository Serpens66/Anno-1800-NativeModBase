#include "combat_hooks.h"
#include "combat_api.h"
#include "module_api.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
int failures = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)
using nmb::detail::ChainEntry;
using nmb::detail::ChainList;
using nmb::detail::ChainStep;
std::array<ChainStep*, 8> released{};
size_t releaseCount = 0, destroyCalls = 0;
void Destroy(void* p) {
    auto* entry = static_cast<ChainEntry*>(p);
    ++destroyCalls;
    if (entry->begin) released[releaseCount++] = entry->begin;
    entry->begin = entry->end = entry->capacity = nullptr;
}
struct Fixture {
    std::array<std::array<ChainStep, 2>, 4> buffers{};
    std::array<ChainEntry, 4> entries{};
    ChainList list;
    explicit Fixture(size_t count) : list{entries.data(), entries.data()+count, entries.data()+entries.size()} {
        for (size_t i=0; i<count; ++i) {
            buffers[i][0] = {static_cast<int32_t>(101+i), 0xababababu, 333};
            buffers[i][1] = {static_cast<int32_t>(201+i), 0xcdcdcdcdu, 444};
            entries[i] = {buffers[i].data(), buffers[i].data()+2, buffers[i].data()+2,
                static_cast<int32_t>(10+i), 0xdeadbeefu, 1, 0x87654321u, static_cast<int64_t>(1000+i)};
        }
        releaseCount = destroyCalls = 0;
        released.fill(nullptr);
    }
};
void EraseAt(size_t count, size_t index) {
    Fixture f(count);
    auto* const removedBuffer = f.buffers[index].data();
    CHECK(nmb::detail::EraseChain(f.list, &f.entries[index], Destroy));
    CHECK(f.list.end == f.entries.data()+count-1);
    CHECK(f.list.capacity == f.entries.data()+4);
    CHECK(releaseCount == 1 && released[0] == removedBuffer);
    CHECK(destroyCalls == count-index);
    for (size_t i=0; i<count-1; ++i) {
        const auto source = i < index ? i : i+1;
        CHECK(f.entries[i].begin == f.buffers[source].data());
        CHECK(f.entries[i].end == f.buffers[source].data()+2);
        CHECK(f.entries[i].capacity == f.buffers[source].data()+2);
        CHECK(f.entries[i].group == 10+static_cast<int32_t>(source));
        CHECK(f.entries[i].index == 1);
        CHECK(f.entries[i].started == 1000+static_cast<int64_t>(source));
        CHECK(f.entries[i].begin[1].effect == 201+static_cast<int32_t>(source));
        CHECK(f.entries[i].begin[1].duration == 444);
        CHECK(f.entries[i].begin[1].padding == 0xcdcdcdcdu);
        // Destination padding is not mistaken for part of the index or overwritten.
        CHECK(f.entries[i].indexPadding == 0x87654321u);
        CHECK(f.entries[i].groupPadding == 0xdeadbeefu);
    }
    CHECK(f.entries[count-1].begin == nullptr && f.entries[count-1].end == nullptr
        && f.entries[count-1].capacity == nullptr);
}
void RejectInvalid() {
    Fixture f(3);
    const auto before = f.entries;
    auto bad = f.list;
    bad.end = reinterpret_cast<ChainEntry*>(reinterpret_cast<uintptr_t>(bad.begin)-sizeof(ChainEntry));
    CHECK(!nmb::detail::EraseChain(bad, f.entries.data(), Destroy));
    bad = f.list;
    bad.capacity = reinterpret_cast<ChainEntry*>(reinterpret_cast<uintptr_t>(bad.end)-sizeof(ChainEntry));
    CHECK(!nmb::detail::EraseChain(bad, f.entries.data(), Destroy));
    bad = f.list;
    bad.end = reinterpret_cast<ChainEntry*>(reinterpret_cast<uintptr_t>(bad.end)-1);
    CHECK(!nmb::detail::EraseChain(bad, f.entries.data(), Destroy));
    CHECK(!nmb::detail::EraseChain(f.list, f.list.end, Destroy));
    CHECK(!nmb::detail::EraseChain(f.list, reinterpret_cast<ChainEntry*>(reinterpret_cast<uintptr_t>(f.list.begin)+1), Destroy));
    CHECK(!nmb::detail::EraseChain(f.list, f.entries.data(), nullptr));
    CHECK(!nmb::detail::EraseChain(f.list, nullptr, Destroy));
    CHECK(!nmb::detail::EraseChain(bad = {}, nullptr, Destroy));
    CHECK(destroyCalls == 0 && releaseCount == 0);
    CHECK(std::memcmp(before.data(), f.entries.data(), sizeof before) == 0);
}
void CallerIsolation() {
    const std::array<uintptr_t, 2> guards{0x100,0x200};
    int originals = 0, votes = 0;
    const auto original = [&] { ++originals; return 42; };
    const auto deny = [&](int result) { CHECK(result == 42); ++votes; return 0; };
    CHECK(nmb::detail::InvokeAuditedOriginal(0x100, guards, original, deny) == 0);
    CHECK(originals == 1 && votes == 1);
    CHECK(nmb::detail::InvokeAuditedOriginal(0x300, guards, original, deny) == 42);
    CHECK(originals == 2 && votes == 1);
    CHECK(nmb::detail::InvokeAuditedOriginal(0x200, guards, original, [&](int value) { ++votes; return value; }) == 42);
    CHECK(originals == 3 && votes == 2);
    CHECK(!nmb::detail::AuditedCaller(0, std::array<uintptr_t,1>{0}));
    CHECK(!nmb::detail::AuditedCaller(0x100, {}));
    int endCalls = 0, retirements = 0;
    nmb::detail::InvokeAuditedVoid(0x100, guards, [&] { ++endCalls; }, [&] { ++retirements; });
    CHECK(endCalls == 1 && retirements == 1);
    nmb::detail::InvokeAuditedVoid(0x300, guards, [&] { ++endCalls; }, [&] { ++retirements; });
    CHECK(endCalls == 2 && retirements == 1);
    // Two compatible requests must cause one owning mutation after OR reduction.
    Fixture f(3);
    uint32_t first = NMB_VOTE_DENY, second = NMB_VOTE_DENY;
    if ((first | second) & NMB_VOTE_DENY) CHECK(nmb::detail::EraseChain(f.list, f.entries.data()+1, Destroy));
    CHECK(releaseCount == 1 && f.list.end == f.entries.data()+2);
}
} // namespace
int main() {
    EraseAt(1,0); EraseAt(4,0); EraseAt(4,1); EraseAt(4,3);
    RejectInvalid(); CallerIsolation();
    std::printf("combat ownership/caller tests: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
