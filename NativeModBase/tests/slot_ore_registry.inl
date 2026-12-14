// The fixture owns both hash tables and has exclusive access. Borrow the
// native lookup result only for pointer comparison within this call.
struct Registry {
    // Seven native category buckets begin at area +40, stride B8.
    alignas(16) std::array<unsigned char, 0x40 + 4 * 0xb8> prefix{};
    alignas(16) std::array<unsigned char, 0xc0> storage{};
    std::array<unsigned char, 0x300> suffix{};
    uint64_t queued[4]{};
    void (*bind)(void*,void*);
    void (*erase)(void*,uint64_t);
    void (*flush)(void*);
    void* (*find)(void*,uint64_t);
    MapFree release;
    Registry(const nmb_test::OfflineImage& image, bool steam, MapInit init, MapFree freeMap)
        : bind(reinterpret_cast<decltype(bind)>(image.base + (steam ? 0xc257e0 : 0xc21e40))),
          erase(reinterpret_cast<decltype(erase)>(image.base + (steam ? 0xc25840 : 0xc21ea0))),
          flush(reinterpret_cast<decltype(flush)>(image.base + (steam ? 0xc26660 : 0xc22cc0))),
          find(reinterpret_cast<decltype(find)>(image.base + (steam ? 0xc255f0 : 0xc21c50))),
          release(freeMap) {
        init(storage.data() + 0x18);
        init(storage.data() + 0x58);
        Put(storage.data(), 0x98, queued + 0);
        Put(storage.data(), 0xa0, queued + 0);
        Put(storage.data(), 0xa8, queued + 4);
    }
    Registry(const Registry&) = delete;
    ~Registry() {
        release(storage.data() + 0x58);
        release(storage.data() + 0x18);
    }
    void* effective() { return find(storage.data(), oid); }
};
static_assert(offsetof(Registry, storage) == 0x320);
Registry* activeRegistry{};
void SelectArea(Registry*);
void* destroyed{};
void* recycled{};
bool clearing{};
Owner destroyingOwner{};
void CheckRevoked(void* target) {
    auto lifetime = registry::Scope::match(activeRegistry->storage.data());
    CHECK(lifetime && !lifetime->resolve(visitor->session.get(), oid, target).incarnation);
    CHECK(!visitor->session->installed({visitor->key, latest}, latest));
    CHECK(!visitor->session->freeze(destroyingOwner));
}
void ObserveDestroy(void* target, uint32_t flags) {
    CHECK(clearing ? flags == 1 && !activeRegistry->effective() :
        flags == 0 && activeRegistry->effective() == target);
    CheckRevoked(target);
    destroyed = target;
    Put(target, 0x28, uint64_t{0});
    Put(target, 8, uint32_t{0});
}
void ObserveRecycle(void* target) {
    CHECK(target == destroyed && (clearing ? !activeRegistry->effective() : activeRegistry->effective() == target));
    CheckRevoked(target);
    recycled = target;
}

void RegistryTransitions(const nmb_test::OfflineImage& image, bool steam, Visitor& state,
                         capture::Change change, Owner owner, registry::Scope& lifetime) {
    auto& r = *activeRegistry;
    auto* storage = r.storage.data();
    auto* originalObject = state.object;
    alignas(16) std::array<unsigned char, 0x60> other{};
    std::memcpy(other.data(), originalObject, other.size());
    destroyingOwner = owner;
    const auto old = state.key;
    CHECK(old.incarnation && lifetime.resolve(state.session.get(), oid, originalObject).incarnation == old.incarnation);
    CHECK(!lifetime.resolve(nullptr, oid, originalObject).incarnation);
    CHECK(!lifetime.resolve(state.session.get(), oid ^ (1ull << 40), originalObject).incarnation);
    const auto previous = state.session->freeze(owner);
    CHECK(previous && previous->at(oid).current == latest);
    CHECK(r.effective() == originalObject);
    {
        auto wrong = std::make_shared<Session>(Owner{79,80,81});
        registry::Scope duplicate(storage, wrong);
        CHECK(!duplicate && !duplicate.resolve(wrong.get(), oid, originalObject).incarnation);
        CHECK(lifetime.resolve(state.session.get(), oid, originalObject).incarnation == old.incarnation);
    }

    storage[0xb1] = 1;
    r.bind(storage, other.data());
    CHECK(r.effective() == originalObject);
    CHECK(lifetime.resolve(state.session.get(), oid, originalObject).incarnation == old.incarnation);
    CHECK(!lifetime.resolve(state.session.get(), oid, other.data()).incarnation);
    state.object = other.data();
    CHECK(Guard(change, state.object, original, variation, uint8_t{0}));
    CHECK(Get<uint32_t>(state.object, 8) == original);
    CHECK(state.session->freeze(owner) == previous);
    storage[0xb1] = 0;
    r.flush(storage);
    CHECK(r.effective() == other.data());
    state.key = lifetime.resolve(state.session.get(), oid, other.data());
    CHECK(state.key.incarnation && state.key.incarnation != old.incarnation);
    CHECK(!state.session->installed({old, modOre}, modOre));
    CHECK(state.session->freeze(owner) == Choices{});

    // Null primary shadows a new deferred binding. The queued erase runs
    // after promotion and destroys the promoted object for this same key.
    CHECK(InstallTestThunk(image, steam ? 0xc0e200 : 0xc0a860, ObserveDestroy));
    CHECK(InstallTestThunk(image, steam ? 0xca4f50 : 0xca15b0, ObserveRecycle));
    if (failed) return;
    storage[0xb2] = 1;
    r.erase(storage, oid);
    CHECK(!r.effective() && r.queued[0] == oid);
    CHECK(!state.session->installed({state.key, latest}, latest));
    CHECK(!lifetime.resolve(state.session.get(), oid, other.data()).incarnation);
    r.bind(storage, originalObject);
    CHECK(!r.effective());
    storage[0xb2] = 0;
    r.flush(storage);
    CHECK(destroyed == originalObject && recycled == originalObject);
    CHECK(!r.effective() && Get<void*>(storage, 0xa0) == r.queued);
    CHECK(!Get<uint64_t>(storage, 0x28) && !Get<uint64_t>(storage, 0x68));

    Put(originalObject, 0x28, oid);
    storage[0xb0] = 1;
    r.bind(storage, originalObject);
    storage[0xb0] = 0;
    CHECK(!r.effective());
    r.bind(storage, originalObject);
    CHECK(r.effective() == originalObject);
    const auto fresh = lifetime.resolve(state.session.get(), oid, originalObject);
    CHECK(fresh.incarnation && fresh.incarnation != state.key.incarnation);
    CHECK(fresh.incarnation != old.incarnation && !state.session->installed({old, latest}, latest));
    CHECK(state.session->freeze(owner) == Choices{});
    state.object = originalObject;
    state.key = fresh;

    // A real owning erase must revoke the choice before either service
    // sees the object, even though find still returns it at both calls.
    Put(originalObject, 8, original);
    const auto prime = [&] {
        auto m = state.session->materialize(state.key, original, false, original, [](auto) { return true; });
        CHECK(m && m->target == original);
        CHECK(Guard(change, state.object, latest, variation, uint8_t{0}));
        CHECK(state.session->freeze(owner) == previous);
    };
    prime();
    const auto sites = steam ? registry::Steam : registry::Ubisoft;
    auto erase = reinterpret_cast<registry::Remove>(image.base + sites.erase);
    destroyed = recycled = nullptr;
    CHECK(Guard(erase, storage, oid));
    CHECK(destroyed == originalObject && recycled == originalObject && !r.effective());
    CHECK(state.session->freeze(owner) == Choices{});
    Put(originalObject, 0x28, oid);
    Put(originalObject, 8, original);
    // Handoff is serial. No game memory is touched on this thread until join.
    std::thread worker([&] { r.bind(storage, originalObject); });
    worker.join();
    state.key = lifetime.resolve(state.session.get(), oid, originalObject);
    CHECK(state.key.incarnation && state.key.incarnation != fresh.incarnation);
    prime();

    // Direct overwrite can reuse even the same address without a prior
    // removal notification. Never let the previous token write through.
    const auto previousKey = state.key;
    r.bind(storage, originalObject);
    state.key = lifetime.resolve(state.session.get(), oid, originalObject);
    CHECK(state.key.incarnation && state.key.incarnation != previousKey.incarnation);
    CHECK(!state.session->installed({previousKey, latest}, latest));
    CHECK(state.session->freeze(owner) == Choices{});
    Put(originalObject, 8, original);
    prime();
    clearing = true;
    destroyed = recycled = nullptr;
    CHECK(Guard(reinterpret_cast<registry::Visit>(image.base + sites.clear), storage));
    clearing = false;
    CHECK(destroyed == originalObject && recycled == originalObject && !r.effective());
    CHECK(!state.session->freeze(owner) && !state.session->bind(oid).incarnation);
}

// Reuse a bucket address after the previous host owner has gone. Hold the
// old host handle across the reuse and inject overlap only into host state.
// There are no concurrent reads/writes of the native hash tables here.
void RegistryHandoff(const nmb_test::OfflineImage& image, bool steam, MapInit init, MapFree release) {
    Registry table(image, steam, init, release);
    auto* storage = table.storage.data();
    alignas(16) std::array<unsigned char, 0x60> obj{};
    Put(obj.data(), 0x28, oid);
    const Owner first{301,302,303}, second{401,402,403};
    auto prior = std::make_shared<Session>(first);
    std::shared_ptr<registry::Tracker> retained;
    {
        registry::Scope owner(storage, prior);
        CHECK(owner && prior->publish(first));
        retained = registry::Scope::match(storage);
        CHECK(retained && retained->begin(true));
        CHECK(!prior->freeze(first));
        bool accepted = false;
        std::thread conflict([&] { accepted = retained->revoke(oid); });
        conflict.join();
        CHECK(!accepted && !prior->bind(oid).incarnation);
        retained->flushed();
        CHECK(!prior->freeze(first));
    }
    CHECK(!registry::Scope::match(storage));
    auto next = std::make_shared<Session>(second);
    {
        registry::Scope owner(storage, next);
        CHECK(owner && next->publish(second));
        table.bind(storage, obj.data());
        CHECK(owner.resolve(next.get(), oid, obj.data()).incarnation);
        CHECK(!retained->resolve(prior.get(), oid, obj.data()).incarnation);
        CHECK(!retained->begin(false) && next->freeze(second) == Choices{});
    }
    CHECK(!next->freeze(second));
    registry::Scope tooLate(storage, std::make_shared<Session>(first));
    CHECK(!tooLate && !registry::Scope::match(storage));
}
