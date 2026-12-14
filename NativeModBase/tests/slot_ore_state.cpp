#include "slot_ore_filedb.h"
#include "slot_ore_load.h"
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
    const Choices choices{{first, {original, mod_ore}}, {second, {original, renewed}}};
    const auto bytes = EncodeChoices(choices);
    check(bytes && DecodeChoices(*bytes, allocated) == choices, "bounded choice records");
    if (!bytes) return 1;
    auto malformed = *bytes;
    for (size_t i = 0; i < bytes->size(); ++i)
        check(!DecodeChoices(std::span(*bytes).first(i), allocated), "reject truncation");
    malformed[3] = 2;
    check(!DecodeChoices(malformed, allocated), "unknown version");
    malformed = *bytes;
    std::copy_n(malformed.begin() + 8, 8, malformed.begin() + 24);
    check(!DecodeChoices(malformed, allocated), "duplicate OID");
    check(DecodeChoices(*bytes, {{first, renewed}}) == Choices{}, "different allocation for same OID");
    check(!EncodeChoices({{first, {original, original}}}), "reject redundant overrides");

    std::vector<uint8_t> ledger;
    for (const uint32_t word : {0u, 42u, 8u, 0x8000u, static_cast<uint32_t>(first),
        static_cast<uint32_t>(first >> 32), 4u, 0x8000u, original, 0u, 0u, 0u})
        nmb::save_data::AppendWord(ledger, word);
    check(WrittenLedger(ledger, 42) == OreBySlot{{first, original}}, "exact anonymous map pair");
    for (const auto offset : {12, 28, 36}) {
        auto wrong = ledger;
        wrong[offset] = 1;
        check(!WrittenLedger(wrong, 42), "reject named columns or nonzero padding");
    }
    auto repeated = ledger;
    repeated.insert(repeated.end(), ledger.begin(), ledger.end());
    check(!FindLedger(repeated, 42, false), "ambiguous allocation group");
    check(!FindLedger(ledger, 42, true), "missing parent terminator");
    const Owner owner{3, 4, 5}, replaced{6, 4, 5};
    Session early(owner, choices);
    const auto earlyKey = early.bind(first);
    check(!early.installed({earlyKey, renewed}, renewed), "unqualified pre-replay store ignored");
    check(early.installed({earlyKey, renewed}, renewed, true), "qualified pre-replay edit");
    check(early.publish(owner) && !early.freeze(owner), "unjoined edit cannot export stale data");
    auto selected = early.materialize(earlyKey, original, false, renewed, [](auto) { return true; });
    const auto joined = early.freeze(owner);
    check(selected && selected->target == renewed && joined &&
          joined->contains(first) && joined->at(first).current == renewed,
          "confirmed edit precedes equal-GUID replay");
    Session firstGrant(owner, choices);
    auto grantKey = firstGrant.bind(first);
    check(firstGrant.installed({grantKey, renewed}, renewed, true), "early input before first allocation");
    selected = firstGrant.materialize(grantKey, original, true, renewed, [](auto) { return true; });
    check(selected && selected->target == original && firstGrant.publish(owner) &&
          firstGrant.freeze(owner) == Choices({{second, {original, renewed}}}),
          "weighted first allocation wins even without a store");
    Session rejected(owner, choices);
    auto rejectedKey = rejected.bind(first);
    check(rejected.installed({rejectedKey, renewed}, renewed, true), "early input for invalid target");
    selected = rejected.materialize(rejectedKey, original, false, renewed, [](auto) { return false; });
    check(selected && selected->target == original, "early edit still requires asset compatibility");
    check(rejected.publish(owner) && rejected.freeze(owner) == Choices({{second, {original, renewed}}}),
          "incompatible edit cannot resurrect older staged data");
    Session changed(owner, choices);
    const auto changedKey = changed.bind(first);
    check(changed.installed({changedKey, renewed}, renewed, true) &&
          !changed.materialize(changedKey, original, false, mod_ore, [](auto) { return true; }) &&
          changed.publish(owner) && changed.freeze(owner) == Choices({{second, {original, renewed}}}),
          "unobserved overwrite cannot replay a stale edit");
    Session pending(owner, choices);
    const auto slot = pending.bind(first);
    const auto initial = pending.materialize(slot, original, false, mod_ore, [](auto) { return true; });
    check(initial && initial->target == mod_ore, "concrete placeholder matching a saved target");
    check(!pending.publish(replaced) && !pending.snapshot(owner, allocated), "private before exact commit");
    check(pending.publish(owner) && !pending.publish(owner), "single positive commit");
    check(!pending.snapshot(replaced, allocated), "same node in different request");
    check(pending.snapshot(owner, allocated) == choices, "unconfirmed restoration keeps private choice");
    check(!pending.installed({slot, original}, renewed), "different effective result");
    check(pending.installed({slot, mod_ore}, mod_ore), "confirmed same GUID");
    check(pending.beginRegistryChange() && !pending.beginRegistryChange(), "one registry transition at a time");
    check(!pending.freeze(owner) && !pending.installed({slot, renewed}, renewed) &&
          !pending.materialize(slot, original, false, mod_ore, [](auto) { return true; }),
          "no export, capture or replay during native promotion");
    pending.endRegistryChange();
    check(pending.freeze(owner) == choices, "completed barrier preserves unrelated choices");
    const auto nested = pending.materialize(slot, original, false, mod_ore, [&](auto) {
        pending.installed({slot, renewed}, renewed);
        return true;
    });
    check(!nested, "nested change invalidates a decision in progress");
    const auto rebound = pending.bind(first);
    pending.unbind(slot);
    check(!pending.installed({slot, renewed}, renewed), "late event after reuse");
    const auto missing = pending.materialize(rebound, original, false, renewed, [](auto) { return true; });
    check(missing && missing->target == original, "replacement cannot inherit retired ore");
    check(pending.installed({rebound, original}, original), "new owner retained after old erase");
    check(pending.snapshot(owner, {{first, original}}) == Choices{}, "reset to original");
    pending.retire();
    check(!pending.installed({rebound, renewed}, renewed) && !pending.snapshot(owner, allocated),
          "no observation or export after teardown");
    Session abort(owner, choices);
    abort.retire();
    check(!abort.publish(owner) && !abort.bind(first).incarnation, "aborted preparation is terminal");
    const LoadKey request{owner, 91, 180025};
    for (auto wrong : {LoadKey{replaced, 91, 180025}, LoadKey{{3, 5, 5}, 91, 180025},
                       LoadKey{{3, 4, 6}, 91, 180025}, LoadKey{owner, 92, 180025},
                       LoadKey{owner, 91, 180023}}) {
        PendingLoad ticket(request);
        check(ticket.complete(request, true, choices) && !ticket.enter(wrong) &&
              !ticket.enter(request), "mismatched load join is terminal");
    }
    PendingLoad failedWorker(request), skipped(request), completed(request), duplicate(request);
    check(!failedWorker.complete(request, false, choices) && !failedWorker.enter(request),
          "no load after failed worker");
    check(!skipped.complete(request, true, {}) && !skipped.enter(request), "no load after skipped parse");
    check(duplicate.complete(request, true, choices), "first result");
    auto held = duplicate.enter(request);
    check(held && !duplicate.complete(request, true, choices) && !held->bind(first).incarnation,
          "duplicate result retires outstanding private handoff");
    {
        PendingLoad cancelled(request);
        check(cancelled.complete(request, true, choices), "stage before destruction");
        held = cancelled.enter(request);
    }
    check(held && !held->bind(first).incarnation, "queue destruction revokes candidate");
    check(completed.complete(request, true, Choices{}), "valid missing attribute");
    held = completed.enter(request);
    check(held && !held->freeze(owner) && completed.publish(request) && !completed.publish(request),
          "private until matched publication");
    completed.abort();
    check(held && held->freeze(owner) == Choices{}, "published lifetime leaves the queue");
    return failures ? 1 : 0;
}
