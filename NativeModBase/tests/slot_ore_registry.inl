// The fixture owns both hash tables and has exclusive access. Borrow the
// native lookup result only for pointer comparison within this call.
struct Registry {
    alignas(16) std::array<unsigned char, 0xc0> storage{};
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
Registry* activeRegistry{};
void* destroyed{};
void* recycled{};
void ObserveDestroy(void* target, uint32_t flags) {
    CHECK(flags == 0 && activeRegistry->effective() == target);
    destroyed = target;
    Put(target, 0x28, uint64_t{0});
    Put(target, 8, uint32_t{0});
}
void ObserveRecycle(void* target) {
    CHECK(target == destroyed && activeRegistry->effective() == target);
    recycled = target;
}

void RegistryTransitions(const nmb_test::OfflineImage& image, bool steam, Visitor& state,
                         capture::Change change, Owner owner) {
    auto& r = *activeRegistry;
    auto* storage = r.storage.data();
    auto* originalObject = state.object;
    alignas(16) std::array<unsigned char, 0x60> other{};
    std::memcpy(other.data(), originalObject, other.size());
    const auto old = state.key;
    const auto previous = state.session->freeze(owner);
    CHECK(previous && previous->at(oid).current == latest);
    CHECK(r.effective() == originalObject);

    storage[0xb1] = 1;
    r.bind(storage, other.data());
    CHECK(r.effective() == originalObject);
    state.object = other.data();
    CHECK(Guard(change, state.object, original, variation, uint8_t{0}));
    CHECK(Get<uint32_t>(state.object, 8) == original);
    CHECK(state.session->freeze(owner) == previous);
    storage[0xb1] = 0;
    r.flush(storage);
    CHECK(r.effective() == other.data());
    state.key = state.session->bind(oid);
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
    state.session->unbind(state.key);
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
    const auto fresh = state.session->bind(oid);
    CHECK(fresh.incarnation != old.incarnation && !state.session->installed({old, latest}, latest));
    CHECK(state.session->freeze(owner) == Choices{});
    state.object = originalObject;
}
