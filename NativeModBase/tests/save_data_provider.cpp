#include "../save_data_provider.h"

#include <cstdio>

namespace {
using namespace nmb::save_data;
int failures = 0, checks = 0;
void Check(bool ok, const char* text) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAIL %s\n", text);
        ++failures;
    }
}

nmb::Policies* registry = nullptr;
thread_local bool registering = false;
int __cdecl Register(NmbSaveDataLoad load, NmbSaveDataCapture capture, void* user) {
    return registering && registry->subscribe_save_data(load, capture, user);
}
uint32_t Dispatch(const char* id, const void* payload, uint32_t size) noexcept {
    nmb::EventScope scope(id);
    if (!scope) return 0;
    return registry->dispatch({sizeof(NmbEvent), size, id, 1, payload});
}

enum class Behavior { Keep, Replace, Delete, Throw, Mutate, BadAction, Oversize, NoVersion, UnexpectedSize };
struct Client {
    Provider* provider;
    Behavior behavior = Behavior::Keep;
    unsigned loads = 0, observations = 0, captures = 0;
    uint64_t generation = 0, snapshot = 0;
    uint32_t status = 0, version = 0;
    std::vector<uint8_t> payload, replacement;
};
void Inspect(Client& client, const NmbSaveDataRecord* record) {
    client.generation = record->world_generation;
    client.status = record->status;
    client.version = record->payload_version;
    client.payload.clear();
    const auto* data = static_cast<const uint8_t*>(record->payload);
    if (record->payload_size) client.payload.assign(data, data + record->payload_size);
    Check(client.provider->accept_load() == 0, "nested lifecycle entry refused");
    if (client.behavior == Behavior::Throw) throw 1;
    if (client.behavior == Behavior::Mutate) {
        if (record->payload_size) *const_cast<uint8_t*>(data) ^= 0xff;
        else const_cast<NmbSaveDataRecord*>(record)->status = 77;
    }
}
void __cdecl Load(const NmbSaveDataRecord* record, void* user) {
    auto& client = *static_cast<Client*>(user);
    ++client.loads;
    Check(!record->snapshot_id && record->world_generation, "load metadata");
    Inspect(client, record);
}
uint32_t __cdecl Observe(const NmbEvent* event, void* user) {
    auto& client = *static_cast<Client*>(user);
    ++client.observations;
    const auto& value = *static_cast<const NmbBeforeSaveJobs*>(event->payload);
    Check(value.world_generation == client.generation && value.snapshot_id &&
          value.snapshot_id != client.snapshot, "one fresh pre-job ID in loaded world");
    client.snapshot = value.snapshot_id;
    return NMB_VOTE_NONE;
}
uint32_t __cdecl Capture(const NmbSaveDataRecord* record, void* destination,
    uint32_t capacity, uint32_t* size, uint32_t* version, void* user) {
    auto& client = *static_cast<Client*>(user);
    ++client.captures;
    Check(client.snapshot == record->snapshot_id && client.generation == record->world_generation &&
          client.captures == client.observations, "matching observer preceded capture");
    Inspect(client, record);
    switch (client.behavior) {
    case Behavior::Keep: return NMB_SAVE_DATA_KEEP;
    case Behavior::Delete: return NMB_SAVE_DATA_DELETE;
    case Behavior::BadAction: return 100;
    case Behavior::Oversize: *size = capacity + 1; *version = 1; return NMB_SAVE_DATA_REPLACE;
    case Behavior::NoVersion: return NMB_SAVE_DATA_REPLACE;
    case Behavior::UnexpectedSize: *size = 1; return NMB_SAVE_DATA_DELETE;
    default:
        Check(capacity >= client.replacement.size(), "bounded output");
        std::copy(client.replacement.begin(), client.replacement.end(), static_cast<uint8_t*>(destination));
        *size = static_cast<uint32_t>(client.replacement.size());
        *version = 42;
        return NMB_SAVE_DATA_REPLACE;
    }
}
constexpr uint64_t ticket[] = {101}, pair[] = {101,102};
void Run(bool reversed) {
    std::vector<NmbCapability> caps;
    for (const char* id : {NMB_CAP_SAVE_DATA, NMB_CAP_BEFORE_SAVE_JOBS, "optional"})
        caps.push_back({sizeof(NmbCapability), NMB_CAP_PREPARED, id, 1, NMB_VOTE_NONE,
            NMB_EVIDENCE_OFFLINE, 0, "fixture"});
    nmb::Policies policies(caps);
    registry = &policies;
    Provider provider(policies, Dispatch);
    Client a{&provider}, b{&provider}, rejected{&provider};
    NmbSaveDataApiV1 extension{sizeof extension, NMB_SAVE_DATA_VERSION, Register};
    NmbApiWithSaveData api{};
    api.base.size = sizeof api;
    api.base.version = NMB_ABI_VERSION;
    api.save_data = &extension;
    const auto add = NmbGetSaveDataApi(&api.base)->register_callbacks;
    Check(!add(Load, Capture, &a), "no registration outside init");
    registering = true;
    Check(policies.begin("a") && add(Load, Capture, &rejected) && !add(Load, Capture, &a) &&
          !policies.finish(true) && !policies.size(), "duplicate callbacks roll back full registration");
    Check(policies.begin("broken") && policies.subscribe(NMB_CAP_BEFORE_SAVE_JOBS, Observe, &rejected) &&
          !add(nullptr, Capture, &rejected) && !policies.finish(true) && !policies.size(),
          "missing callback rolls back the subscriber");
    Check(policies.begin("wrong") && !policies.subscribe(NMB_CAP_SAVE_DATA, Observe, &rejected) &&
          !policies.finish(true), "save data cannot be registered as a vote");
    caps[0].state = NMB_CAP_UNAVAILABLE;
    Check(policies.begin("blocked") && !add(Load, Capture, &rejected) && !policies.finish(true),
          "no registration on an unavailable capability");
    caps[0].state = NMB_CAP_PREPARED;
    Check(policies.begin("pruned") && add(Load, Capture, &rejected) &&
          policies.subscribe("optional", Observe, &rejected) && policies.finish(true),
          "provisional registration");
    const auto subscribe = [&](const char* id, Client& client) {
        Check(policies.begin(id) && add(Load, Capture, &client) &&
              policies.subscribe(NMB_CAP_BEFORE_SAVE_JOBS, Observe, &client) &&
              policies.finish(true), "registered independent module");
    };
    if (reversed) { subscribe("b", b); subscribe("a", a); }
    else { subscribe("a", a); subscribe("b", b); }
    registering = false;
    caps.back().state = NMB_CAP_UNAVAILABLE;
    policies.reject_unavailable();
    Check(policies.size() == 4 && policies.wants(NMB_CAP_SAVE_DATA), "only affected module removed");
    policies.publish();
    Check(!provider.accept_load(), "no delivery before activation");
    nmb::deliveryEnabled.store(true);
    uint64_t wrongThread = 1;
    std::thread worker([&] { wrongThread = provider.accept_load(); });
    worker.join();
    Check(!wrongThread, "reject callback owner mismatch");

    const Records source{{"a",{7,{1,2}}}, {"b",{8,{}}}, {"absent",{9,{0xff}}}};
    std::vector<uint8_t> bytes;
    Check(Encode(source, bytes), "source field");
    const auto old = provider.accept_load();
    Check(provider.stage(old, FieldStatus::Present, bytes, ticket), "private pending data");
    const auto token = provider.accept_load();
    provider.abort_load(old);
    Check(!provider.consumed(old, 101, true) && !provider.commit(old) && !provider.commit(token),
          "superseded load and skipped reader cannot publish");
    Check(provider.stage(token, FieldStatus::Present, bytes, pair), "two required session tickets");
    bytes.back() ^= 1;
    Check(provider.consumed(token, 101, true) && !provider.commit(token) && !a.loads && !b.loads,
          "partial success is still private");
    a.behavior = Behavior::Mutate;
    Check(provider.consumed(token, 102, true) && provider.commit(token) && !provider.commit(token) &&
          a.loads == 1 && b.loads == 1 && a.generation == token && a.version == 7 &&
          b.status == NMB_SAVE_DATA_PRESENT && b.version == 8 && b.payload.empty() && policies.faults() == 1,
          "commit once, detect mutation and preserve present-empty distinction");
    b.behavior = Behavior::Replace;
    b.replacement = {33,44};
    auto request = provider.admit_save();
    const auto saved = provider.before_jobs(request);
    Records decoded, expected = source;
    expected["b"] = {42, b.replacement};
    Check(saved && saved->generation == token && saved->id == b.snapshot &&
          Decode(saved->bytes, decoded) && decoded == expected && policies.faults() == 2,
          "only valid edits persist, unloaded namespace and source bytes intact");
    Check(provider.before_jobs(request) == saved && b.observations == 1 && a.captures == 1,
          "ready snapshot reused without new delivery");
    auto nested = provider.admit_save();
    {
        nmb::EventScope alreadyObserving(NMB_CAP_BEFORE_SAVE_JOBS);
        Check(!provider.before_jobs(nested), "pre-job cycle cannot orphan a capture");
    }
    Check(!provider.before_jobs(nested) && b.observations == 1 && a.captures == 1,
          "no later retry of a failed snapshot");
    b.behavior = Behavior::Keep;
    for (auto behavior : {Behavior::Throw, Behavior::BadAction, Behavior::Oversize,
                          Behavior::NoVersion, Behavior::UnexpectedSize}) {
        a.behavior = behavior;
        auto candidate = provider.admit_save();
        const auto faults = policies.faults();
        const auto snapshot = provider.before_jobs(candidate);
        Check(snapshot && Decode(snapshot->bytes, decoded) && decoded == source &&
              policies.faults() == faults + 1, "failed capture retains only loaded data");
    }
    a.behavior = Behavior::Delete;
    auto deleted = provider.admit_save();
    const auto result = provider.before_jobs(deleted);
    expected = source;
    expected.erase("a");
    Check(result && Decode(result->bytes, decoded) && decoded == expected, "explicit namespace deletion");

    const auto canceled = provider.accept_load();
    Check(provider.stage(canceled, FieldStatus::Missing, {}, ticket), "fresh candidate");
    provider.abort_load(canceled);
    Check(!provider.consumed(canceled, 101, true) && !provider.commit(canceled), "abort discards candidate");
    constexpr uint64_t same[]{101, 101};
    const auto ambiguous = provider.accept_load();
    Check(!provider.stage(ambiguous, FieldStatus::Missing, {}, same) &&
          !provider.stage(ambiguous, FieldStatus::Missing, {}, ticket),
          "ambiguous ticket list discards the entire pending generation");
    const auto wrong = provider.accept_load();
    Check(provider.stage(wrong, FieldStatus::Missing, {}, ticket) && !provider.consumed(wrong, 102, true) &&
          !provider.consumed(wrong, 101, true), "unexpected queue entry invalidates the load");
    const auto failed = provider.accept_load();
    Check(provider.stage(failed, FieldStatus::Missing, {}, ticket) && !provider.consumed(failed, 101, false) &&
          !provider.consumed(failed, 101, true) && !provider.commit(failed), "negative start is terminal");
    const auto duplicate = provider.accept_load();
    Check(provider.stage(duplicate, FieldStatus::Missing, {}, pair) && provider.consumed(duplicate, 101, true) &&
          !provider.consumed(duplicate, 101, true) && !provider.consumed(duplicate, 102, true),
          "repeated success cannot replace another ticket");
    auto pendingSave = provider.admit_save();
    const auto fresh = provider.accept_load();
    a.behavior = Behavior::Keep;
    Check(provider.stage(fresh, FieldStatus::Missing, {}, ticket) && provider.consumed(fresh, 101, true) &&
          !provider.commit(fresh) && provider.retire(token) && provider.commit(fresh) &&
          !provider.retire(token) && a.status == NMB_SAVE_DATA_MISSING && !a.version && a.loads == 2,
          "old owner must retire, new world has no previous records");
    Check(!provider.before_jobs(pendingSave) && provider.before_jobs(request) == saved &&
          saved && Decode(saved->bytes, decoded) && decoded.at("b").version == 42,
          "cannot capture new world for old request, frozen old bytes survive");
    auto empty = provider.admit_save();
    auto snapshot = provider.before_jobs(empty);
    Check(snapshot && snapshot->field == FieldStatus::Missing && snapshot->bytes.empty(), "missing remains absent");

    bytes[3] = '2';
    const auto future = provider.accept_load();
    a.behavior = Behavior::Throw;
    Check(provider.stage(future, FieldStatus::Present, bytes, ticket) && provider.consumed(future, 101, true) &&
          provider.retire(fresh) && provider.commit(future) && b.status == NMB_SAVE_DATA_UNREADABLE &&
          b.payload.empty() && b.loads == 3, "future envelope reported even after subscriber exception");
    b.behavior = Behavior::Replace;
    auto opaque = provider.admit_save();
    snapshot = provider.before_jobs(opaque);
    Check(snapshot && snapshot->field == FieldStatus::Present && snapshot->bytes == bytes,
          "opaque unknown bytes survive attempts to edit");
    const auto invalid = provider.accept_load();
    Check(provider.stage(invalid, FieldStatus::Unreadable, {}, ticket) && provider.consumed(invalid, 101, true) &&
          provider.retire(future) && provider.commit(invalid), "unreadable field has no invented record");
    auto noBytes = provider.admit_save();
    snapshot = provider.before_jobs(noBytes);
    Check(snapshot && snapshot->field == FieldStatus::Unreadable && snapshot->bytes.empty(),
          "unrecoverable FileDB does not yield a replacement");

    Records full;
    for (size_t i = 0; i < MaxRecords; ++i) full.emplace(std::to_string(i), Record{1,{}});
    const auto large = provider.accept_load();
    a.behavior = Behavior::Replace;
    Check(Encode(full, bytes) && provider.stage(large, FieldStatus::Present, bytes, ticket) &&
          provider.consumed(large, 101, true) && provider.retire(invalid) && provider.commit(large),
          "maximum namespace count loads");
    auto overflow = provider.admit_save();
    snapshot = provider.before_jobs(overflow);
    Check(snapshot && snapshot->budget_rejected && snapshot->bytes == bytes,
          "aggregate overflow preserves previous envelope without an order winner");
    Check(!rejected.loads && !rejected.captures && !rejected.observations, "rejected code never invoked");
    nmb::deliveryEnabled.store(false);
    registry = nullptr;
}
}

int main() {
    Run(false);
    Run(true);
    std::printf("save provider: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
