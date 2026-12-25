// Exercises the audited FileDB primitives, named slot maps and native blob
// finalization/read on fixture-owned storage. The whole-game archive is outside scope.
#include "offline_image.h"
#include "../profiles.h"
#include "../slot_ore_filedb.h"
#include "../slot_ore_load.h"
#include "../slot_ore_capture.h"
#include "../slot_ore_registry.h"
#include "../slot_ore_world.h"
#include "../slot_ore_mode.h"
#include "../session_data.h"
#include "../slot_ore_assets.h"
#include "../slot_ore_archive.h"
#include "../hook_diagnostics.h"
#include <MinHook.h>
#include <intrin.h>
#include "../save_data_filedb.h"
#include "../save_data_writer.h"
#include "../enum_archive_world.h"
#include "../save_data_provider.h"
#include <Windows.h>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <utility>
#include <thread>
#include <chrono>

namespace {
int checks=0, failed=0;
#define CHECK(expr) do { ++checks; if(!(expr)) { ++failed; std::printf("FAIL %u: %s\n", __LINE__, #expr); } } while(false)

template<class Value> void Put(void* to, size_t offset, const Value& value) {
    std::memcpy(static_cast<unsigned char*>(to) + offset, &value, sizeof(value));
}
template<class Value> Value Get(const void* from, size_t offset) {
    Value value;
    std::memcpy(&value, static_cast<const unsigned char*>(from) + offset, sizeof(value));
    return value;
}
struct Record {
    unsigned char pad[8]{};
    Record* next{};
    unsigned char* atom{};
    Record* child{};
    void* unused{};
    uint32_t count{};
};
static_assert(offsetof(Record, count) == 0x28);
static_assert(offsetof(Record, atom) == 0x10);
static_assert(offsetof(Record, child) == 0x18);
struct Frame { Record* parent; Record* cursor; };
static_assert(sizeof(Frame)==16);
struct Vector { unsigned char* begin; unsigned char* end; unsigned char* cap; };
using Find = void*(*)(void*,uint16_t);
using Open = bool(*)(void*,uint16_t);
using Close = void(*)(void*);
using Emit = void(*)(void*,uint16_t,uint32_t,const void*);
using Header = void(*)(void*,uint16_t,uint32_t);
unsigned fault = 0;
template <class Fn, class... Args>
bool Guard(Fn fn, Args... args) {
    __try { fn(args...); return true; }
    __except(fault=GetExceptionCode(),EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void Audit(const nmb_test::OfflineImage& image) {
    const auto find=reinterpret_cast<Find>(image.base + 0x09c2d0);
    const auto open=reinterpret_cast<Open>(image.base + 0x09c350);
    const auto close=reinterpret_cast<Close>(image.base + 0x09c440);
    const auto emit=reinterpret_cast<Emit>(image.base + 0x098810);
    const auto header=reinterpret_cast<Header>(image.base + 0x0987a0);
    const auto end=reinterpret_cast<Close>(image.base + 0x098ec0);
    constexpr uint16_t origId=101, extraId=659, activeId=104, oidId=201, assetId=202;
    constexpr uint64_t oid=0x80e0012312345678ull;
    constexpr uint32_t extraOre=1372, baselineOre=1387;
    alignas(16) std::array<unsigned char,0xa0> writer{};
    alignas(16) std::array<unsigned char,256> payload;
    payload.fill(0xa7);
    Vector vector{payload.data(),payload.data()+payload.size(),payload.data()+payload.size()};
    Put(writer.data(),0x58,&vector);
    Put(writer.data(),0x78,1u); // Existing outer scope is supplied by the harness.
    for(const auto& item: std::array<std::pair<uint16_t,uint32_t>,2>{{{origId,baselineOre},{extraId,extraOre}}}) {
        // Dictionary key selection and scope entry counters are supplied by the harness.
        const auto oldDepth=Get<uint32_t>(writer.data(),0x78);
        Put(writer.data(),0x78,oldDepth+1);
        CHECK(Guard(header,writer.data(),item.first,0u));
        CHECK(Guard(emit,writer.data(),oidId,8u,&oid));
        CHECK(Guard(emit,writer.data(),assetId,4u,&item.second));
        CHECK(Guard(end,writer.data()));
        CHECK(Get<uint32_t>(writer.data(),0x78)==oldDepth);
    }
    const size_t moduleRow=48;
    CHECK(Get<uint32_t>(writer.data(),0x70)==2*moduleRow);
    CHECK(Get<uint16_t>(payload.data(),4)==origId);
    CHECK(Get<uint16_t>(payload.data(),moduleRow+4)==extraId);
    CHECK(Get<uint32_t>(payload.data(),moduleRow+8)==8);
    CHECK(Get<uint64_t>(payload.data(),moduleRow+16)==oid);
    CHECK(Get<uint32_t>(payload.data(),moduleRow+24)==4);
    CHECK(Get<uint32_t>(payload.data(),moduleRow+32)==extraOre);
    CHECK(Get<uint32_t>(payload.data(),moduleRow+36)==0); // Padding is explicit.
    CHECK(Get<uint64_t>(payload.data(),moduleRow+40)==0); // Group terminator.
    CHECK(payload[2*moduleRow]==0xa7);
    if(failed) { std::printf("native fault=%08x\n",fault); return; }

    Record original{}, extension{}, active{}, top{}, oriKey{}, oriValue{}, extKey{}, extValue{};
    alignas(16) std::array<unsigned char,8> activeAtom{};
    Put(activeAtom.data(),4,activeId);
    original={ {}, &extension,payload.data(),&oriKey,nullptr,2 };
    extension={ {}, &active,payload.data()+moduleRow,&extKey,nullptr,2 };
    active={ {}, nullptr,activeAtom.data(),nullptr,nullptr,0 };
    oriKey={ {}, &oriValue,payload.data()+8 };
    oriValue={ {}, nullptr,payload.data()+24 };
    extKey={ {}, &extValue,payload.data()+moduleRow+8 };
    extValue={ {}, nullptr,payload.data()+moduleRow+24 };
    top.child=&original; top.count=3;
    alignas(16) std::array<unsigned char,0xa0> reader{};
    Frame frames[5]{{&top,nullptr}};
    Put(reader.data(),0x40,uint8_t{1});
    Put(reader.data(),0x88,frames+0);
    Put(reader.data(),0x90,frames+1);
    Put(reader.data(),0x98,frames+5);
    Put(reader.data(),0x78,1u);
    const auto assertField=[&](uint16_t id,uint32_t expected) {
        CHECK(open(reader.data(),id));
        CHECK(Get<Frame*>(reader.data(),0x90)==frames+2);
        CHECK(Get<uint32_t>(reader.data(),0x78)==2);
        const auto* key=find(reader.data(),oidId);
        CHECK(key!=nullptr);
        if(key) {
            CHECK(Get<uint32_t>(key,0)==8);
            CHECK(Get<uint64_t>(key,8)==oid);
        }
        const auto* val=find(reader.data(),assetId);
        CHECK(val!=nullptr);
        if(val) {
            CHECK(Get<uint32_t>(val,0)==4);
            CHECK(Get<uint32_t>(val,8)==expected);
        }
        close(reader.data());
        CHECK(Get<Frame*>(reader.data(),0x90)==frames+1);
        CHECK(Get<uint32_t>(reader.data(),0x78)==1);
    };
    assertField(origId,baselineOre);
    CHECK(open(reader.data(),activeId)); // Legacy reads following known sibling through the extra child.
    close(reader.data());
    assertField(extraId,extraOre); // Reader wraps cursor and still sees the extra child.
    CHECK(!open(reader.data(),651)); // An absent name never changes open depth.
    CHECK(Get<Frame*>(reader.data(),0x90)==frames+1);
    CHECK(Get<uint32_t>(reader.data(),0x78)==1);
    original.next=&active;
    top.count=2; frames[0].cursor=nullptr;
    CHECK(!open(reader.data(),extraId)); // Old format omits the extension.
    assertField(origId,baselineOre);
    CHECK(open(reader.data(),activeId));
    close(reader.data());
}

// The wrapper test runs original dictionary and map code. Only allocation and
// deallocation are redirected, within the already verified private image.
HANDLE scratchHeap=nullptr;
size_t allocCount=0, freeCount=0;
struct ScratchArena {
    ScratchArena() { scratchHeap=HeapCreate(0,0,0); }
    ~ScratchArena() {
        if (scratchHeap) HeapDestroy(scratchHeap);
        scratchHeap=nullptr;
    }
};
void* HostAlloc(size_t bytes) {
    ++allocCount;
    return HeapAlloc(scratchHeap,HEAP_ZERO_MEMORY,bytes);
}
void HostFree(void* pointer) {
    if (pointer && HeapFree(scratchHeap,0,pointer)) ++freeCount;
}
template<class Fn> bool InstallTestThunk(const nmb_test::OfflineImage& image,size_t rva,Fn target) {
    const auto to=reinterpret_cast<uint64_t>(target);
    unsigned char jump[]{0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xe0};
    if (!image.Contains(rva,sizeof jump)) return false;
    std::memcpy(jump+2,&to,sizeof to);
    void* const address=image.base+rva;
    DWORD protection=0, changed=0;
    if (!VirtualProtect(address,sizeof jump,PAGE_READWRITE,&protection)) return false;
    std::memcpy(address,jump,sizeof jump);
    return VirtualProtect(address,sizeof jump,protection,&changed) &&
        FlushInstructionCache(GetCurrentProcess(),address,sizeof jump);
}

struct LoadHandoff {
    void* node{};
    uint32_t descriptor{};
    uint32_t calls{};
};
LoadHandoff observedHandoff;

void ObserveInitAfterLoad(void* node, uint32_t descriptor) {
    observedHandoff = {node, descriptor, observedHandoff.calls + 1};
}

void LoaderHandoffAudit(const nmb_test::OfflineImage& image, bool steam) {
    const size_t finish = steam ? 0x731270 : 0x72d9b0;
    const size_t init = steam ? 0x731470 : 0x72dbb0;
    const size_t logFlag = steam ? 0x62bc2b0 : 0x62b6fc8;
    const bool ready = image.Contains(finish, init - finish) &&
        image.Contains(logFlag, 1) && image.base[logFlag] == 0 &&
        InstallTestThunk(image, init, ObserveInitAfterLoad);
    CHECK(ready);
    if (!ready) return;

    const auto finishLoading = reinterpret_cast<void(*)(void*)>(image.base + finish);
    alignas(8) std::array<unsigned char, 0x80> loader{};
    std::array<unsigned char, 0x10> descriptorRecord{};
    constexpr uint32_t descriptor = 0xff012345;
    Put(descriptorRecord.data(), 8, descriptor);
    void* entryA = descriptorRecord.data();
    void* entryB = descriptorRecord.data();
    void* entries[4]{&entryA, nullptr, nullptr, &entryB};
    Put(loader.data(), 0x4c, uint32_t{13});
    observedHandoff = {};

    // Failed worker must not attempt to read an empty queue.
    CHECK(Guard(finishLoading, loader.data()));
    CHECK(observedHandoff.calls == 0);
    CHECK(Get<uint32_t>(loader.data(), 0x4c) == 13);

    Put(loader.data(), 0x68, entries + 0);
    Put(loader.data(), 0x78, uint64_t{3});
    Put(loader.data(), 0x48, uint8_t{1});
    Put(loader.data(), 0x70, uint64_t{4});
    CHECK(Guard(finishLoading, loader.data()));
    CHECK(observedHandoff.calls == 1);
    CHECK(observedHandoff.node == &entryB);
    CHECK(observedHandoff.descriptor == descriptor);
    // A no-effect Init still advances the loader. State 14 is not a world-success test.
    CHECK(Get<uint32_t>(loader.data(), 0x4c) == 14);

    Put(loader.data(), 0x4c, uint32_t{13});
    Put(loader.data(), 0x70, uint64_t{5}); // wraps to the next node with the same descriptor
    CHECK(Guard(finishLoading, loader.data()));
    CHECK(observedHandoff.calls == 2);
    CHECK(observedHandoff.node == &entryA);
    CHECK(observedHandoff.descriptor == descriptor);
}

using MapInit = void*(*)(void*);
using MapFree = void(*)(void*);
using DictInit = void*(*)(void*,uint16_t);
using Insert = void*(*)(void*,void*,const uint64_t*);
using Codec = void(*)(void*,const char*,void*);
struct InsertResult { unsigned char* node{}; uint8_t inserted{}; unsigned char pad[7]{}; };
static_assert(sizeof(InsertResult)==16);

void HostEnvelopeAudit(const nmb_test::OfflineImage& image) {
    using StreamBegin = bool(*)(void*, const void*, uint32_t);
    using StreamInit = void*(*)(void*);
    using OpenNamed = void(*)(void*, const char*);
    using BlobWrite = void(*)(void*, const char*, const void*);
    using Lookup = uint32_t(*)(void*, const std::string*);
    const auto init = reinterpret_cast<StreamInit>(image.base + 0x0982f0);
    const auto freeStream = reinterpret_cast<Close>(image.base + 0x098580);
    const auto finish = reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto parse = reinterpret_cast<StreamBegin>(image.base + 0x099120);
    const auto beginGroup = reinterpret_cast<OpenNamed>(image.base + 0x098f20);
    const auto endGroup = reinterpret_cast<Close>(image.base + 0x098ec0);
    const auto writeBlob = reinterpret_cast<BlobWrite>(image.base + 0x0b1840);
    const auto lookup = reinterpret_cast<Lookup>(image.base + 0x0b1f40);
    const auto find = reinterpret_cast<Find>(image.base + 0x09c2d0);
    const auto open = reinterpret_cast<Open>(image.base + 0x09c350);
    const auto pop = reinterpret_cast<Close>(image.base + 0x09c440);
    const std::string key = "NativeModBase", manager = "MetaGameManager", sessions = "GameSessions", binary = "BinaryData";
    const nmb::save_data::Records records{{"first.mod", {3, {0, 0x80, 0xff}}}, {"second-mod", {7, {23, 24}}}};
    // The host creates the actual opaque bytes. The lifecycle signals here
    // are fixture inputs, independent of the original FileDB operations.
    namespace save = nmb::save_data;
    const auto nativeLookup = reinterpret_cast<save::native::Lookup>(image.base + 0xb1f40);
    const auto nativeWrite = reinterpret_cast<save::native::BlobWriter>(image.base + 0xb1840);
    struct Module {
        const save::Record* source;
        uint32_t status = 0, calls = 0, captures = 0;
        uint64_t generation = 0;
        save::Record observed{};
    };
    const auto load = [](const NmbSaveDataRecord* view, void* user) {
        auto& mod = *static_cast<Module*>(user);
        ++mod.calls;
        mod.generation = view->world_generation;
        mod.status = view->status;
        mod.observed = {view->payload_version, {}};
        const auto* data = static_cast<const uint8_t*>(view->payload);
        if (view->payload_size) mod.observed.bytes.assign(data, data + view->payload_size);
    };
    const auto capture = [](const NmbSaveDataRecord* view, void* to, uint32_t capacity,
                            uint32_t* length, uint32_t* version, void* user) -> uint32_t {
        auto& mod = *static_cast<Module*>(user);
        ++mod.captures;
        CHECK(view->snapshot_id && view->world_generation == mod.generation);
        if (capacity < mod.source->bytes.size()) return NMB_SAVE_DATA_KEEP;
        *length = static_cast<uint32_t>(mod.source->bytes.size());
        *version = mod.source->version;
        std::memcpy(to, mod.source->bytes.data(), *length);
        return NMB_SAVE_DATA_REPLACE;
    };
    const std::vector<NmbCapability> caps{{sizeof(NmbCapability), NMB_CAP_ACTIVE,
        NMB_CAP_SAVE_DATA, NMB_SAVE_DATA_VERSION, NMB_VOTE_NONE, NMB_EVIDENCE_OFFLINE, 0, "fixture"}};
    nmb::Policies policies(caps);
    std::map<std::string, Module> modules;
    for (const auto& [id, source] : records) {
        auto& mod = modules[id];
        mod.source = &source;
        CHECK(policies.begin(id.c_str()) && policies.subscribe_save_data(load, capture, &mod) && policies.finish(true));
    }
    policies.publish();
    struct RestoreDelivery {
        bool prior = nmb::deliveryEnabled.exchange(true);
        ~RestoreDelivery() { nmb::deliveryEnabled.store(prior); }
    } restoreDelivery;
    save::Provider provider(policies, nullptr);
    constexpr uint64_t ticket[]{1};
    auto active = provider.accept_load();
    CHECK(provider.stage(active, save::FieldStatus::Missing, {}, ticket) &&
          provider.consumed(active, 1, true) && provider.commit(active));
    auto request = provider.admit_save();
    const auto snapshot = provider.before_jobs(request);
    CHECK(snapshot && snapshot->field == save::FieldStatus::Present && snapshot->bytes.size() > 3);
    if (failed) return;
    auto bytes = snapshot->bytes;
    auto unknownVersion = bytes;
    unknownVersion[3] = '2';
    const Vector envelope{bytes.data(), bytes.data() + bytes.size(), bytes.data() + bytes.size()};
    const Vector unreadable{unknownVersion.data(), unknownVersion.data() + unknownVersion.size(),
        unknownVersion.data() + unknownVersion.size()};
    unsigned char vanillaBytes[]{0x80, 0x00, 0x25};
    const Vector vanilla{vanillaBytes, vanillaBytes + sizeof vanillaBytes, vanillaBytes + sizeof vanillaBytes};

    for (const Vector* extension : {static_cast<const Vector*>(nullptr), &envelope, &unreadable}) {
        const auto token = provider.accept_load();
        const auto oldCalls = modules.begin()->second.calls;
        alignas(16) std::array<unsigned char, 0xd8> writer{}, reader{};
        CHECK(Guard(init, writer.data()));
        CHECK(Guard(init, reader.data()));
        Put(writer.data(), 0x40, uint8_t{0});
        Put(writer.data(), 0x42, uint8_t{1});
        Put(writer.data(), 0x78, 1u);
        CHECK(Guard(beginGroup, writer.data(), manager.c_str()));
        if (extension == &unreadable) {
            const auto depth = Get<uint32_t>(writer.data(), 0x78);
            CHECK(Guard(writeBlob, writer.data(), key.c_str(), extension));
            CHECK(Get<uint32_t>(writer.data(), 0x78) == depth);
        }
        if (extension == &envelope) {
            auto* dict = Get<void*>(writer.data(), 0x50);
            const auto next = Get<uint16_t>(dict, 0x90);
            const auto length = Get<uint32_t>(writer.data(), 0x70);
            for (auto invalid : {uint16_t{0x8000}, uint16_t{0x8002}, uint16_t{0xffff}}) {
                Put(dict, 0x90, invalid);
                CHECK(!save::native::AppendMeta(writer.data(), nativeLookup, nativeWrite, bytes));
                CHECK(Get<uint16_t>(dict, 0x90) == invalid && Get<uint32_t>(writer.data(), 0x70) == length);
            }
            Put(dict, 0x90, next);
            // Synthetic caller identities, original FileDB and immutable provider snapshot.
            std::array<uint8_t,0x140> loader{};
            std::array<uint8_t,0x88> saveRequest{};
            std::array<uint8_t,0x20> context{};
            void* pair[]{saveRequest.data(), &saveRequest[1]};
            Put(loader.data(),0x110,&loader[1]);
            Put(loader.data(),0x118,&loader[2]);
            Put(context.data(),0x10,11u);
            Put(saveRequest.data(),0x78,writer.data());
            Put(saveRequest.data(),0x80,&writer[1]);
            save::native::WorldKey owner{active,loader.data(),&loader[3],save::native::Selected(loader.data())};
            auto other=owner;
            ++other.generation;
            auto retired=owner;
            retired.generation=snapshot->generation;
            save::native::Admission stale(provider,retired,pair);
            const auto priorCaptures=modules.begin()->second.captures;
            CHECK(!stale.freeze(provider));
            CHECK(modules.begin()->second.captures==priorCaptures);
            save::native::Admission accepted(provider,owner,pair);
            CHECK(accepted.freeze(provider));
            save::native::Writer wrong(other,pair,accepted);
            CHECK(!wrong.enter(other,pair,writer.data(),context.data()));
            std::array<uint8_t,0x88> adjacent{};
            void* second[]{adjacent.data(),&adjacent[1]};
            save::native::Admission parallel(provider,owner,second);
            save::native::Admission right(provider,owner,pair);
            CHECK(parallel.freeze(provider) && right.freeze(provider));
            save::native::Writer swapped(owner,pair,parallel);
            CHECK(!swapped.enter(owner,pair,writer.data(),context.data()));
            for (int change=0; change<8; ++change) {
                save::native::Admission candidate(provider,owner,pair);
                CHECK(candidate.freeze(provider));
                save::native::Writer rejected(owner,pair,candidate);
                CHECK(rejected.enter(owner,pair,writer.data(),context.data()));
                auto now=owner;
                if (change==0) now=other;
                if (change==1) pair[1]=&saveRequest[2];
                if (change==2) Put(loader.data(),0x118,&loader[4]);
                if (change==3) Put(saveRequest.data(),0x80,&writer[2]);
                if (change==4) context[0x10]=7;
                if (change==5) saveRequest[0x43]=1;
                if (change==6) now.manager=&loader[5];
                if (change==7) CHECK(!rejected.enter(owner,pair,writer.data(),context.data()));
                CHECK(!rejected.writeBeforeChildren(now,pair,writer.data(),context.data(),nativeLookup,nativeWrite));
                CHECK(!rejected.completed() && Get<uint32_t>(writer.data(),0x70)==length);
                pair[1]=&saveRequest[1];
                Put(loader.data(),0x118,&loader[2]);
                Put(saveRequest.data(),0x80,&writer[1]);
                context[0x10]=11;
                saveRequest[0x43]=0;
                CHECK(!rejected.writeBeforeChildren(owner,pair,writer.data(),context.data(),nativeLookup,nativeWrite));
            }
            alignas(16) std::array<unsigned char,0xd8> disposable{};
            CHECK(Guard(init,disposable.data()));
            Put(disposable.data(),0x40,uint8_t{0});
            Put(disposable.data(),0x42,uint8_t{1});
            Put(disposable.data(),0x78,1u);
            CHECK(Guard(beginGroup,disposable.data(),manager.c_str()));
            Put(adjacent.data(),0x78,disposable.data());
            Put(adjacent.data(),0x80,&disposable[1]);
            // The enum path owns immutable bytes before the concrete writer
            // exists. No callback or consumer state belongs to this request.
            const auto prior=modules.begin()->second.captures;
            auto constant=std::make_shared<const save::Snapshot>(save::Snapshot{
                owner.generation,owner.generation,save::FieldStatus::Present,bytes});
            const auto expected=save::native::RequestPair(second);
            save::native::Writer changed(owner,pair,expected,constant);
            CHECK(!changed.enter(owner,pair,writer.data(),context.data()));
            save::native::Writer expired(other,second,expected,constant);
            CHECK(!expired.enter(other,second,disposable.data(),context.data()));
            save::native::Writer immutable(owner,second,expected,constant);
            CHECK(immutable.enter(owner,second,disposable.data(),context.data()));
            CHECK(immutable.writeBeforeChildren(owner,second,disposable.data(),context.data(),nativeLookup,nativeWrite));
            CHECK(immutable.completed() && modules.begin()->second.captures==prior);
            CHECK(Guard(endGroup,disposable.data()));
            CHECK(Guard(finish,disposable.data()));
            auto* completed=Get<Vector*>(disposable.data(),0x58);
            auto view=save::InspectMetaField({completed->begin,Get<uint32_t>(disposable.data(),0x70)});
            CHECK(view.status==save::FieldStatus::Present && view.bytes.size()==bytes.size() &&
                !std::memcmp(view.bytes.data(),bytes.data(),bytes.size()));
            CHECK(Guard(freeStream,disposable.data()));
            disposable.fill(0);
            CHECK(Guard(init,disposable.data()));
            Put(disposable.data(),0x40,uint8_t{0});
            Put(disposable.data(),0x42,uint8_t{1});
            Put(disposable.data(),0x78,1u);
            CHECK(Guard(beginGroup,disposable.data(),manager.c_str()));
            save::native::Admission recursive(provider,owner,second);
            CHECK(recursive.freeze(provider));
            save::native::Writer nested(owner,second,recursive);
            CHECK(nested.enter(owner,second,disposable.data(),context.data()));
            static thread_local save::native::BlobWriter forward;
            forward=nativeWrite;
            static thread_local save::native::Writer* currentWriter;
            currentWriter=&nested;
            auto reenter=[](void* db,const char* name,const void* source) {
                CHECK(!currentWriter->enter({},nullptr,nullptr,nullptr));
                forward(db,name,source);
            };
            CHECK(!nested.writeBeforeChildren(owner,second,disposable.data(),context.data(),nativeLookup,reenter));
            currentWriter=nullptr;
            forward=nullptr;
            CHECK(!nested.completed());
            CHECK(Guard(endGroup,disposable.data()));
            CHECK(Guard(finish,disposable.data()));
            const auto* partial=Get<Vector*>(disposable.data(),0x58);
            CHECK(save::InspectMetaField({partial->begin,Get<uint32_t>(disposable.data(),0x70)}).status
                  == save::FieldStatus::Present);
            CHECK(Guard(freeStream,disposable.data()));
            save::native::Writer bound(owner,pair,right);
            save::native::Writer repeated(owner,pair,right);
            CHECK(!repeated.enter(owner,pair,writer.data(),context.data()));
            CHECK(bound.enter(owner,pair,writer.data(),context.data()));
            CHECK(bound.writeBeforeChildren(owner,pair,writer.data(),context.data(),nativeLookup,nativeWrite));
            CHECK(bound.completed());
            CHECK(!save::native::AppendMeta(writer.data(), nativeLookup, nativeWrite, bytes));
        }
        CHECK(Guard(beginGroup, writer.data(), sessions.c_str()));
        CHECK(Guard(writeBlob, writer.data(), binary.c_str(), &vanilla));
        CHECK(!save::native::AppendMeta(writer.data(), nativeLookup, nativeWrite, bytes));
        CHECK(Guard(endGroup, writer.data()));
        CHECK(!save::native::AppendMeta(writer.data(), nativeLookup, nativeWrite, bytes));
        CHECK(Guard(endGroup, writer.data()));
        CHECK(!save::native::AppendMeta(writer.data(), nativeLookup, nativeWrite, bytes));
        CHECK(Guard(finish, writer.data()));
        if (failed) return;
        const auto* stream = Get<Vector*>(writer.data(), 0x58);
        const auto fileSize = Get<uint32_t>(writer.data(), 0x70);
        bool parsed = false;
        const auto invoke = [&](void* target, const void* source, uint32_t length) { parsed = parse(target, source, length); };
        CHECK(Guard(invoke, reader.data(), stream->begin, fileSize));
        CHECK(parsed);
        if (parsed) {
            const auto groupDict = Get<void*>(reader.data(), 0x48);
            const auto attrDict = Get<void*>(reader.data(), 0x50);
            CHECK(open(reader.data(), static_cast<uint16_t>(lookup(groupDict, &manager))));
            auto* frame = Get<Frame*>(reader.data(), 0x90) - 1;
            auto* const cursor = frame->cursor;
            const auto scoped = save::native::ReadMeta(reader.data(), nativeLookup);
            CHECK(scoped.status == (extension ? save::FieldStatus::Present : save::FieldStatus::Missing));
            const auto namedId = lookup(attrDict, &key);
            if (extension) {
                CHECK(namedId >= 0x8000 && namedId < 0xffff);
                const auto offset = reinterpret_cast<uintptr_t>(frame->parent->atom) - reinterpret_cast<uintptr_t>(stream->begin);
                const auto rawRecords = nmb::save_data::CurrentFileDbRecords({stream->begin, fileSize});
                CHECK(offset < rawRecords.size());
                if (offset < rawRecords.size()) {
                    const auto region = rawRecords.subspan(offset);
                    std::span<const uint8_t> payload;
                    const auto groupId = static_cast<uint16_t>(lookup(groupDict, &manager));
                    const auto status = nmb::save_data::ReadFileDbField(region, groupId, static_cast<uint16_t>(namedId), payload);
                    CHECK(status == nmb::save_data::FieldStatus::Present);
                    CHECK(scoped.bytes.data() == payload.data() && scoped.bytes.size() == payload.size());
                    CHECK(provider.stage(token, scoped.status, scoped.bytes, ticket));
                    CHECK(payload.size() == bytes.size());
                    nmb::save_data::Records decoded;
                    const bool recognized = nmb::save_data::Decode(payload, decoded);
                    CHECK(recognized == (extension == &envelope));
                    CHECK(recognized ? decoded == records : decoded.empty());
                }
            } else {
                CHECK(namedId == 0xffffffffu);
                CHECK(provider.stage(token, save::FieldStatus::Missing, {}, ticket));
            }
            CHECK(frame->cursor == cursor);
            CHECK(open(reader.data(), static_cast<uint16_t>(lookup(groupDict, &sessions))));
            CHECK(save::native::ReadMeta(reader.data(), nativeLookup).status == save::FieldStatus::Unreadable);
            const auto* observed = static_cast<const uint8_t*>(find(reader.data(), static_cast<uint16_t>(lookup(attrDict, &binary))));
            CHECK(observed && Get<uint32_t>(observed, 0) == sizeof vanillaBytes);
            if (observed) CHECK(std::memcmp(observed + 8, vanillaBytes, sizeof vanillaBytes) == 0);
            pop(reader.data());
            pop(reader.data());
        }
        CHECK(Guard(freeStream, reader.data()));
        CHECK(Guard(freeStream, writer.data()));
        CHECK(modules.begin()->second.calls == oldCalls);
        CHECK(provider.retire(active) && provider.consumed(token, 1, true) && provider.commit(token));
        active = token;
        const uint32_t expected = !extension ? NMB_SAVE_DATA_MISSING :
            extension == &envelope ? NMB_SAVE_DATA_PRESENT : NMB_SAVE_DATA_UNREADABLE;
        for (const auto& [id, mod] : modules) {
            CHECK(mod.calls == oldCalls + 1 && mod.generation == token && mod.status == expected);
            CHECK(mod.observed == (extension == &envelope ? records.at(id) : save::Record{}));
        }
    }
    CHECK(!policies.faults());
}

#include "slot_ore_roundtrip.inl"

void RedirectHeap(const nmb_test::OfflineImage& image, bool steam) {
    // The audited free entry is a tail jump immediately before allocation.
    // Replace its destination and the allocation entry in this private image.
    const size_t newAddress=steam?0x43d5968:0x43d2088;
    const size_t freeEntry=steam?0x43d5960:0x43d2080;
    const bool expectedFreeEntry=image.Contains(freeEntry,5) && image.base[freeEntry]==0xe9;
    CHECK(expectedFreeEntry);
    if (!expectedFreeEntry) return;
    const int64_t freeAddress=static_cast<int64_t>(freeEntry)+5+Get<int32_t>(image.base+freeEntry,1);
    const bool redirected=freeAddress>=0 &&
        InstallTestThunk(image,static_cast<size_t>(freeAddress),HostFree) &&
        InstallTestThunk(image,newAddress,HostAlloc);
    CHECK(redirected);
}

void WrapperAudit(const nmb_test::OfflineImage& image,bool steam) {
    const ScratchArena arena;
    CHECK(scratchHeap != nullptr);
    if (!scratchHeap) return;
    const auto mapInit=reinterpret_cast<MapInit>(image.base + 0x0d2d80);
    const auto mapFree=reinterpret_cast<MapFree>(image.base + 0x073ac0);
    const auto dictInit=reinterpret_cast<DictInit>(image.base + 0x0b18b0);
    const auto dictFree=reinterpret_cast<MapFree>(image.base + 0x09c160);
    const auto insert=reinterpret_cast<Insert>(image.base + (steam?0x2be210:0x2baf20));
    const auto write=reinterpret_cast<Codec>(image.base + (steam?0x2c9e80:0x2c6b90));
    const auto read=reinterpret_cast<Codec>(image.base + (steam?0x2c9520:0x2c6230));
    RedirectHeap(image,steam);
    if (failed) return;
    auto* const groups=HostAlloc(0x98);
    auto* const fields=HostAlloc(0x98);
    CHECK(groups && fields);
    if(!groups || !fields) return;
    alignas(16) std::array<unsigned char,0x40> original{}, edited{}, restore{}, legacy{};
    CHECK(Guard(dictInit,groups,uint16_t{1}));
    CHECK(Guard(dictInit,fields,uint16_t{0x8000}));
    for(auto* target : {&original,&edited,&restore,&legacy})
        CHECK(Guard(mapInit,target->data()));
    if(failed) { std::printf("native initialization fault=%08x, allocated %zu\n",fault,allocCount); return; }
    constexpr uint64_t oid=0x80e0012312345678ull;
    constexpr uint32_t baseOre=1387, currentOre=1372;
    InsertResult first{}, second{};
    CHECK(Guard(insert,original.data(),&first,&oid));
    CHECK(Guard(insert,edited.data(),&second,&oid));
    CHECK(first.node && first.inserted);
    CHECK(second.node && second.inserted);
    if(failed) { std::printf("native insertion fault=%08x, allocated %zu\n",fault,allocCount); return; }
    Put(first.node,0x18,baseOre); Put(second.node,0x18,currentOre);
    alignas(16) std::array<unsigned char,0xa0> writer{};
    alignas(16) std::array<unsigned char,256> payload;
    payload.fill(0x9b);
    Vector vector{payload.data(),payload.data()+payload.size(),payload.data()+payload.size()};
    Put(writer.data(),0x48,groups); Put(writer.data(),0x50,fields);
    Put(writer.data(),0x58,&vector); Put(writer.data(),0x78,1u);
    CHECK(Guard(write,writer.data(),"ReplacedDLCSlots",original.data()));
    const auto firstEnd=Get<uint32_t>(writer.data(),0x70);
    CHECK(Guard(write,writer.data(),"NmbDlcSlotCurrentOreV1",edited.data()));
    const auto secondEnd=Get<uint32_t>(writer.data(),0x70);
    CHECK(firstEnd==48 && secondEnd==96);
    CHECK(Get<uint32_t>(writer.data(),0x78)==1);
    if(failed) { std::printf("native writer fault=%08x, bytes %u,%u, allocated %zu\n",fault,firstEnd,secondEnd,allocCount); return; }

    Record vanilla{}, extension{}, top{}, oriKey{}, oriValue{}, extKey{}, extValue{};
    // Construct the tested parsed-tree view of bytes emitted by the original writer.
    vanilla={ {}, &extension,payload.data(),&oriKey,nullptr,2 };
    extension={ {}, nullptr,payload.data()+firstEnd,&extKey,nullptr,2 };
    oriKey={ {}, &oriValue,payload.data()+8 };
    oriValue={ {}, nullptr,payload.data()+24 };
    extKey={ {}, &extValue,payload.data()+firstEnd+8 };
    extValue={ {}, nullptr,payload.data()+firstEnd+24 };
    top.child=&vanilla; top.count=2;
    alignas(16) std::array<unsigned char,0xa0> reader{};
    Frame frames[5]{{&top,nullptr}};
    Put(reader.data(),0x40,uint8_t{1});
    Put(reader.data(),0x48,groups); Put(reader.data(),0x50,fields);
    Put(reader.data(),0x88,frames+0); Put(reader.data(),0x90,frames+1); Put(reader.data(),0x98,frames+5);
    Put(reader.data(),0x78,1u);
    CHECK(Guard(read,reader.data(),"NmbDlcSlotCurrentOreV1",restore.data()));
    CHECK(Guard(read,reader.data(),"ReplacedDLCSlots",legacy.data()));
    CHECK(Get<uint32_t>(reader.data(),0x78)==1);
    CHECK(Get<Frame*>(reader.data(),0x90)==frames+1);
    auto inspect=[&](auto& map,uint32_t expected) {
        const auto* const pointer=Get<unsigned char*>(map.data(),8);
        const auto* const node=Get<unsigned char*>(pointer,0);
        CHECK(node!=pointer);
        if(node!=pointer) {
            CHECK(Get<uint64_t>(node,0x10)==oid);
            CHECK(Get<uint32_t>(node,0x18)==expected);
        }
    };
    inspect(legacy,baseOre); inspect(restore,currentOre);
    vanilla.next=nullptr; top.count=1; frames[0].cursor=nullptr;
    alignas(16) std::array<unsigned char,0x40> old{}, empty{};
    const auto previousFault=fault;
    CHECK(Guard(mapInit,old.data()));
    CHECK(Guard(mapInit,empty.data()));
    CHECK(Guard(read,reader.data(),"NmbDlcSlotCurrentOreV1",old.data())); // Same dictionary, missing named child.
    CHECK(Get<uint64_t>(old.data(),0x10)==0);
    CHECK(Get<Frame*>(reader.data(),0x90)==frames+1);
    // Empty original map emits only a start/end pair.
    CHECK(Guard(write,writer.data(),"Empty",empty.data()));
    CHECK(Get<uint32_t>(writer.data(),0x70)==secondEnd+16);
    using StreamInit=void*(*)(void*);
    using StreamBegin=bool(*)(void*,const void*,uint32_t);
    const auto streamInit=reinterpret_cast<StreamInit>(image.base + 0x0982f0);
    const auto streamFree=reinterpret_cast<Close>(image.base + 0x098580);
    const auto streamFinish=reinterpret_cast<Close>(image.base + 0x0993e0);
    const auto streamRead=reinterpret_cast<StreamBegin>(image.base + 0x099120);
    alignas(16) std::array<unsigned char,0xd8> nativeWriter{}, nativeReader{};
    CHECK(Guard(streamInit,nativeWriter.data()));
    CHECK(Guard(streamInit,nativeReader.data()));
    Put(nativeWriter.data(),0x40,uint8_t{0}); // Write mode.
    Put(nativeWriter.data(),0x42,uint8_t{1});
    Put(nativeWriter.data(),0x78,1u); // Root that finalize closes.
    CHECK(Guard(write,nativeWriter.data(),"ReplacedDLCSlots",original.data()));
    CHECK(Guard(write,nativeWriter.data(),"NmbDlcSlotCurrentOreV1",edited.data()));
    CHECK(Guard(streamFinish,nativeWriter.data()));
    const auto* const nativeBytes=Get<Vector*>(nativeWriter.data(),0x58);
    const auto nativeLength=Get<uint32_t>(nativeWriter.data(),0x70);
    CHECK(nativeBytes && nativeLength>120);
    CHECK(Get<uint32_t>(nativeWriter.data(),0x78)==0);
    CHECK(Get<uint8_t>(nativeWriter.data(),0x42)==0);
    if(!failed) {
        CHECK(nativeBytes->end-nativeBytes->begin==nativeLength);
        CHECK(Get<int32_t>(nativeBytes->begin,nativeLength-4)==-3);
        bool ok=false;
        const auto invoke=[&](void* target,const void* bytes,uint32_t length) {
            ok=streamRead(target,bytes,length);
        };
        CHECK(Guard(invoke,nativeReader.data(),nativeBytes->begin,nativeLength));
        CHECK(ok);
        if(ok) {
            alignas(16) std::array<unsigned char,0x40> blobOrig{}, blobEdit{};
            CHECK(Guard(mapInit,blobOrig.data()));
            CHECK(Guard(mapInit,blobEdit.data()));
            CHECK(Guard(read,nativeReader.data(),"ReplacedDLCSlots",blobOrig.data()));
            CHECK(Guard(read,nativeReader.data(),"NmbDlcSlotCurrentOreV1",blobEdit.data()));
            inspect(blobOrig,baseOre); inspect(blobEdit,currentOre);
            CHECK(Guard(mapFree,blobOrig.data()));
            CHECK(Guard(mapFree,blobEdit.data()));
        }
    }
    CHECK(Guard(streamFree,nativeReader.data()));
    CHECK(Guard(streamFree,nativeWriter.data()));
    for(auto* target : {&original,&edited,&restore,&legacy,&old,&empty})
        CHECK(Guard(mapFree,target->data()));
    CHECK(Guard(dictFree,groups));
    CHECK(Guard(dictFree,fields));
    if (!failed) HostEnvelopeAudit(image);
    if (!failed) SlotRoundTrip(image, steam);
    CHECK(allocCount==freeCount);
    std::printf("Wrapper heap calls: allocated %zu freed %zu, native fault %08x\n",allocCount,freeCount,fault==previousFault?0:fault);
}
}
#ifdef NMB_TRACE_TEST
#include "slot_trace_native.inl"
#else
int wmain(int argc,wchar_t**argv) {
    if(argc!=3) {
        std::puts("Usage: slot_ore_native.exe <audited Anno1800.exe> <ubisoft|steam>");
        return 2;
    }
    const bool steam=std::wcscmp(argv[2],L"steam")==0;
    if(!steam && std::wcscmp(argv[2],L"ubisoft")) return 2;
    nmb_test::OfflineImage image;
    if(!image.Load(argv[1],nmb::Profiles[steam?1:0].hash,true)) { std::puts("Could not map source image");return 2; }
    Audit(image);
    if (!failed) WrapperAudit(image,steam);
    if (!failed) LoaderHandoffAudit(image,steam);
    std::printf("Native FileDB and loader handoff (%s): %d passed, %d failed\n",steam?"steam":"ubisoft",checks-failed,failed);
    return failed?1:0;
}
#endif
