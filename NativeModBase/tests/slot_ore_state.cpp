#include "slot_ore_state.h"
#include <cstdio>

int main() {
    using namespace nmb::slot_ore;
    unsigned failures = 0;
    const auto check = [&](bool passed, const char* message) {
        if (!passed) {
            std::fprintf(stderr, "%s\n", message);
            ++failures;
        }
    };

    constexpr uint64_t first = 0x8000001000000042;
    constexpr uint64_t second = 0x8000002000000042;
    constexpr uint64_t unrelated = 0x8000003000000042;
    constexpr uint32_t original = 1372;
    constexpr uint32_t mod_ore = 1900000000;
    constexpr uint32_t renewed = 1900000001;
    const OreBySlot allocated{{first, original}, {second, original}};
    const OreBySlot previous{{first, mod_ore}, {unrelated, renewed}};

    check(ValidateLoadedRows(allocated, {}) == OreBySlot{}, "old or empty field");
    const Entry duplicates[]{{first, mod_ore}, {first, renewed}};
    check(!ValidateLoadedRows(allocated, duplicates), "ambiguous duplicate row rejected");
    const Entry zero_guid[]{{first, 0}};
    check(!ValidateLoadedRows(allocated, zero_guid), "zero GUID row rejected");
    const Entry stale[]{{unrelated, mod_ore}, {first, original}, {second, renewed}};
    check(ValidateLoadedRows(allocated, stale) == OreBySlot{{second, renewed}},
          "stale and redundant rows discarded");

    auto snapshot = BuildSnapshot(allocated, {{second, renewed}}, previous);
    check(snapshot == OreBySlot{{first, mod_ore}, {second, renewed}},
          "successful observation merges; missing observation preserves previous");
    check(previous == OreBySlot{{first, mod_ore}, {unrelated, renewed}},
          "discarding a failed save candidate leaves previous state intact");

    const Entry loaded[]{{first, mod_ore}, {second, renewed}};
    const auto round_trip = ValidateLoadedRows(allocated, loaded);
    check(round_trip == snapshot, "round trip uses full object IDs");
    snapshot = BuildSnapshot(allocated, {{first, renewed}, {second, original}}, snapshot);
    check(snapshot == OreBySlot{{first, renewed}}, "repeated change and change back");
    check(BuildSnapshot(allocated, {}, {}) == OreBySlot{},
          "another session reusing the same OIDs has no previous state");

    OreBySlot first_live{{first, mod_ore}}, second_live{{first, renewed}};
    const OreBySlot empty;
    const SessionSaveInput inputs[]{{11, allocated, first_live, empty},
                                    {12, allocated, second_live, empty}};
    const auto frozen = BuildSaveSnapshot(inputs);
    first_live[first] = renewed;
    second_live.clear();
    check(frozen && frozen->size() == 2 && frozen->at(11) == OreBySlot{{first, mod_ore}}
        && frozen->at(12) == OreBySlot{{first, renewed}},
        "one value snapshot isolates workers from later mutations and reused object IDs");
    const auto next_save = BuildSaveSnapshot(inputs);
    check(next_save && next_save->at(11) == OreBySlot{{first, renewed}} && next_save->at(12).empty(),
          "a new save uses its own capture");
    const SessionSaveInput duplicates_in_job[]{inputs[0], inputs[0]};
    const SessionSaveInput no_generation[]{{0, allocated, first_live, empty}};
    check(!BuildSaveSnapshot(duplicates_in_job) && !BuildSaveSnapshot(no_generation),
          "no ambiguous or unknown session generation can enter a save snapshot");

    check(MaterializationGuid(Materialization::Initial, original, mod_ore, {}) == mod_ore,
          "initial restoration uses saved ore instead of placeholder");
    check(MaterializationGuid(Materialization::Initial, original, {}, {}) == original,
          "missing or invalid mod asset uses original");
    check(MaterializationGuid(Materialization::ExistingDuringActivation, original, mod_ore, renewed) == renewed,
          "entitlement activation uses valid unsaved current ore");
    check(MaterializationGuid(Materialization::Outside, original, mod_ore, renewed) == original,
          "unscoped call preserves original GUID");
    check(allocated == OreBySlot{{first, original}, {second, original}}, "quota ledger unchanged");
    return failures ? 1 : 0;
}
