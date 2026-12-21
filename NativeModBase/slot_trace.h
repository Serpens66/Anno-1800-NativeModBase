#pragma once
#include "layouts/offsets.h"
#include "delivery.h"
#include "hook_diagnostics.h"
#include "slot_trace_log.h"
#include <cstring>
#include <span>

namespace nmb::trace {
namespace off = anno1800::game;
// Separate observer build. These wrappers have no ore/session provider,
// serializer writer, SDK callbacks or replacement decision.
using Unary = void(*)(void*);
using Init = void(*)(void*, uint32_t);
using Enqueue = void(*)(void*, void*, void*, uint8_t);
using Writer = uint8_t(*)(void*, void*);
using Codec = void(*)(void*, void*, void*);
using Setter = void(*)(void*, uint32_t, uint32_t, uint8_t);
using Variant = uint32_t(*)(uint32_t, uint32_t);
inline Unary promote{}, execute{}, start{}, producer{}, worker{}, driver{};
inline Init init{};
inline Enqueue enqueue{};
inline Writer writer{};
inline Codec codec{};
inline Setter change{};
inline Variant variant{};
inline bool steam{};
inline std::atomic<Word> attempts{};
inline bool enabled() noexcept {
    return delivery_active() && epoch.load() && !excluded.load() && !failed.load() && !dropped.load();
}
inline bool is(Word at, Word u, Word s) noexcept { return at == (steam ? s : u); }

inline void ObservePromotion(void* owner, Word caller) {
    if (!delivery_active() || excluded.load() || failed.load()) return promote(owner);
    const auto saved = GetLastError();
    const auto attempt = ++attempts;
    epoch.store(0);
    Probe p;
    const auto pending = p.get<uint8_t>(owner, off::GameSetupManager::pendingMultiplayer.offset);
    const auto revision = p.get(owner, off::GameSetupManager::pendingRevision.offset);
    const size_t metaSlot = steam ? 0x62bc260 : 0x62b6f80;
    const size_t setupSlot = steam ? 0x62d5b88 : 0x62d08b0;
    const auto meta = p.get(image,metaSlot);
    const auto setup = p.get(image,setupSlot);
    if (pending || p.errors) excluded.store(true);
    Frame frame(p.emit("setup",{tag(owner),pending,revision,attempt},caller));
    SetLastError(saved);
    promote(owner);
    const auto result = GetLastError();
    const auto current = p.get<uint8_t>(owner, off::GameSetupManager::currentMultiplayer.offset);
    const auto applied = p.get(owner, off::GameSetupManager::appliedRevision.offset);
    const bool present = meta && meta != 8 && meta == p.get(image,metaSlot)
        && setup == reinterpret_cast<Word>(owner) + off::GameSetupManager::secondaryVtable.offset && setup == p.get(image,setupSlot);
    if (current || p.errors || attempts.load() != attempt) excluded.store(true);
    const bool ordinary = is(caller,0x34cc6a,0x34ff5a) || is(caller,0x34d299,0x350589);
    // This qualifies sampling only. It never authorizes gameplay changes.
    if (ordinary && present && !excluded.load() && applied == revision) epoch.store(attempt);
    p.emit("mode",{current,applied,excluded.load(),ordinary,attempt,present});
    SetLastError(result);
}

__declspec(noinline) inline void Promote(void* owner) {
    ObservePromotion(owner,rva(_ReturnAddress()));
}

inline Fields nodeFields(Probe& p, Word node, Word job, Word count) noexcept {
    const auto desc = p.get(node, off::SessionLoadNode::descriptor.offset);
    return {job,token(node),p.get<uint32_t>(desc, off::SessionDescriptor::guid.offset),token(p.get(node, off::SessionLoadNode::data.offset)),token(p.get(node, off::SessionLoadNode::control.offset)),count};
}
inline Fields queue(Probe& p, void* job, bool tail = false) noexcept {
    const auto n = p.get(job, off::SessionLoadJob::count.offset);
    if (!n) return {tag(job)};
    const auto cap = p.get(job, off::SessionLoadJob::capacity.offset);
    const auto head = p.get(job, off::SessionLoadJob::head.offset);
    const auto slots = p.get(job, off::SessionLoadJob::slots.offset);
    if (n > cap || (cap & (cap-1)) || cap > UINTPTR_MAX / 8 || !slots) {
        p.errors |= 4;
        return {tag(job),0,0,0,0,n};
    }
    const auto index = (head + (tail ? n - 1 : 0)) & (cap - 1);
    return nodeFields(p,p.get(slots,index*8),tag(job),n);
}
__declspec(noinline) inline void Append(void* job, void* desc, void* pair, uint8_t flag) {
    if (!enabled()) return enqueue(job,desc,pair,flag);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit("enqueue",{tag(job),tag(desc),desc ? p.get<uint32_t>(desc, off::SessionDescriptor::guid.offset) : 0u,
        token(p.get(pair, off::ArchivePair::data.offset)),token(p.get(pair, off::ArchivePair::control.offset)),p.get(job, off::SessionLoadJob::count.offset)},rva(_ReturnAddress())));
    SetLastError(saved);
    enqueue(job,desc,pair,flag);
    const auto result = GetLastError();
    p.emit("tail",queue(p,job,true));
    SetLastError(result);
}
template<bool Starting> __declspec(noinline) void QueueCall(void* job) {
    const auto original = Starting ? start : execute;
    if (!enabled()) return original(job);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit(Starting ? "start" : "execute",queue(p,job),rva(_ReturnAddress())));
    SetLastError(saved);
    original(job);
    const auto result = GetLastError();
    p.emit(Starting ? "started" : "executed",{tag(job),p.get<uint8_t>(job, off::SessionLoadJob::result.offset),
        p.get<uint32_t>(job, off::SessionLoadJob::phase.offset),p.get(job, off::SessionLoadJob::count.offset),p.get(job, off::SessionLoadJob::head.offset)});
    SetLastError(result);
}
__declspec(noinline) inline void InitializeWorld(void* node, uint32_t desc) {
    if (!enabled()) return init(node,desc);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit("init",nodeFields(p,reinterpret_cast<Word>(node),0,desc),rva(_ReturnAddress())));
    SetLastError(saved);
    init(node,desc);
    const auto result = GetLastError();
    p.emit("initialized");
    SetLastError(result);
}

__declspec(noinline) inline uint8_t Write(void* owner, void* pair) {
    if (!enabled()) return writer(owner,pair);
    const auto saved = GetLastError();
    Probe p;
    // The writer releases its retained reference before returning.
    Frame frame(p.emit("writer",{tag(owner),token(p.get(pair, off::ArchivePair::data.offset)),token(p.get(pair, off::ArchivePair::control.offset))},rva(_ReturnAddress())));
    SetLastError(saved);
    const auto accepted = writer(owner,pair);
    const auto result = GetLastError();
    p.emit("written",{accepted});
    SetLastError(result);
    return accepted;
}
__declspec(noinline) inline void Produce(void* holder) {
    if (!enabled()) return producer(holder);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit("producer",{tag(holder)},rva(_ReturnAddress())));
    SetLastError(saved);
    producer(holder);
    const auto result = GetLastError();
    p.emit("enqueued");
    SetLastError(result);
}
__declspec(noinline) inline void SaveWorker(void* payload) {
    if (!enabled()) return worker(payload);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit("worker",{token(p.get(payload, off::SessionSavePayload::ownerToken.offset)),p.get<uint32_t>(payload, off::SessionSavePayload::discriminator.offset)},rva(_ReturnAddress())));
    SetLastError(saved);
    worker(payload);
    const auto result = GetLastError();
    p.emit("worked");
    SetLastError(result);
}
__declspec(noinline) inline void Serialize(void* manager, void* db, void* context) {
    if (!enabled()) return codec(manager,db,context);
    const auto saved = GetLastError();
    Probe p;
    const auto mode = p.get<uint32_t>(context, off::SaveContext::mode.offset);
    if (mode != 7 && mode != 11 && !p.errors) {
        SetLastError(saved);
        return codec(manager,db,context);
    }
    Frame frame(p.emit("codec",{tag(manager),tag(db),mode,p.get<uint8_t>(db, off::FileDb::reading.offset),
        p.get(manager, off::SlotManager::assignmentCount.offset),p.get(manager, off::SlotManager::processedCount.offset)},rva(_ReturnAddress()),true));
    SetLastError(saved);
    codec(manager,db,context);
    const auto result = GetLastError();
    p.emit("serialized",{tag(manager),p.get(manager, off::SlotManager::assignmentCount.offset),p.get(manager, off::SlotManager::processedCount.offset)},0,true);
    SetLastError(result);
}
__declspec(noinline) inline void Allocate(void* manager) {
    if (!enabled()) return driver(manager);
    const auto saved = GetLastError();
    Probe p;
    Frame frame(p.emit("driver",{tag(manager),p.get(manager, off::SlotManager::assignmentCount.offset),p.get(manager, off::SlotManager::processedCount.offset)},rva(_ReturnAddress()),true));
    SetLastError(saved);
    driver(manager);
    const auto result = GetLastError();
    p.emit("allocated",{tag(manager),p.get(manager, off::SlotManager::assignmentCount.offset),p.get(manager, off::SlotManager::processedCount.offset)},0,true);
    SetLastError(result);
}

inline thread_local Word watching{};
struct Watch {
    Word previous = watching;
    Watch() noexcept { watching = 0; }
    ~Watch() { watching = previous; }
};
__declspec(noinline) inline void Change(void* object, uint32_t guid, uint32_t variation, uint8_t flag) {
    const auto saved = GetLastError();
    Watch watch; // Unrelated nested calls must also mask the outer frame.
    if (!enabled()) {
        SetLastError(saved);
        return change(object,guid,variation,flag);
    }
    Probe p;
    const auto caller = rva(_ReturnAddress());
    const bool allocation = is(caller,0x26d485,0x270775) || is(caller,0x26d6c1,0x2709b1);
    const auto category = p.get<uint16_t>(object, off::GameObject::category.offset);
    if (!allocation && category != 4 && !p.errors) {
        SetLastError(saved);
        return change(object,guid,variation,flag);
    }
    // Snapshot only at entry. The object can be retired inside the setter.
    Frame frame(p.emit("change",{tag(object),p.get(object, off::GameObject::identity.offset),p.get<uint32_t>(object, off::GameObject::guid.offset),
        guid,variation,category | (Word(flag)<<16) | (Word(p.get<uint8_t>(object, off::GameObject::lifecycle.offset))<<24)},
        caller,true));
    watching = parent;
    SetLastError(saved);
    change(object,guid,variation,flag);
    const auto result = GetLastError();
    p.emit("changed",{watching == 0});
    SetLastError(result);
}
__declspec(noinline) inline uint32_t AfterStore(uint32_t oldCopy, uint32_t index) {
    const auto caller = rva(_ReturnAddress());
    if (is(caller,0xc16beb,0xc1a58b) && watching && watching == parent && enabled()) {
        const auto saved = GetLastError();
        watching = 0;
        Probe{}.emit("store",{oldCopy,index},caller,true);
        SetLastError(saved);
    }
    return variant(oldCopy,index);
}

struct Site {
    const char* name;
    size_t u,s;
    const char* bytes;
    void* detour;
    void** original;
};
template<class T>
Site makeSite(const char* name, size_t u, size_t s, const char* bytes, T hook, T& slot) {
    return {name,u,s,bytes,reinterpret_cast<void*>(hook),reinterpret_cast<void**>(&slot)};
}
inline const Site sites[]{
    makeSite("trace.setup",0x353440,0x356730,"48895c24085556574154415541564157",Promote,promote),
    makeSite("trace.enqueue",0x7298b0,0x72d170,"48895c240848896c24204c8944241856",Append,enqueue),
    makeSite("trace.execute",0x72e380,0x731c40,"48895c24085556574154415541564157",QueueCall<false>,execute),
    makeSite("trace.init",0x72dbb0,0x731470,"48894c24085553565741544155415641",InitializeWorld,init),
    makeSite("trace.start",0x72e0c0,0x731980,"40555356574154415541564157488dac",QueueCall<true>,start),
    makeSite("trace.writer",0xa8a060,0xa8da00,"48895424105553565741544155415641",Write,writer),
    makeSite("trace.producer",0x7244f0,0x7277d0,"4055535657415441564157488d6c24d9",Produce,producer),
    makeSite("trace.worker",0x724760,0x727a40,"40555356574154415541564157488bec",SaveWorker,worker),
    makeSite("trace.codec",0x267870,0x26ab60,"488bc4488958104c8940184889480855",Serialize,codec),
    makeSite("trace.driver",0x26ccf0,0x26ffe0,"48894c24085553565741544155415641",Allocate,driver),
    makeSite("trace.change",0xc16310,0xc19cb0,"44884c24204489442418895424105553",Change,change),
    makeSite("trace.variant",0xaaef30,0xab28d0,"48895c2408574883ec208bf98bda488b",AfterStore,variant)
};
struct Guard { size_t u,s; const char* bytes; const char* alt = nullptr; };
inline constexpr Guard guards[]{
    {0x628fcd0,0x6294fb0,"00000000"},
    {0xe9326,0xea2a6,"65488b042558000000bb80150000488b08488b1c0b"},
    {0x34cc65,0x34ff55,"e8d6670000"},
    {0x34d294,0x350584,"e8a7610000"},
    {0x3534a4,0x356794,"e8a7bdffff"},
    {0x35353c,0x35682c,"0fb64763884762"},
    {0x3535c9,0x3568b9,"488b477048894748"},
    {0x72d9f8,0x7312b8,"e8b3010000"},
    {0x72eb35,0x7323f5,"e806b8ffff41864548"},
    {0x72dfdb,0x73189b,"e840b39bff488b10488bc8ff92c0000000","e8008a9bff488b10488bc8ff92c0000000"},
    {0xa89e96,0xa8d836,"e8c501000084c075"},
    {0xa8a899,0xa8e239,"ff90a8000000"},
    {0x35ff3d,0x36322d,"e8ae453c00","e89e453c00"},
    {0x267c05,0x26aef5,"418b461083c0f9a9fbffffff7547"},
    {0x995c80,0x9995d0,"e86b708dff","e80b6a8dff"},
    {0x26d480,0x270770,"e88b8e9a00","e83b959a00"},
    {0x26d6bc,0x2709ac,"e84f8c9a00","e8ff929a00"},
    {0xc16bd7,0xc1a577,"448966088b563c8b9d000e00008bcbe84583e9ff"}
};

inline bool match(std::span<unsigned char> bytes, size_t offset, const char* hex) noexcept {
    const auto n = std::strlen(hex);
    if (!n || n % 2 || n > 64 || offset > bytes.size() || n/2 > bytes.size()-offset) return false;
    unsigned char live[32];
    SIZE_T size{};
    if (!ReadProcessMemory(GetCurrentProcess(),bytes.data()+offset,live,n/2,&size) || size != n/2)
        return false;
    constexpr char digits[] = "0123456789abcdef";
    for (size_t i=0; i<size; ++i)
        if (digits[live[i]>>4] != hex[2*i] || digits[live[i]&15] != hex[2*i+1]) return false;
    return true;
}
inline size_t expectedSize(bool isSteam) noexcept { return isSteam ? 0x1a055000 : 0x1a057000; }
inline bool verified(std::span<unsigned char> bytes, bool isSteam) noexcept {
    if (bytes.size() != expectedSize(isSteam)) return false;
    for (const auto& site : sites)
        if (!match(bytes,isSteam ? site.s : site.u,site.bytes)) return false;
    for (const auto& g : guards)
        if (!match(bytes,isSteam ? g.s : g.u,isSteam && g.alt ? g.alt : g.bytes)) return false;
    return true;
}
inline bool prepare(std::span<unsigned char> bytes, bool isSteam, HookRegistry& hooks) {
    if (!verified(bytes,isSteam)) return false;
    for (const auto& site : sites)
        if (!hooks.require({site.name,bytes.data()+(isSteam ? site.s : site.u),
                            site.detour,site.original,0,16})) return false;
    image = reinterpret_cast<Word>(bytes.data());
    imageSize = bytes.size();
    steam = isSteam;
    return true;
}
inline bool trampoline(const HookSpec& spec) noexcept {
    const size_t n = !std::strcmp(spec.id,"trace.codec") ? 7 : 5;
    const auto code = static_cast<const unsigned char*>(*spec.original);
    if (!code || std::memcmp(code,spec.target,n) || code[n]!=0xff || code[n+1]!=0x25) return false;
    uint32_t displacement;
    void* continuation;
    std::memcpy(&displacement,code+n+2,4);
    std::memcpy(&continuation,code+n+6,8);
    return !displacement && continuation == static_cast<unsigned char*>(spec.target)+n;
}
} // namespace nmb::trace
