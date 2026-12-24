#include "combat_hooks.h"
#include "inland_water.h"
#include "delivery.h"
#include "combat_api.h"
#include "module_api.h"
#include <Windows.h>
#include <bcrypt.h>
#include <MinHook.h>
#include <intrin.h>
#include <array>
#include <cmath>
#include <initializer_list>
#include <cstring>
#include <limits>

namespace nmb {
namespace {
using EndStep = void (*)(void*, detail::ChainEntry*);
using GetPrimary = void* (*)(void*);
using SetOrdered = bool (*)(void*, void*);
using GetProperty = void* (*)(void*, uint16_t, bool);
using HasLos = bool (*)(void*, const float*, uint8_t, void*);
using CanAttack = bool (*)(void*, void*, int);
struct AttackType { int16_t value; uint8_t valid, padding; };
static_assert(sizeof(AttackType) == 4 && offsetof(AttackType, valid) == anno1800::game::CombatAttackType::valid.offset);
using GetAttackType = AttackType* (*)(AttackType*, void*, int);
using ResolveHandle = bool (*)(void*);

EndStep endOriginal = nullptr;
GetPrimary primaryOriginal = nullptr;
SetOrdered orderOriginal = nullptr;
HasLos hasLos = nullptr;
CanAttack canAttack = nullptr;
GetAttackType getAttackType = nullptr;
ResolveHandle resolveHandle = nullptr;
detail::StepDestroy destroySteps = nullptr;
CombatDispatch dispatch = nullptr;
std::array<void*, 6> targets{};
std::array<bool,6> ready{};
std::array<HookSpec,6> hookSpecs{};
std::array<uintptr_t, 2> replacementGuards{};
std::array<uintptr_t, 1> fireGuards{};
bool prepared = false;

void* Property(void* object, uint16_t id) {
    if (!object) return nullptr;
    auto* table = *static_cast<void***>(object);
    return reinterpret_cast<GetProperty>(table[anno1800::game::GameObjectVtable::property.offset / sizeof(void*)])(object, id, false);
}
uint32_t Vote(const char* capability, const void* payload, uint32_t size) noexcept {
    const auto error = GetLastError();
    const auto result = dispatch ? dispatch(capability, payload, size) : 0;
    SetLastError(error);
    return result & NMB_VOTE_DENY;
}

detail::ChainList ReadChains(void* attackable) {
    detail::ChainList list{};
    std::memcpy(&list, static_cast<unsigned char*>(attackable) + anno1800::game::CombatAttackable::chainsBegin.offset, sizeof list);
    return list;
}

__declspec(noinline) void EndHook(void* attackable, detail::ChainEntry* entry) {
    if (!delivery_active()) { endOriginal(attackable, entry); return; }
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    detail::InvokeAuditedVoid(caller, replacementGuards,
        [&] { endOriginal(attackable, entry); }, [&] {
    const auto error = GetLastError();
    if (attackable) {
        auto list = ReadChains(attackable);
        if (detail::ContainsChain(list, entry)) {
            const auto first = reinterpret_cast<uintptr_t>(entry->begin);
            const auto end = reinterpret_cast<uintptr_t>(entry->end);
            const auto capacity = reinterpret_cast<uintptr_t>(entry->capacity);
            if (first && first <= end && end <= capacity
                && (end - first) % sizeof(detail::ChainStep) == 0
                && (capacity - first) % sizeof(detail::ChainStep) == 0 && entry->index >= 0) {
                const auto count = (end - first) / sizeof(detail::ChainStep);
                if (count <= (std::numeric_limits<uint32_t>::max)() && static_cast<uint32_t>(entry->index) < count) {
                    const NmbChainReplacement payload{sizeof payload, entry->group, entry->index,
                        static_cast<uint32_t>(count), entry->begin[entry->index].effect, 0};
                    const auto started = entry->started;
                    if (Vote(NMB_CAP_CHAIN_REPLACEMENT, &payload, sizeof payload) & NMB_VOTE_DENY) {
                        // A callback must not re-enter gameplay, but do not erase a
                        // different entry if unsupported re-entry moved the vector.
                        auto current = ReadChains(attackable);
                        if (detail::ContainsChain(current, entry)
                            && reinterpret_cast<uintptr_t>(entry->begin) == first
                            && reinterpret_cast<uintptr_t>(entry->end) == end
                            && reinterpret_cast<uintptr_t>(entry->capacity) == capacity
                            && entry->group == payload.exclusive_group && entry->index == payload.current_step
                            && entry->started == started && detail::EraseChain(current, entry, destroySteps)) {
                            std::memcpy(static_cast<unsigned char*>(attackable) + anno1800::game::CombatAttackable::chainsEnd.offset, &current.end, sizeof current.end);
                        }
                    }
                }
            }
        }
    }
    SetLastError(error);
    });
}

__declspec(noinline) void* PrimaryHook(void* attacker) {
    if (!delivery_active()) return primaryOriginal(attacker);
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    return detail::InvokeAuditedOriginal(caller, fireGuards,
        [&] { return primaryOriginal(attacker); }, [&](void* target) -> void* {
            const auto error = GetLastError();
            void* result = target;
            if (target && attacker) {
                void* self = nullptr;
                std::memcpy(&self, static_cast<unsigned char*>(attacker) + anno1800::game::CombatComponent::owner.offset, sizeof self);
                if (auto* attackable = Property(self, 0x13b)) {
                    float position[2]{};
                    std::memcpy(&position[0], static_cast<unsigned char*>(target) + anno1800::game::GameObject::positionX.offset, sizeof(float));
                    std::memcpy(&position[1], static_cast<unsigned char*>(target) + anno1800::game::GameObject::positionZ.offset, sizeof(float));
                    const NmbFireTarget payload{sizeof payload, hasLos(attackable, position, 0, target) ? 1u : 0u,
                        Property(self, 0x16f) ? 0u : 1u, 0};
                    if (Vote(NMB_CAP_FIRE_TARGET, &payload, sizeof payload) & NMB_VOTE_DENY) result = nullptr;
                }
            }
            SetLastError(error);
            return result;
        });
}

__declspec(noinline) bool OrderHook(void* queue, void* handle) {
    if (!delivery_active()) return orderOriginal(queue, handle);
    const auto error = GetLastError();
    bool deny = false;
    if (queue && handle && resolveHandle(handle)) {
        void *self = nullptr, *target = nullptr;
        std::memcpy(&self, static_cast<unsigned char*>(queue) + anno1800::game::CombatOrderQueue::owner.offset, sizeof self);
        std::memcpy(&target, static_cast<unsigned char*>(handle) + anno1800::game::CombatTargetHandle::resolved.offset, sizeof target);
        if (self && target) {
            AttackType type{-1, 0, 0};
            getAttackType(&type, self, 0);
            const NmbOrderedTarget payload{sizeof payload, type.value, type.valid ? 1u : 0u,
                canAttack(self, target, 0) ? 1u : 0u};
            deny = (Vote(NMB_CAP_ORDERED_TARGET, &payload, sizeof payload) & NMB_VOTE_DENY) != 0;
        }
    }
    SetLastError(error);
    if (deny) return false;
    return orderOriginal(queue, handle);
}

// A successful mode-5 check still includes the area-only column. Resolve
// the same live rows and first upgrade as Vanilla, without caching across ticks.
namespace fire {
namespace fields = anno1800::game;
using Getter = const void* (*)(const void*);
struct Services {
    GetAttackType type;
    int16_t (*targetType)(void*);
    const void* (*military)();
    Getter upgrade, item, buff;
};
Services api{};
CanAttack original{};
std::array<uintptr_t,2> returns{};

template<class T> T Read(const void* ptr, size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const unsigned char*>(ptr) + offset, sizeof value);
    return value;
}

void* Component(void* object, uint16_t id) {
    auto* table = Read<void**>(object, fields::GameObject::vtable.offset);
    return reinterpret_cast<GetProperty>(table[fields::GameObjectVtable::property.offset / sizeof(void*)])(object,id,true);
}

bool Override(void* source, NmbAreaOnlyFire& event) {
    const auto* list = Component(source,0x34e);
    if (!list) return true;
    const auto begin = Read<uintptr_t>(list,fields::CombatUpgradeList::begin.offset);
    const auto end = Read<uintptr_t>(list,fields::CombatUpgradeList::end.offset);
    if (begin == end) return true;
    if (!begin || end < begin || begin % alignof(void*) || end % alignof(void*)) return false;
    for (auto pos=begin; pos<end; pos+=sizeof(void*)) {
        const auto* asset = Read<const void*>(reinterpret_cast<const void*>(pos),0);
        if (!asset) return false;
        const auto* upgrade = api.upgrade(asset);
        if (!upgrade) continue;
        const auto projectile = Read<uint32_t>(upgrade,fields::CombatUpgradeRecord::projectileOverride.offset);
        if (!projectile) continue;
        event.projectile_override = projectile;
        event.override_is_item = api.item(asset) ? 1u : 0u;
        event.override_is_buff = api.buff(asset) ? 1u : 0u;
        break;
    }
    return true;
}

bool Allow(void* source, void* target) {
    AttackType type{-1,0,0};
    api.type(&type,source,5);
    if (!type.valid || type.value < 0 || type.value > 5) return true;
    auto* attackable = Component(target,0x13b);
    if (!attackable) return true;
    const auto ordinal = api.targetType(attackable);
    if (ordinal < 0 || ordinal > 4) return true;
    const auto* military = api.military();
    if (!military) return true;
    using Row = fields::CombatDamageRow;
    constexpr size_t stride = Row::untargeted.offset + sizeof(uint32_t);
    const auto* row = static_cast<const unsigned char*>(military)
        + fields::MilitaryFeature::canAttackRows.offset + stride * type.value;
    const auto bit = 1u << ordinal;
    if ((Read<uint32_t>(row,Row::targeted.offset) | Read<uint32_t>(row,Row::targetedAuto.offset)) & bit) return true;
    if (!(Read<uint32_t>(row,Row::untargeted.offset) & bit)) return true;
    NmbAreaOnlyFire event{sizeof event,type.value,static_cast<uint32_t>(ordinal),0,0,0};
    if (!Override(source,event)) return true;
    return !Vote(NMB_CAP_AREA_ONLY_FIRE,&event,sizeof event);
}

bool Invoke(uintptr_t caller, void* source, void* target, int mode) {
    const bool allowed = original(source,target,mode);
    if (!allowed || mode != 5 || !source || !target || !detail::AuditedCaller(caller,returns)) return allowed;
    const auto error = GetLastError();
    const bool result = Allow(source,target);
    SetLastError(error);
    return result;
}

__declspec(noinline) bool Hook(void* source, void* target, int mode) {
    if (!delivery_active()) return original(source,target,mode);
    return Invoke(reinterpret_cast<uintptr_t>(_ReturnAddress()),source,target,mode);
}

// Both callers include the mode, direct call and branch on result bit 8.
// The CanAttack span includes the six jump-table entries after RET.
struct Span { size_t rva; ULONG length; const char* hash; };
struct Sites { Span check, type, target, military, upgrade, item, buff, primary, secondary; };
constexpr Sites Ubisoft{
    {0x13b14c0,0x2ac,"fa7a184617f6bb884601f4c35cb31ce1c374dff256a0a42b995d177a98902d61"},
    {0x13b1770,0xed,"7fff8b9781c2e36eb2dbdebd22f77c44963129864e2ad5513458acf2d0f269f9"},
    {0xcef330,0x2e,"58ff4fcf813f32a084bcbb05b783cb7c7d11d200d6aa6940511d8d2810e13335"},
    {0x22bfba0,0x2c,"e0badf4ff93b2733316326265a86f90086a1d57bb72afb94d7ab94755187b6f8"},
    {0x20297e0,0xfd,"de2529e27d53ef422989060931f28342618fab08aeacf6cc320afe0bf0d28815"},
    {0x20249e0,0xfd,"c28939fb8bf269f82ca33e661a3f3aa3fa720c62c9b9bd70328ac1106ffba4ba"},
    {0x20298e0,0xfd,"f350c5c9ef97796985487f65785c3df61b454297db3b40f244daf0a1a02721c4"},
    {0xcf6a2a,0x2c,"e679d2625ec4de0d8925bf8b441c61640b44f43d487294042e0700c6cd3f1b7e"},
    {0xcf67ca,0x2f,"6e1ea9d10a17c757c06008b9614ab2c342dfcb6431b5e4e6bd920d6bcd963293"},
};
constexpr Sites Steam{
    {0x13b4e60,0x2ac,"1cc25beb1beefe52f8a38913deb8cb3456f7dbbbea2c86f334146b403f74ddbe"},
    {0x13b5110,0xed,"83ee6b04a465cb6f3b159b865b84e021b48f50a86d14dc05af1f1042014a88ea"},
    {0xcf2cd0,0x2e,"a8350ce54efe41969db055cd776d51526d3ec796c13c01416d39f142f5bcb1b7"},
    {0x22c3550,0x2c,"d7de3f2d0da647c5b7de670ca063fde2c7c6352831c11f0840edd96bab2f7bf4"},
    {0x202d190,0xfd,"775c464df8cabdaad6ad12ddd0f1aa68d1b1e35a29785bc860d8ec24fe0126e8"},
    {0x2028390,0xfd,"58ceed39b1db91ee7003e30a9fc467486b28755fd7cadf6e7b4f70e79ec2422a"},
    {0x202d290,0xfd,"afcb160ac25ba152e97618fce73a4fed415f8492ab70833fe1a36974f438b327"},
    {0xcfa3ca,0x2c,"e679d2625ec4de0d8925bf8b441c61640b44f43d487294042e0700c6cd3f1b7e"},
    {0xcfa16a,0x2f,"6e1ea9d10a17c757c06008b9614ab2c342dfcb6431b5e4e6bd920d6bcd963293"},
};

bool Verified(unsigned char* base,std::initializer_list<Span> spans) {
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0) < 0) return false;
    const auto matches = [&](const Span& s) {
        unsigned char digest[32]{};
        if (BCryptHash(alg,nullptr,0,base+s.rva,s.length,digest,sizeof digest) < 0) return false;
        constexpr char hex[] = "0123456789abcdef";
        for (size_t i=0;i<sizeof digest;++i)
            if (s.hash[2*i]!=hex[digest[i]>>4] || s.hash[2*i+1]!=hex[digest[i]&15]) return false;
        return true;
    };
    bool valid=true;
    for (const auto& entry:spans) if (!matches(entry)) { valid=false; break; }
    return BCryptCloseAlgorithmProvider(alg,0)>=0 && valid;
}

bool Prepare(bool steam, unsigned char* base) {
    const auto& p = steam ? Steam : Ubisoft;
    if (!Verified(base,{p.check,p.type,p.target,p.military,p.upgrade,p.item,p.buff,p.primary,p.secondary})) return false;
    api = {reinterpret_cast<GetAttackType>(base+p.type.rva),
        reinterpret_cast<decltype(api.targetType)>(base+p.target.rva),
        reinterpret_cast<decltype(api.military)>(base+p.military.rva),
        reinterpret_cast<Getter>(base+p.upgrade.rva),reinterpret_cast<Getter>(base+p.item.rva),
        reinterpret_cast<Getter>(base+p.buff.rva)};
    returns = {reinterpret_cast<uintptr_t>(base+p.primary.rva+0x12),
        reinterpret_cast<uintptr_t>(base+p.secondary.rva+0x19)};
    return true;
}
} // namespace fire

// HasLOS rejects bit 62 before it examines terrain. A missing identity
// also gives us no basis to change the native target or reservation.
bool SightTargetEligible(const void* target) {
    const auto id=fire::Read<uint64_t>(target,anno1800::game::GameObject::identity.offset);
    return id && !(id & (uint64_t{1}<<62));
}

// The only admitted caller owns both local outputs. A secondary query has
// a different return address and no reservation byte.
namespace reservation {
using Track = bool (*)(void*,void*,int32_t*,uint8_t*);
Track original{};
HasLos sight{};
uint32_t (*nextIndex)(void*){};
unsigned char* clockSlot{};
uintptr_t returnSite{};

bool Eligible(uintptr_t caller, uintptr_t frame, void* attacker, void* target,
              int32_t* slot, uint8_t* reserved) {
    // FireTick RSP after its prologue. Verify both stack arguments before
    // reading snapshots. The diagnostic branch never reaches this call.
    if (!returnSite || caller!=returnSite || !frame || !attacker || !target ||
        reinterpret_cast<uintptr_t>(slot)!=frame+0x64 ||
        reinterpret_cast<uintptr_t>(reserved)!=frame+0x61) return false;
    const auto* locals=reinterpret_cast<const void*>(frame);
    if (*slot<0 || *slot>2 || *reserved!=1 || fire::Read<void*>(locals,0x58)!=target ||
        fire::Read<void*>(locals,0x360)!=attacker ||
        fire::Read<uint8_t>(locals,0x368)!=1 ||
        (*slot!=1 && fire::Read<uint8_t>(locals,0x44)!=1) ||
        (*slot!=0 && fire::Read<uint8_t>(locals,0x378)!=1)) return false;
    auto* owner=fire::Read<void*>(attacker,anno1800::game::CombatComponent::owner.offset);
    auto* clock=fire::Read<void*>(clockSlot,0);
    if (!owner || !clock) return false;
    // Match the native unsigned 32-bit schedule. No new polling loop.
    const auto id=fire::Read<uint32_t>(owner,anno1800::game::GameObject::identity.offset);
    if ((13u*id + nextIndex(clock))%12u) return false;
    if (!SightTargetEligible(target)) return false;
    auto* victim=Property(target,0x13b);
    if (!victim || fire::Read<void*>(victim,anno1800::game::CombatComponent::owner.offset)!=target ||
        !fire::Read<void*>(victim,anno1800::game::CombatAttackable::cache.offset)) return false;
    const float position[]{fire::Read<float>(owner,anno1800::game::GameObject::positionX.offset),
                           fire::Read<float>(owner,anno1800::game::GameObject::positionZ.offset)};
    if (!std::isfinite(position[0]) || !std::isfinite(position[1]) ||
        !std::isfinite(fire::Read<float>(target,anno1800::game::GameObject::positionX.offset)) ||
        !std::isfinite(fire::Read<float>(target,anno1800::game::GameObject::positionZ.offset))) return false;
    if (sight(victim,position,0,owner)) return false;
    const NmbFireReservation event{sizeof event,static_cast<uint32_t>(*slot),0,0};
    return Vote(NMB_CAP_FIRE_RESERVATION,&event,sizeof event)!=0;
}

bool Invoke(uintptr_t caller,uintptr_t frame,void* attacker,void* target,int32_t* slot,uint8_t* reserved) {
    const bool aligned=original(attacker,target,slot,reserved);
    if (!aligned || caller!=returnSite) return aligned;
    const auto error=GetLastError();
    const bool release=Eligible(caller,frame,attacker,target,slot,reserved);
    SetLastError(error);
    if (!release) return aligned;
    // Front/TurretFixed get one pass with no slot. For Side, slot 2 and
    // reserved=1 grant one pass but exclude neither real broadside (0/1).
    // No primary launch can consume this sentinel because alignment is false.
    *slot=(*slot==2) ? -1 : 2;
    return false;
}

__declspec(noinline) bool Hook(void* attacker,void* target,int32_t* slot,uint8_t* reserved) {
    if (!delivery_active()) return original(attacker,target,slot,reserved);
    return Invoke(reinterpret_cast<uintptr_t>(_ReturnAddress()),
        reinterpret_cast<uintptr_t>(_AddressOfReturnAddress())+sizeof(void*),attacker,target,slot,reserved);
}

struct Sites {
    fire::Span tick,tracking,los,index;
    size_t clock;
};
constexpr Sites Ubisoft{
    {0xcf5fe0,0x9ac,"3f191bc5a7601fb92555226d74ac5024261b8d1903be6b884da29a0fad251a93"},
    {0xcfc790,0x395,"235f5b8bd6e541faaf8c965115874ff44aed55327c7b8944c7f5379e5b0a65c7"},
    {0xcf3550,0x762,"77a44213a11cd561de28bd745c43cf3e33652f6b77786ca3e892a1f239dcc065"},
    {0x720ea0,0x4b,"0d606fb26981cbc0ee4c0b2768146be1710a5c82ff56eed4ba5a476a6fd2ad0e"},0x62b6f68};
constexpr Sites Steam{
    {0xcf9980,0x9ac,"b19b79178b84ee78a7b391196caadae2b8f4b6c92449091f4a14e8fbad2e428d"},
    {0xd00130,0x395,"fd014b64f7e7df9aa2882c7f43580bff9202a360f02e00e3257ccf362096ad98"},
    {0xcf6ef0,0x762,"25f897d21de3b5f8886ee702b6d622486662844fedc5003e7bc7104385d442d0"},
    {0x724180,0x4b,"0d606fb26981cbc0ee4c0b2768146be1710a5c82ff56eed4ba5a476a6fd2ad0e"},0x62bc248};
bool Prepare(bool steam,unsigned char* base) {
    const auto& p=steam?Steam:Ubisoft;
    if (!fire::Verified(base,{p.tick,p.tracking,p.los,p.index})) return false;
    returnSite=reinterpret_cast<uintptr_t>(base+p.tick.rva+0x427);
    sight=reinterpret_cast<HasLos>(base+p.los.rva);
    clockSlot=base+p.clock;
    nextIndex=reinterpret_cast<decltype(nextIndex)>(base+p.index.rva);
    return true;
}
} // namespace reservation

namespace idle {
using Rank = void* (*)(void*,void*,uintptr_t,uintptr_t,uint8_t);
Rank original{};
bool stationaryEnabled{}, waterEnabled{}, waterReady{};
bool inlandReady{},inlandEnabled{},winnerEnabled{};
inland::Services maps{};
bool PrepareInland(bool steam,unsigned char* base) {
    const fire::Span world=steam
        ? fire::Span{0x231c50,0x5d,"0bf504a2db42174120d777d9cc1f026970580b320a1a17992d82e29e6ee662f8"}
        : fire::Span{0x22e860,0x5d,"2f109d7a15b361bcecea1b55158051ef43c352d3d8642527acce718d097a7c6d"};
    const fire::Span path=steam
        ? fire::Span{0x8cb830,0x5d,"2dc6fe5d6fda9cb24ace77e1fab731df88c03844a2eb63e934ea0cc420786217"}
        : fire::Span{0x8c7ee0,0x5d,"13b36bac8a3dc83442451d9fafc8196823d9f5520f4058659f1cd4aee55b0c66"};
    const fire::Span building=steam
        ? fire::Span{0x200b690,0xfd,"0612a77eec2803dd34fa0c6c2c2ffda3d700a7f057b42e83bd7d54bc346dc812"}
        : fire::Span{0x2007ce0,0xfd,"e39619fcebd7ceed1a90526639f447f897e80cb3ed1e660a33e97a337c27bb70"};
    if (!fire::Verified(base,{world,path,building,
        {steam?0x1be4060u:0x1be06a0u,0x1a,"a97406da87612bc9b920fe891a58913eae29f56eaec0657d59ade501b76615fc"},
        {steam?0x1be4120u:0x1be0760u,0x80,"a1832a8318fe1f6dafa3e3bfda1c49171c77996a7459849f79ec4d9ce046ac78"},
        {steam?0x1c038b0u:0x1bffef0u,0xc6,"32f7368d6b6b4943f9cf1a6ed9ffdea7262efd50ccae1d46d04b9bfef24b5837"}})) return false;
    maps={reinterpret_cast<decltype(maps.world)>(base+world.rva),
          reinterpret_cast<decltype(maps.manager)>(base+path.rva),
          reinterpret_cast<decltype(maps.building)>(base+building.rva),
          base+(steam?0x51e3188:0x51dfa88),base+(steam?0x51e30b8:0x51dfb78),base+(steam?0x51e31e0:0x51dfae0)};
    return true;
}
const void* (*walkingConfig)(const void*){};
constexpr fire::Span walkingUbi{0x200d7e0,0xfd,"95e05d5660d1414a3f5a89e15d4f2e65f0ea71d9a1c0526fc7e447d65c3c0a23"};
constexpr fire::Span walkingSteam{0x2011190,0xfd,"3442053d104f2b3c849abef3b20e2c68b2553bf405f3858039f2edd3036462ad"};
HasLos sight{};
float (*rangeOf)(void*){};
uintptr_t returnSite{};

struct Sites { fire::Span rank, search, collect, range, config, arithmetic; };
constexpr Sites Ubisoft{
    {0xcf6b80,0x2f9,"8594ed0751f6607a3d818157d8c125552815d386fdce980d1815069ea6e93e05"},
    {0xd29f40,0x80e,"4b0b5ebf9e9f0bc69836b3a877138b8ee7d409b4c72d750b29191e4b008029bc"},
    {0xcf7b40,0x924,"fc51baacaa5e0c997f05537a98953d8b1d3ac26c6f238f534a968a0a024df305"},
    {0xcf7230,0x6b,"868a3c6da7f6b8ee237dd3e5556dd5e3ddc934dd96085a2a43c2c1e71974b8bb"},
    {0x200a4e0,0xfd,"e296a6674c635d516ade6abdf66fb0121493986888e4077fcbff797c1cc97cdd"},
    {0x20677c0,0x1db,"0f13fc4995caab83acfb1f88573fd8dbcfd6c0bd30087b527db1d5254cc63556"}};
constexpr Sites Steam{
    {0xcfa520,0x2f9,"021cd55480d92cea7ce01574f1e3ad85761f4b9d56dcc6bbcb427f5b6d4de93c"},
    {0xd2d8e0,0x80e,"ebc8ab186c510dfc1b9e7f7e05b44e5f725f605eafbbd13c73c896711c99d825"},
    {0xcfb4e0,0x924,"1b2b81deb0100c7a9e71730952144b37aadcc93b0bdc4a6db28b5b5d7584ac48"},
    {0xcfabd0,0x6b,"4311367e6d6a1dd552f5df3b514a0b560c181839849159755283a2c0d2ba1f7d"},
    {0x200de90,0xfd,"41bf9099b8a8c74943306289ed37292af0cff54d5f6b35f643e9a337bab8de5e"},
    {0x206b170,0x1db,"39092a5b509a22155801b3abe429da5bb982e5f21ff11a88acf9dbc0efb2dea4"}};

bool Prepare(bool steam,unsigned char* base) {
    const auto& p=steam?Steam:Ubisoft;
    const auto& los=(steam?reservation::Steam:reservation::Ubisoft).los;
    if (!fire::Verified(base,{p.rank,p.search,p.collect,p.range,p.config,p.arithmetic,los})) return false;
    returnSite=reinterpret_cast<uintptr_t>(base+p.search.rva+0x22a);
    sight=reinterpret_cast<HasLos>(base+los.rva);
    rangeOf=reinterpret_cast<decltype(rangeOf)>(base+p.range.rva);
    return true;
}

// The original ranker only reads +40 and its begin/end pair. Keep the
// native container and the order of its entries untouched.
struct Candidates {
    void* items[8]{};
    void* bounds[2]{};
    struct View { unsigned char pad[0x40]; void* range; } view{};
};
static_assert(offsetof(Candidates::View,range)==anno1800::game::CombatSearchCandidates::range.offset);

bool Unassigned(void* owner) {
    using namespace anno1800::game;
    using fire::Read;
    // Keep active orders off the asset, range and visibility paths.
    auto* queue=Property(owner,0x141);
    if (!queue || Read<void*>(queue,CombatOrderQueue::owner.offset)!=owner ||
        Read<uint8_t>(queue,CombatCommandQueue::commandMode.offset) ||
        Read<uint64_t>(queue,CombatSearchQueue::target.offset) ||
        Read<uint64_t>(queue,CombatSearchQueue::count.offset) ||
        Read<uint8_t>(queue,CombatSearchQueue::executing.offset)) return false;
    auto* head=Read<void*>(queue,CombatSearchQueue::sentinel.offset);
    if (!head || Read<void*>(head,0)!=head) return false;
    return true;
}

// Legacy subscriptions retain their count snapshot. A shared invocation
// must never spend a second map or visibility budget on a post-rank retry.
bool Filter(void* attacker,void* input,Candidates& out,uint8_t gate,bool& spent) {
    using namespace anno1800::game;
    using fire::Read;
    if (!attacker || !input || Read<uint64_t>(attacker,CombatSearchAttacker::primary.offset)) return false;
    auto* list=Read<void*>(input,CombatSearchCandidates::range.offset);
    if (!list) return false;
    const auto first=Read<uintptr_t>(list,0), last=Read<uintptr_t>(list,sizeof(void*));
    if (!first || last<=first || first%alignof(void*) || last%alignof(void*) ||
        last-first>sizeof out.items || last-first<2*sizeof(void*)) return false;
    const auto count=static_cast<uint32_t>((last-first)/sizeof(void*));
    auto* owner=Read<void*>(attacker,CombatComponent::owner.offset);
    if (!owner) return false;
    if (!Unassigned(owner)) return false;
    auto* asset=Read<void*>(owner,CombatSearchOwner::asset.offset);
    if (!asset) return false;
    auto* walking=Property(owner,0x16f);
    if (walking) {
        if ((!waterEnabled && !inlandEnabled) || !walkingConfig || Read<void*>(walking,CombatComponent::owner.offset)!=owner) return false;
        const auto* config=walkingConfig(asset);
        // PathPlannerLayer Water is index 2. A missing component is not a water vessel.
        if (!config || Read<int16_t>(config,CombatWalkingConfig::tableIndex.offset)!=2) return false;
    } else if (!stationaryEnabled) return false;

    const float pos[]{Read<float>(owner,GameObject::positionX.offset),Read<float>(owner,GameObject::positionZ.offset)};
    const float range=rangeOf(attacker);
    if (!(range>0) || !std::isfinite(range*range)) return false;
    void* victims[8]{};
    void* distant[2]{};
    unsigned farCount=0;
    // Validate the whole list before any query can expand an existing cache.
    for (uint32_t i=0;i<count;++i) {
        auto* obj=Read<void*>(reinterpret_cast<void*>(first),i*sizeof(void*));
        if (!obj || obj==owner) return false;
        // The assignment setter requires Walking on at least one endpoint.
        if (!walking && !Property(obj,0x16f)) return false;
        if (!SightTargetEligible(obj)) return false;
        const float x=Read<float>(obj,GameObject::positionX.offset)-pos[0];
        const float z=Read<float>(obj,GameObject::positionZ.offset)-pos[1];
        const float squared=x*x+z*z;
        if (!std::isfinite(squared)) return false;
        const bool outsideRange=squared>range*range;
        // A nonzero ranker gate already excludes distant candidates.
        if (outsideRange && (!walking || !inlandEnabled || gate || farCount>=2)) return false;
        auto* victim=Property(obj,0x13b);
        if (!victim || Read<void*>(victim,CombatComponent::owner.offset)!=obj ||
            (Read<uint8_t>(victim,CombatSearchAttackable::assignmentFlags.offset)&4)) return false;
        if (outsideRange) {
            if (Property(obj,0x16f)) return false;
            distant[farCount++]=obj;
        } else {
            if (!Read<void*>(victim,CombatAttackable::cache.offset)) return false;
            victims[i]=victim;
        }
    }
    if (walking && !farCount && !waterEnabled) return false;
    if (farCount==count || (winnerEnabled && farCount>1)) return false;
    spent=true;
    // Keep the entire native batch on any uncertain or potentially reachable candidate.
    for (unsigned i=0;i<farCount;++i) {
        const auto* obj=distant[i];
        const auto* config=Read<void*>(obj,CombatSearchOwner::asset.offset);
        if (!config || !maps.building(config) || !inland::NoWater(maps,
                Read<float>(obj,GameObject::positionX.offset),Read<float>(obj,GameObject::positionZ.offset),range)) return false;
    }
    uint32_t kept=0;
    for (uint32_t i=0;i<count;++i)
        if (victims[i] && sight(victims[i],pos,0,owner))
            out.items[kept++]=Read<void*>(victims[i],CombatComponent::owner.offset);
    if (!kept || kept==count) return false;
    const NmbIdleSearch event{sizeof event,count,kept,0};
    const char* capability=farCount?NMB_CAP_IDLE_INLAND_SEARCH:
        (walking?NMB_CAP_IDLE_WATER_SEARCH:NMB_CAP_IDLE_SEARCH);
    if (!Vote(capability,&event,sizeof event)) return false;
    out.bounds[0]=out.items;
    out.bounds[1]=out.items+kept;
    out.view.range=out.bounds;
    return true;
}

// The original has already ranked the full list once. These records are
// borrowed only until the synchronous return to FindNewAttackTarget.
struct Alternative { void* object; float squared; bool armed; };
constexpr unsigned SightBudget=16;

void* PreferVisible(void* attacker,void* input,void* winner,uint8_t gate) {
    using namespace anno1800::game;
    using fire::Read;
    if (!winner || !attacker || !input || Read<uint64_t>(attacker,CombatSearchAttacker::primary.offset)) return winner;
    auto* owner=Read<void*>(attacker,CombatComponent::owner.offset);
    if (!owner || owner==winner || !Unassigned(owner)) return winner;
    auto* list=Read<void*>(input,CombatSearchCandidates::range.offset);
    if (!list) return winner;
    const auto first=Read<uintptr_t>(list,0), last=Read<uintptr_t>(list,sizeof(void*));
    if (!first || last<=first || first%alignof(void*) || last%alignof(void*) ||
        last-first<2*sizeof(void*)) return winner;
    const auto count=(last-first)/sizeof(void*);
    auto* asset=Read<void*>(owner,CombatSearchOwner::asset.offset);
    if (!asset || !SightTargetEligible(winner)) return winner;
    auto* walking=Property(owner,0x16f);
    if (walking) {
        if (Read<void*>(walking,CombatComponent::owner.offset)!=owner) return winner;
        auto* config=walkingConfig(asset);
        if (!config || Read<int16_t>(config,CombatWalkingConfig::tableIndex.offset)!=2) return winner;
    }
    const float pos[]{Read<float>(owner,GameObject::positionX.offset),Read<float>(owner,GameObject::positionZ.offset)};
    const float range=rangeOf(attacker), limit=range*range;
    if (!(range>0) || !std::isnormal(limit)) return winner;
    auto distance=[&](void* obj) {
        const float x=Read<float>(obj,GameObject::positionX.offset)-pos[0];
        const float z=Read<float>(obj,GameObject::positionZ.offset)-pos[1];
        return x*x+z*z;
    };
    auto target=[&](void* obj,bool needSight)->void* {
        if (!SightTargetEligible(obj) || (!walking && !Property(obj,0x16f))) return nullptr;
        auto* victim=Property(obj,0x13b);
        if (!victim || Read<void*>(victim,CombatComponent::owner.offset)!=obj ||
            (Read<uint8_t>(victim,CombatSearchAttackable::assignmentFlags.offset)&4) ||
            (needSight && !Read<void*>(victim,CombatAttackable::cache.offset))) return nullptr;
        return victim;
    };
    const float distanceToWinner=distance(winner);
    if (!std::isfinite(distanceToWinner)) return winner;
    const bool remote=distanceToWinner>limit;
    unsigned queries=0;
    if (remote) {
        if (gate || !walking || Property(winner,0x16f) || !target(winner,false)) return winner;
        auto* config=Read<void*>(winner,CombatSearchOwner::asset.offset);
        if (!config || !maps.building(config)) return winner;
    } else {
        auto* victim=target(winner,true);
        if (!victim || sight(victim,pos,0,owner)) return winner;
        ++queries;
    }

    // Empty IDs leave Attacker priority, squared distance and stable input
    // order. If a distant candidate won, every nearer candidate is unarmed.
    Alternative best[SightBudget];
    unsigned used=0;
    const unsigned capacity=SightBudget-queries;
    for (size_t i=0;i<count;++i) {
        auto* obj=Read<void*>(reinterpret_cast<void*>(first),i*sizeof(void*));
        if (!obj || obj==owner) return winner;
        if (obj==winner) continue;
        const float d=distance(obj);
        if (!std::isfinite(d)) return winner;
        if (d>limit) continue;
        const bool armed=!remote && fire::Component(obj,0x13c)!=nullptr;
        auto better=[&](const Alternative& other) {
            return armed!=other.armed ? armed : d<other.squared;
        };
        if (used==capacity && !better(best[used-1])) continue;
        unsigned j=used<capacity ? used++ : capacity-1;
        while (j && better(best[j-1])) { best[j]=best[j-1]; --j; }
        best[j]={obj,d,armed};
    }
    if (!used) return winner;
    if (remote && !inland::NoWater(maps,Read<float>(winner,GameObject::positionX.offset),
            Read<float>(winner,GameObject::positionZ.offset),range)) return winner;
    for (unsigned i=0;i<used;++i) {
        auto* victim=target(best[i].object,true);
        if (!victim) return winner;
        ++queries;
        if (!sight(victim,pos,0,owner)) continue;
        const NmbIdleWinner event{sizeof event,queries,unsigned(remote),0};
        return Vote(NMB_CAP_IDLE_WINNER,&event,sizeof event) ? best[i].object : winner;
    }
    return winner;
}

void* Invoke(uintptr_t caller,void* attacker,void* list,uintptr_t a,uintptr_t b,uint8_t gate) {
    if (caller!=returnSite || !returnSite || gate>1) return original(attacker,list,a,b,gate);
    Candidates local{};
    bool spent=false;
    if (stationaryEnabled || waterEnabled || inlandEnabled) {
        const auto error=GetLastError();
        if (Filter(attacker,list,local,gate,spent)) list=&local.view;
        SetLastError(error);
    }
    void* winner=original(attacker,list,a,b,gate);
    if (!winnerEnabled || spent || !winner) return winner;
    const auto error=GetLastError();
    auto* result=PreferVisible(attacker,list,winner,gate);
    SetLastError(error);
    return result;
}
__declspec(noinline) void* Hook(void* attacker,void* list,uintptr_t a,uintptr_t b,uint8_t gate) {
    if (!delivery_active()) return original(attacker,list,a,b,gate);
    return Invoke(reinterpret_cast<uintptr_t>(_ReturnAddress()),attacker,list,a,b,gate);
}
} // namespace idle

struct Profile {
    size_t endStep, primary, order, hasLos, canAttack, attackType, resolve;
    std::array<size_t, 2> replacementCalls;
    size_t fireCall;
};
constexpr Profile ubisoft{0xceef20, 0xcf6e80, 0xd28750, 0xcf3550, 0x13b14c0, 0x13b1770, 0xade000,
    {0xd8b856, 0xd8babc}, 0xcf6087};
constexpr Profile steamProfile{0xcf28c0, 0xcfa820, 0xd2c0f0, 0xcf6ef0, 0x13b4e60, 0x13b5110, 0xae19a0,
    {0xd8f1f6, 0xd8f45c}, 0xcf9a27};

template<size_t N>
bool Check(const unsigned char* base, size_t rva, const unsigned char (&bytes)[N]) {
    return std::memcmp(base + rva, bytes, N) == 0;
}
bool CallTo(const unsigned char* base, size_t call, size_t target) {
    if (base[call] != 0xe8) return false;
    int32_t rel = 0;
    std::memcpy(&rel, base + call + 1, sizeof rel);
    return static_cast<int64_t>(call) + 5 + rel == static_cast<int64_t>(target);
}
} // namespace

void ReserveCombatSites(HookRegistry& reserved, unsigned char* base, bool steam) {
    const auto& p = steam ? steamProfile : ubisoft;
    for (auto rva : {p.endStep,p.primary,p.order,p.canAttack}) reserved.reserve(base + rva);
    reserved.reserve(base+(steam?reservation::Steam:reservation::Ubisoft).tracking.rva);
    reserved.reserve(base+(steam?idle::Steam:idle::Ubisoft).rank.rva);
}

bool PrepareCombatCapability(const char* id, bool steam, unsigned char* base) {
    if (id && (!std::strcmp(id,NMB_CAP_IDLE_INLAND_SEARCH) || !std::strcmp(id,NMB_CAP_IDLE_WINNER))) {
        idle::inlandReady=base && idle::PrepareInland(steam,base) &&
            PrepareCombatCapability(NMB_CAP_IDLE_WATER_SEARCH,steam,base);
        return idle::inlandReady;
    }
    if (id && !std::strcmp(id,NMB_CAP_IDLE_WATER_SEARCH)) {
        idle::waterReady=false;
        const auto& getter=steam?idle::walkingSteam:idle::walkingUbi;
        if (!base || !fire::Verified(base,{getter}) || !PrepareCombatCapability(NMB_CAP_IDLE_SEARCH,steam,base)) return false;
        idle::walkingConfig=reinterpret_cast<decltype(idle::walkingConfig)>(base+getter.rva);
        idle::waterReady=true;
        return true;
    }
    size_t index=ready.size();
    if(id && !std::strcmp(id,NMB_CAP_CHAIN_REPLACEMENT)) index=0;
    if(id && !std::strcmp(id,NMB_CAP_FIRE_TARGET)) index=1;
    if(id && !std::strcmp(id,NMB_CAP_ORDERED_TARGET)) index=2;
    if(id && !std::strcmp(id,NMB_CAP_AREA_ONLY_FIRE)) index=3;
    if(id && !std::strcmp(id,NMB_CAP_FIRE_RESERVATION)) index=4;
    if(id && !std::strcmp(id,NMB_CAP_IDLE_SEARCH)) index=5;
    if(index==ready.size()) return false;
    prepared=false; ready[index]=false; targets[index]=nullptr;
    if (!base) return false;
    const auto& p = steam ? steamProfile : ubisoft;
    static constexpr unsigned char endBytes[]{0x40,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0x48,0x8b,0x49,0x08,0x48,0x85,0xc9};
    static constexpr unsigned char primaryBytes[]{0x40,0x53,0x48,0x83,0xec,0x20,0x0f,0xb7,0x41,0x1c,0x48,0x8b,0xd9,0x0f,0xb7,0x51};
    static constexpr unsigned char orderBytes[]{0x48,0x89,0x5c,0x24,0x20,0x56,0x57,0x41,0x57,0x48,0x83,0xec,0x60,0x48,0x8b,0xd9};
    static constexpr unsigned char losBytes[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x44,0x88,0x40,0x18,0x55,0x56,0x57,0x41,0x54};
    static constexpr unsigned char attackBytes[]{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57};
    static constexpr unsigned char typeBytes[]{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xfa,0x48,0x8b,0xd9};
    static constexpr unsigned char resolveBytes[]{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57,0x41,0x56,0x48,0x83};
    static constexpr unsigned char dtorBytes[]{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x48,0x8b,0x09,0x48,0x85,0xc9,0x74};
    // Guard the argument setup and continuation as well as each relative call.
    // These local instruction bytes are equal in the two audited profiles.
    static constexpr unsigned char replacement1Before[]{0xbf,0x02,0x00,0x00,0x00,0xeb,0x14,0x49,0x8b,0xd0,0x49,0x8b,0xcd};
    static constexpr unsigned char replacement1After[]{0xbf,0x01,0x00,0x00,0x00,0xeb,0x02,0x33,0xff,0x83,0xff,0x02};
    static constexpr unsigned char replacement2Before[]{0x41,0xbe,0x02,0x00,0x00,0x00,0xeb,0x11,0x49,0x8b,0xd0,0x49,0x8b,0xcd};
    static constexpr unsigned char replacement2After[]{0x41,0xbe,0x01,0x00,0x00,0x00,0x41,0x83,0xfe,0x02};
    static constexpr unsigned char fireBefore[]{0x48,0x8b,0x98,0x10,0x02,0x00,0x00,0x48,0x85,0xdb,0x0f,0x84,0x08,0x09,0x00,0x00,0x49,0x8b,0xcc};
    static constexpr unsigned char fireAfter[]{0x48,0x89,0x44,0x24,0x58,0x48,0x85,0xc0,0x0f,0x95,0x85,0x70,0x02,0x00,0x00};
    if(index==0 && (!Check(base,p.replacementCalls[0]-sizeof replacement1Before,replacement1Before)
        || !Check(base,p.replacementCalls[0]+5,replacement1After)
        || !Check(base,p.replacementCalls[1]-sizeof replacement2Before,replacement2Before)
        || !Check(base,p.replacementCalls[1]+5,replacement2After)
        || !Check(base,p.endStep,endBytes) || !Check(base,0x82530,dtorBytes)
        || !CallTo(base,p.replacementCalls[0],p.endStep) || !CallTo(base,p.replacementCalls[1],p.endStep))) return false;
    if(index==1 && (!Check(base,p.fireCall-sizeof fireBefore,fireBefore) || !Check(base,p.fireCall+5,fireAfter)
        || !Check(base,p.primary,primaryBytes) || !Check(base,p.hasLos,losBytes) || !CallTo(base,p.fireCall,p.primary))) return false;
    if(index==2 && (!Check(base,p.order,orderBytes) || !Check(base,p.canAttack,attackBytes)
        || !Check(base,p.attackType,typeBytes) || !Check(base,p.resolve,resolveBytes))) return false;
    if(index==3 && (!fire::Prepare(steam,base) || p.canAttack != (steam ? fire::Steam : fire::Ubisoft).check.rva)) return false;
    if(index==4 && !reservation::Prepare(steam,base)) return false;
    if(index==5 && !idle::Prepare(steam,base)) return false;
    const std::array<size_t,6> rvas{p.endStep,p.primary,p.order,p.canAttack,
        (steam?reservation::Steam:reservation::Ubisoft).tracking.rva,(steam?idle::Steam:idle::Ubisoft).rank.rva};
    targets[index]=base+rvas[index];
    if(index==0) {
        for(size_t i=0;i<replacementGuards.size();++i) replacementGuards[i]=reinterpret_cast<uintptr_t>(base+p.replacementCalls[i]+5);
        destroySteps=reinterpret_cast<detail::StepDestroy>(base+0x82530);
    }
    if(index==1) {
        fireGuards[0]=reinterpret_cast<uintptr_t>(base+p.fireCall+5);
        hasLos=reinterpret_cast<HasLos>(base+p.hasLos);
    }
    if(index==2) {
        canAttack=reinterpret_cast<CanAttack>(base+p.canAttack);
        getAttackType=reinterpret_cast<GetAttackType>(base+p.attackType);
        resolveHandle=reinterpret_cast<ResolveHandle>(base+p.resolve);
    }
    ready[index]=true;
    hookSpecs={HookSpec{"attackable.end-step",targets[0],reinterpret_cast<void*>(&EndHook),reinterpret_cast<void**>(&endOriginal)},
        HookSpec{"attacker.primary",targets[1],reinterpret_cast<void*>(&PrimaryHook),reinterpret_cast<void**>(&primaryOriginal)},
        HookSpec{"command.ordered-target",targets[2],reinterpret_cast<void*>(&OrderHook),reinterpret_cast<void**>(&orderOriginal)},
        HookSpec{"combat.can-attack",targets[3],reinterpret_cast<void*>(&fire::Hook),reinterpret_cast<void**>(&fire::original)},
        HookSpec{"attacker.tracking",targets[4],reinterpret_cast<void*>(&reservation::Hook),reinterpret_cast<void**>(&reservation::original)},
        HookSpec{"attacker.idle-rank",targets[5],reinterpret_cast<void*>(&idle::Hook),reinterpret_cast<void**>(&idle::original)}};
    prepared=ready[0] && ready[1] && ready[2] && ready[3] && ready[4] && ready[5];
    return true;
}
bool PrepareCombat(bool steam, unsigned char* base) {
    ready.fill(false); targets.fill(nullptr);
    const bool chain=PrepareCombatCapability(NMB_CAP_CHAIN_REPLACEMENT,steam,base);
    const bool fire=PrepareCombatCapability(NMB_CAP_FIRE_TARGET,steam,base);
    const bool order=PrepareCombatCapability(NMB_CAP_ORDERED_TARGET,steam,base);
    const bool area=PrepareCombatCapability(NMB_CAP_AREA_ONLY_FIRE,steam,base);
    const bool tracking=PrepareCombatCapability(NMB_CAP_FIRE_RESERVATION,steam,base);
    const bool search=PrepareCombatCapability(NMB_CAP_IDLE_SEARCH,steam,base);
    const bool water=PrepareCombatCapability(NMB_CAP_IDLE_WATER_SEARCH,steam,base);
    const bool inland=PrepareCombatCapability(NMB_CAP_IDLE_INLAND_SEARCH,steam,base);
    return chain && fire && order && area && tracking && search && water && inland;
}
std::span<const HookSpec> CombatHooks(const char* id) noexcept {
    if (id && (!std::strcmp(id,NMB_CAP_IDLE_INLAND_SEARCH) || !std::strcmp(id,NMB_CAP_IDLE_WINNER)) && idle::inlandReady && idle::waterReady && ready[5]) return {&hookSpecs[5],1};
    if (id && !std::strcmp(id,NMB_CAP_IDLE_WATER_SEARCH) && idle::waterReady && ready[5]) return {&hookSpecs[5],1};
    const char* ids[]{NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_TARGET,NMB_CAP_ORDERED_TARGET,NMB_CAP_AREA_ONLY_FIRE,NMB_CAP_FIRE_RESERVATION,NMB_CAP_IDLE_SEARCH};
    for(size_t i=0;i<ready.size();++i) if(id && !std::strcmp(id,ids[i]) && ready[i]) return {&hookSpecs[i],1};
    return {};
}

bool CreateCombatHooks() {
    if (!prepared) return false;
    for (const auto& spec : hookSpecs)
        if (MH_CreateHook(spec.target,spec.detour,spec.original) != MH_OK) return false;
    return true;
}
void SetIdleSearchDelivery(bool stationary,bool water,bool inlandSearch,bool winner) noexcept {
    idle::winnerEnabled=winner && idle::inlandReady && idle::waterReady;
    idle::inlandEnabled=inlandSearch && idle::inlandReady && idle::waterReady;
    idle::stationaryEnabled=stationary;
    idle::waterEnabled=water && idle::waterReady;
}
void SetCombatDispatch(CombatDispatch callback) { dispatch = callback; }
std::span<void* const> CombatTargets() { return prepared ? std::span<void* const>(targets) : std::span<void* const>{}; }
} // namespace nmb
