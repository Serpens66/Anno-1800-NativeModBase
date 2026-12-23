#include "combat_hooks.h"
#include "delivery.h"
#include "combat_api.h"
#include "module_api.h"
#include <Windows.h>
#include <bcrypt.h>
#include <MinHook.h>
#include <intrin.h>
#include <array>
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
std::array<void*, 4> targets{};
std::array<bool,4> ready{};
std::array<HookSpec,4> hookSpecs{};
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

bool Prepare(bool steam, unsigned char* base) {
    const auto& p = steam ? Steam : Ubisoft;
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
    const bool valid = matches(p.check) && matches(p.type) && matches(p.target) && matches(p.military)
        && matches(p.upgrade) && matches(p.item) && matches(p.buff) && matches(p.primary) && matches(p.secondary);
    if (BCryptCloseAlgorithmProvider(alg,0) < 0 || !valid) return false;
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
}

bool PrepareCombatCapability(const char* id, bool steam, unsigned char* base) {
    size_t index=ready.size();
    if(id && !std::strcmp(id,NMB_CAP_CHAIN_REPLACEMENT)) index=0;
    if(id && !std::strcmp(id,NMB_CAP_FIRE_TARGET)) index=1;
    if(id && !std::strcmp(id,NMB_CAP_ORDERED_TARGET)) index=2;
    if(id && !std::strcmp(id,NMB_CAP_AREA_ONLY_FIRE)) index=3;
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
    const std::array<size_t,4> rvas{p.endStep,p.primary,p.order,p.canAttack};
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
        HookSpec{"combat.can-attack",targets[3],reinterpret_cast<void*>(&fire::Hook),reinterpret_cast<void**>(&fire::original)}};
    prepared=ready[0] && ready[1] && ready[2] && ready[3];
    return true;
}
bool PrepareCombat(bool steam, unsigned char* base) {
    ready.fill(false); targets.fill(nullptr);
    const bool chain=PrepareCombatCapability(NMB_CAP_CHAIN_REPLACEMENT,steam,base);
    const bool fire=PrepareCombatCapability(NMB_CAP_FIRE_TARGET,steam,base);
    const bool order=PrepareCombatCapability(NMB_CAP_ORDERED_TARGET,steam,base);
    const bool area=PrepareCombatCapability(NMB_CAP_AREA_ONLY_FIRE,steam,base);
    return chain && fire && order && area;
}
std::span<const HookSpec> CombatHooks(const char* id) noexcept {
    const char* ids[]{NMB_CAP_CHAIN_REPLACEMENT,NMB_CAP_FIRE_TARGET,NMB_CAP_ORDERED_TARGET,NMB_CAP_AREA_ONLY_FIRE};
    for(size_t i=0;i<ready.size();++i) if(id && !std::strcmp(id,ids[i]) && ready[i]) return {&hookSpecs[i],1};
    return {};
}

bool CreateCombatHooks() {
    if (!prepared) return false;
    for (const auto& spec : hookSpecs)
        if (MH_CreateHook(spec.target,spec.detour,spec.original) != MH_OK) return false;
    return true;
}
void SetCombatDispatch(CombatDispatch callback) { dispatch = callback; }
std::span<void* const> CombatTargets() { return prepared ? std::span<void* const>(targets) : std::span<void* const>{}; }
} // namespace nmb
