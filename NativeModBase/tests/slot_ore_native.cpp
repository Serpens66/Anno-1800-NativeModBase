// Exercises the audited FileDB primitives, named slot maps and native blob
// finalization/read on fixture-owned storage. The whole-game archive is outside scope.
#include "offline_image.h"
#include "../profiles.h"
#include "../save_data_filedb.h"
#include <Windows.h>
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <utility>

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
    std::vector<uint8_t> bytes;
    CHECK(nmb::save_data::Encode(records, bytes));
    if (failed) return;
    auto unknownVersion = bytes;
    unknownVersion[3] = '2';
    const Vector envelope{bytes.data(), bytes.data() + bytes.size(), bytes.data() + bytes.size()};
    const Vector unreadable{unknownVersion.data(), unknownVersion.data() + unknownVersion.size(),
        unknownVersion.data() + unknownVersion.size()};
    unsigned char vanillaBytes[]{0x80, 0x00, 0x25};
    const Vector vanilla{vanillaBytes, vanillaBytes + sizeof vanillaBytes, vanillaBytes + sizeof vanillaBytes};

    for (const Vector* extension : {static_cast<const Vector*>(nullptr), &envelope, &unreadable}) {
        alignas(16) std::array<unsigned char, 0xd8> writer{}, reader{};
        CHECK(Guard(init, writer.data()));
        CHECK(Guard(init, reader.data()));
        Put(writer.data(), 0x40, uint8_t{0});
        Put(writer.data(), 0x42, uint8_t{1});
        Put(writer.data(), 0x78, 1u);
        CHECK(Guard(beginGroup, writer.data(), manager.c_str()));
        if (extension) {
            const auto depth = Get<uint32_t>(writer.data(), 0x78);
            CHECK(Guard(writeBlob, writer.data(), key.c_str(), extension));
            CHECK(Get<uint32_t>(writer.data(), 0x78) == depth);
        }
        CHECK(Guard(beginGroup, writer.data(), sessions.c_str()));
        CHECK(Guard(writeBlob, writer.data(), binary.c_str(), &vanilla));
        CHECK(Guard(endGroup, writer.data()));
        CHECK(Guard(endGroup, writer.data()));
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
                    CHECK(payload.size() == bytes.size());
                    nmb::save_data::Records decoded;
                    const bool recognized = nmb::save_data::Decode(payload, decoded);
                    CHECK(recognized == (extension == &envelope));
                    CHECK(recognized ? decoded == records : decoded.empty());
                }
            } else {
                CHECK(namedId == 0xffffffffu);
            }
            CHECK(frame->cursor == cursor);
            CHECK(open(reader.data(), static_cast<uint16_t>(lookup(groupDict, &sessions))));
            const auto* observed = static_cast<const uint8_t*>(find(reader.data(), static_cast<uint16_t>(lookup(attrDict, &binary))));
            CHECK(observed && Get<uint32_t>(observed, 0) == sizeof vanillaBytes);
            if (observed) CHECK(std::memcmp(observed + 8, vanillaBytes, sizeof vanillaBytes) == 0);
            pop(reader.data());
            pop(reader.data());
        }
        CHECK(Guard(freeStream, reader.data()));
        CHECK(Guard(freeStream, writer.data()));
    }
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
    if (!redirected) return;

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
    CHECK(allocCount==freeCount);
    std::printf("Wrapper heap calls: allocated %zu freed %zu, native fault %08x\n",allocCount,freeCount,fault==previousFault?0:fault);
}
}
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
