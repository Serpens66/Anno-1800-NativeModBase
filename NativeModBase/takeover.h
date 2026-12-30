#pragma once
#include "layouts/offsets.h"
#include "enum_sources.h"
#include "delivery.h"
#include "match.h"
#include "takeover_api.h"
#include <Windows.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <map>
#include <utility>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Lets buildings survive the conquest of an island by a player, intact or as
// ruins, and keeps the modules of rebuilt ones attached. See
// Documentation/reverse-engineering/island-takeover-transformation-20261230.md.
namespace nmb::takeover {
using enum_sources::Byte;
namespace fields=anno1800::game;
using Dispatch=uint32_t(*)(const char*,const void*,uint32_t) noexcept;
using Log=void(*)(std::string_view);
struct Reference { uint64_t identity; Byte* object; };
static_assert(sizeof(Reference)==16 && offsetof(Reference,object)==fields::ModuleParentReference::cached.offset);

using Span=match::Span;
struct Sites {
    // entry destroys the blueprints of the old owner. Its only caller is the collector.
    Span entry,collector,mode,owner,profile,participant,resolve,slot,record;
    unsigned entryCall,game,assets;
    // rebuild creates the buildings anew. ruin turns one into a ruin. target and
    // replacement read OwnerChangeTarget. The others attach a module.
    Span rebuild,attach,link,accepts,scope,ruin,target,replacement;
    unsigned rebuildCall;
};
inline constexpr Sites Ubisoft{
    {0xb0ead0,0x960,"33caf0506343713f1ac43c8ac2fdb67258b5924f3f2c9204c6f32c72229a6571"},
    {0xb0d650,0xa8,"6510300db2f8a3f59d3b3255b7356398e719f644371c88113807dde0db4eb64f"},
    {0xb06837,0x45,"be1cc7debfe501a3d199bfa32baed0dfa8da83ab71afa65ece7202cd97761a6b"},
    {0xc19cd0,0x669,"7e110e20bb1c0934ea40831eb2b409479b34b605d6085f1fb6a530278069a225"},
    {0x9b6ca0,0xa5,"5dfe596ae12f97259f26b2c224487206f23d438e524026caf1641b5d87f53bb2"},
    {0x20243e0,0xfd,"cc94a24691a2f787a484ea63008a064b34a29d6bece1204364b8a2c814c15488"},
    {0xade000,0x25e,"e14ccca6a375405b0ed647cd05ba6bbcfa0841732e97412afe01aecbe871343f"},
    {0x20091e0,0xfd,"1090032722ebfdf94b034e7543790a30d3318fd05b3cba940fd3304c718fce5a"},
    {0xd155f0,0x1e7,"c52c1c8078a18e0b42acff502b9ac6259266963102149942f072e4ac7e262503"},
    0xb0d68c,0x62d0920,0x62d5060,
    {0xb0d290,0x3b3,"df716f7c2bb9dab2f9a5dc497b3bd321a39ee649add7c29bb316b1fc759befed"},
    {0xd16cf0,0x127,"bb5a2630333e91e884039751d781f2a466b6f5066ef8b4bf820c654a12a37139"},
    {0xd17380,0x296,"ebb35d94285cfe5b81cb01045c081f000da4290c74ebb9f92c5ef1d9540b5353"},
    {0x108aa60,0x2c1,"2095894f7d2556e14ffbb957cb788dde39ab2cc5b4fb32a4077a6e4f3dc9427d"},
    {0x25ca40,0x124,"71ce48744f618008488044217c4eeede6cdc65716bdbfe578da01487c2bdd05b"},
    {0xcec6f0,0xe35,"fc05cf3a3aeb1fe8739b08cd7948a82a2370d3831d7f5cd6eee0f1d28f6985ed"},
    {0xb0d9be,0x2e,"87356ccefe50c9f29dbd0e72863512d68af772cbb4fd82a47a2b7b4f68b75b7a"},
    {0x2007ce0,0xfd,"e39619fcebd7ceed1a90526639f447f897e80cb3ed1e660a33e97a337c27bb70"},
    0xb06a87};
inline constexpr Sites Steam{
    {0xb12470,0x960,"14975f017561fd455d2afec6b250dcc45a927c7fabe434bcc1ae332af86f3010"},
    {0xb10ff0,0xa8,"3ae9d11af819c184ef7434070f15b87cce4be5c97a5ea7e547604b8ea2bc7de7"},
    {0xb0a1d7,0x45,"a3af56a58b4a5670a296df886b36dddca720062e9547676a5bfe330df0cbbd74"},
    {0xc1d670,0x669,"b25a99e93f054c5c06819fb1d49efee4835c20b823f5fafc6f24ad5c155db039"},
    {0x9ba5f0,0xa5,"4857db7d21a13f82463cd715ef373637c55ca07de9d5126047aca0e4f13a5e49"},
    {0x2027d90,0xfd,"5ad7f931fa741e405bdae6635d41f7378464062035aac05ded2154209c3456ad"},
    {0xae19a0,0x25e,"b1fa1f00a720e1afaf3297759eb003a8e52f0f5bb1c29056b20740a7407b42d1"},
    {0x200cb90,0xfd,"b994ca181a7fab89062d9190e4697a6d2fb425cea6c6351fb246ed0f4ffec97e"},
    {0xd18f90,0x1e7,"e727f5bd614fcb5ae435c21d10c5a041e9b3497f7fe50097aba005756a3715de"},
    0xb1102c,0x62d5bf0,0x62da330,
    {0xb10c30,0x3b3,"c6e38a2929ff3a9bdea5e3cd384c9a2009d85a96c75d70208219f1cffb0b2a4f"},
    {0xd1a690,0x127,"444486baf19f40a4ef332112e17cc4578f24abe92a168901f796094154414380"},
    {0xd1ad20,0x296,"8dfeecc5fc76b495481da4f50829aebfa5821c670015fc8d40cac4c5642fd254"},
    {0x108e400,0x2c1,"e68ef3d13f3d6998e1c6897652b4009ecc9b9756ed3f2c02eefdd5822bcbddc8"},
    {0x25fd30,0x124,"9b2aef9e078079f8ab9e525f91544108202df164c11ad40874ec26aa9af3e704"},
    {0xcf0090,0xe35,"0a650cef30eb18e7b73e2dc7f13dfebc95247321b011db80eb59fae9bce04896"},
    {0xb1135e,0x2e,"c55d5696ed8b69ab564fe4dfb2330b6b6e825ed50910e75de8c2fd96da7d0535"},
    {0x200b690,0xfd,"0612a77eec2803dd34fa0c6c2c2ffda3d700a7f057b42e83bd7d54bc346dc812"},
    0xb0a427};
inline const Sites& at(bool steam) noexcept { return steam ? Steam : Ubisoft; }

struct Services {
    Byte **game{}, **assets{};
    uint32_t(*profile)(Byte* game,uint16_t participant){};
    const Byte*(*participant)(const void* asset){};
    const Byte*(*slot)(const void* asset){};
    bool(*resolve)(Reference*){};
    void(*owner)(Byte* object,uint16_t participant){};
    void(*record)(void* building,uint8_t removed,uint8_t special){};
    Byte*(*threadBlock)(){};
    void(*attach)(void* module,uint64_t parent){};
    void(*link)(void* module){};
    int32_t(*accepts)(void* moduleOwner,uint32_t module,uint8_t withBonus){};
    void*(*scope)(void* saved,uint16_t area){};
    void(*ruin)(void* attackable){};
    const Byte*(*replacement)(const void* asset){};
};
inline Services services{};
inline Dispatch dispatch{};
inline Log report{};
inline void(*original)(Byte* area){};
inline void(*rebuild)(Byte* area,void* records,uint8_t secondParty,uint16_t owner){};
inline std::array<HookSpec,1> sites{};
inline std::array<HookSpec,2> moduleSites{};

template<class T> T load(const void* object,size_t offset) noexcept {
    T value{};
    memcpy(&value,static_cast<const Byte*>(object)+offset,sizeof value);
    return value;
}
inline Byte* currentThread() {
    auto* const tls=reinterpret_cast<Byte*>(__readgsqword(0x58));
    return tls ? load<Byte*>(tls,0) : nullptr;
}
inline void* component(Byte* object,uint16_t type) {
    using Get=void*(*)(Byte*,uint16_t,uint8_t);
    return load<Get>(load<void*>(object,fields::GameObject::vtable.offset),fields::GameObjectVtable::property.offset)(object,type,1);
}
// Same steps as the conquest itself. Without a profile Vanilla uses Destroy.
inline uint16_t behaviour(uint16_t oldOwner) {
    auto* const game=*services.game;
    auto* const manager=*services.assets;
    if (!manager) return NMB_TAKEOVER_DESTROY;
    const auto guid=services.profile(game ? game-8 : nullptr,oldOwner);
    using Lookup=const void*(*)(Byte*,uint32_t);
    const auto* asset=load<Lookup>(load<void*>(manager,fields::AssetManager::vtable.offset),fields::AssetManagerVtable::lookup.offset)(manager,guid);
    const auto* profile=asset ? services.participant(asset) : nullptr;
    return profile ? load<uint16_t>(profile,fields::TakeoverProfile::behaviour.offset) : uint16_t(NMB_TAKEOVER_DESTROY);
}
// The collector's own selection, without the kontor. Its removal has to run as
// in Vanilla, and a new owner for it would move the whole area.
inline bool selected(Byte* object,uint16_t area,uint16_t owner,uint64_t kontor) {
    constexpr uint32_t alive=1, blueprint=0x20;
    const auto identity=load<uint64_t>(object,fields::GameObject::identity.offset);
    const auto state=load<uint32_t>(object,fields::GameObject::state.offset);
    if (uint16_t(identity>>32)!=area || identity==kontor || load<uint16_t>(object,fields::GameObject::participant.offset)!=owner
        || !(state&alive) || (state&blueprint) || !component(object,276)) return false;
    const auto* asset=load<const void*>(object,fields::TakeoverObject::asset.offset);
    const auto* slot=asset ? services.slot(asset) : nullptr;
    return (!slot || load<uint8_t>(slot,fields::AiSlotAsset::snaps.offset)) && !component(object,283);
}
inline std::vector<uint64_t> collect(uint16_t area,uint16_t owner,uint64_t kontor) {
    std::vector<uint64_t> found;
    auto* const thread=services.threadBlock();
    auto* const session=thread ? load<Byte*>(thread,fields::GameThreadBlock::areaScope.offset) : nullptr;
    auto* const objects=session ? load<Byte*>(session,fields::TakeoverSession::objects.offset) : nullptr;
    if (!objects) return found;
    using Node=fields::TakeoverListNode;
    auto* const end=load<Byte*>(load<Byte*>(objects,fields::TakeoverObjects::lists.offset),fields::TakeoverLists::sentinel.offset);
    for (auto* node=load<Byte*>(end,Node::next.offset); node!=end; node=load<Byte*>(node,Node::next.offset)) {
        auto* const last=load<Reference*>(node,Node::end.offset);
        for (auto* ref=load<Reference*>(node,Node::begin.offset); ref!=last; ++ref)
            if (services.resolve(ref) && ref->object && selected(ref->object,area,owner,kontor)) found.push_back(ref->identity);
    }
    return found;
}
inline size_t keep(const std::vector<uint64_t>& buildings,uint16_t oldOwner,uint16_t newOwner) {
    size_t kept=0;
    for (const auto identity:buildings) {
        // An earlier change may have removed a dependent object.
        Reference ref{identity,nullptr};
        if (!services.resolve(&ref) || !ref.object || load<uint16_t>(ref.object,fields::GameObject::participant.offset)!=oldOwner) continue;
        // The construction AI only forgets a building through this record.
        // Vanilla sends the same one when it destroys the building.
        if (auto* building=component(ref.object,276); building && load<Byte*>(building,fields::RuntimeBuilding::owner.offset)==ref.object)
            services.record(building,1,0);
        services.owner(ref.object,newOwner);
        ++kept;
    }
    return kept;
}
// A module and its main building before the conquest. The rebuild gives both a
// new identity but keeps their place.
struct Link { uint64_t module,parent; uint32_t moduleGuid,parentGuid; int32_t order; };
// ruins already belong to the new owner. Vanilla rebuilds the parts of links.
struct Pending { std::vector<uint64_t> ruins; std::vector<Link> links; uint16_t area,oldOwner,newOwner; };
inline Pending pending{};

inline uint64_t place(const Byte* object) {
    return uint64_t(load<uint32_t>(object,fields::GameObject::positionX.offset))<<32|load<uint32_t>(object,fields::GameObject::positionZ.offset);
}
inline uint32_t guid(const Byte* object) { return load<uint32_t>(object,fields::GameObject::guid.offset); }
inline std::vector<Link> linksOf(const std::vector<uint64_t>& buildings) {
    std::vector<Link> links;
    for (const auto identity:buildings) {
        Reference ref{identity,nullptr};
        auto* const module=services.resolve(&ref) && ref.object ? component(ref.object,277) : nullptr;
        if (!module) continue;
        Reference parent{load<uint64_t>(module,fields::TakeoverModule::parent.offset),nullptr};
        if (!parent.identity || !services.resolve(&parent) || !parent.object || !component(parent.object,291)) continue;
        links.push_back({place(ref.object),place(parent.object),guid(ref.object),guid(parent.object),
            load<int32_t>(module,fields::TakeoverModule::order.offset)});
    }
    // Attaching appends to the list of the main building.
    std::stable_sort(links.begin(),links.end(),[](const Link& a,const Link& b) { return a.order<b.order; });
    return links;
}
// The rebuild restores the previous session on return. Attaching needs that of
// the island, and the new owner as the acting participant.
class Scope {
    Byte* thread;
    uint16_t participant;
    uint64_t saved[3]{};
public:
    Scope(uint16_t area,uint16_t owner):thread(services.threadBlock()),
        participant(load<uint16_t>(thread,fields::GameThreadBlock::participant.offset)) {
        services.scope(saved,area);
        store(fields::GameThreadBlock::participant.offset,owner);
    }
    ~Scope() {
        auto* const context=load<Byte*>(saved,fields::TakeoverScope::context.offset);
        const bool valid=context && load<int32_t>(context,fields::TakeoverContext::state.offset)!=7;
        store(fields::GameThreadBlock::participant.offset,participant);
        store(fields::GameThreadBlock::areaScope.offset,load<Byte*>(saved,fields::TakeoverScope::areaScope.offset));
        store(fields::GameThreadBlock::context.offset,valid ? context : nullptr);
        store(fields::GameThreadBlock::contextObject.offset,valid ? load<Byte*>(context,fields::TakeoverContext::object.offset) : nullptr);
    }
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
private:
    template<class T> void store(size_t offset,T value) { memcpy(thread+offset,&value,sizeof value); }
};
struct Pair { uint64_t module,parent; };
inline std::vector<Pair> rebuilt(const Pending& before) {
    std::map<uint64_t,uint64_t> modules,parents;
    // Two candidates in one place leave the assignment open. Skip them.
    const auto add=[](auto& index,uint64_t at,uint64_t identity) {
        if (const auto [entry,added]=index.emplace(at,identity); !added) entry->second=0;
    };
    for (const auto identity:collect(before.area,before.newOwner,0)) {
        Reference ref{identity,nullptr};
        if (!services.resolve(&ref) || !ref.object) continue;
        if (component(ref.object,277)) add(modules,place(ref.object),identity);
        if (component(ref.object,291)) add(parents,place(ref.object),identity);
    }
    std::vector<Pair> pairs;
    for (const auto& link:before.links) {
        const auto module=modules.find(link.module), parent=parents.find(link.parent);
        if (module==modules.end() || parent==parents.end()) continue;
        Reference part{module->second,nullptr}, main{parent->second,nullptr};
        if (!part.identity || !main.identity || !services.resolve(&part) || !services.resolve(&main) || !part.object || !main.object
            || load<uint64_t>(component(part.object,277),fields::TakeoverModule::parent.offset)) continue;
        // A pair of the same assets fitted before. OwnerChangeTarget can replace either one.
        if ((guid(part.object)!=link.moduleGuid || guid(main.object)!=link.parentGuid)
            && !services.accepts(component(main.object,291),guid(part.object),0)) continue;
        pairs.push_back({part.identity,main.identity});
    }
    return pairs;
}
// Vanilla rebuilds a building with an OwnerChangeTarget as another asset.
inline bool replaced(const Byte* object) {
    const auto* asset=load<const void*>(object,fields::TakeoverObject::asset.offset);
    const auto* building=asset ? services.replacement(asset) : nullptr;
    return building && load<uint32_t>(building,fields::TakeoverBuildingAsset::ownerChangeTarget.offset);
}
// Splits the buildings into those that can stay and those Vanilla rebuilds. A
// main building takes its modules along when it goes, so both share one fate.
struct Split { std::vector<uint64_t> stay,rebuilt; };
inline Split split(const std::vector<uint64_t>& buildings) {
    std::vector<std::pair<uint64_t,uint64_t>> groups;
    std::map<uint64_t,bool> leaves;
    for (const auto identity:buildings) {
        Reference ref{identity,nullptr};
        if (!services.resolve(&ref) || !ref.object) continue;
        auto* const module=component(ref.object,277);
        const auto parent=module ? load<uint64_t>(module,fields::TakeoverModule::parent.offset) : 0;
        const auto group=parent ? parent : identity;
        groups.emplace_back(identity,group);
        if (replaced(ref.object)) leaves[group]=true;
    }
    Split result;
    for (const auto& [identity,group]:groups) (leaves.contains(group) ? result.rebuilt : result.stay).push_back(identity);
    return result;
}
// Vanilla's own step for a building that loses all its hitpoints. It keeps the
// object. An asset without a ruin is destroyed, one that cannot be attacked,
// such as a field, stays as it is. The rebuild treats its new buildings alike.
inline size_t ruin(const Pending& before) {
    size_t count=0;
    for (const auto identity:before.ruins) {
        Reference ref{identity,nullptr};
        if (!services.resolve(&ref) || !ref.object || load<uint16_t>(ref.object,fields::GameObject::participant.offset)!=before.newOwner) continue;
        auto* const attackable=component(ref.object,315);
        if (!attackable) continue;
        services.ruin(attackable);
        ++count;
    }
    return count;
}
inline size_t reattach(const Pending& before) {
    size_t attached=0;
    for (const auto& pair:rebuilt(before)) {
        Reference ref{pair.module,nullptr};
        auto* const module=services.resolve(&ref) && ref.object ? component(ref.object,277) : nullptr;
        if (!module) continue;
        // The same two calls as in Vanilla when a player builds a module.
        services.attach(module,pair.parent);
        services.link(module);
        ++attached;
    }
    return attached;
}
inline std::string title(uint16_t area,uint16_t from,uint16_t to) {
    return "takeover: area "+std::to_string(area)+" from "+std::to_string(from)+" to "+std::to_string(to)+", ";
}
inline void finish(const Pending& before) {
    if (!services.threadBlock()) return;
    const Scope scope(before.area,before.newOwner);
    const auto ruins=ruin(before);
    const auto attached=before.links.empty() ? 0 : reattach(before);
    if (report) report(title(before.area,before.oldOwner,before.newOwner)+std::to_string(before.ruins.size())+" buildings kept, "+std::to_string(ruins)+
        " of them ruined, "+std::to_string(attached)+" of "+std::to_string(before.links.size())+" modules attached again\r\n");
}
inline void run(Byte* area) {
    using Area=fields::TakeoverArea;
    pending={};
    const auto newOwner=load<uint16_t>(area,Area::newOwner.offset), oldOwner=load<uint16_t>(area,Area::owner.offset);
    // Human0 to Human7. An AI settles a conquered island anew and does not
    // know buildings that are still there.
    if (newOwner>7 || newOwner==oldOwner) return;
    const auto id=load<uint16_t>(area,Area::id.offset);
    const auto kontor=load<uint64_t>(area,Area::kontor.offset);
    const NmbTakeoverBuildings payload{sizeof payload,id,oldOwner,newOwner,behaviour(oldOwner)};
    if (dispatch(NMB_CAP_TAKEOVER_BUILDINGS,&payload,sizeof payload)&NMB_VOTE_DENY) {
        // Changing an owner edits the lists of the session. Collect first.
        const auto buildings=collect(id,oldOwner,kontor);
        const auto kept=keep(buildings,oldOwner,newOwner);
        if (report) report(title(id,oldOwner,newOwner)+std::to_string(kept)+" of "+std::to_string(buildings.size())+" buildings kept\r\n");
        return;
    }
    if (!rebuild) return;
    auto parts=split(collect(id,oldOwner,kontor));
    const auto links=linksOf(parts.rebuilt);
    if (payload.behaviour!=NMB_TAKEOVER_RUIN) parts.stay.clear();
    if (parts.stay.empty() && links.empty()) return;
    const NmbTakeoverModules request{sizeof request,id,oldOwner,newOwner,payload.behaviour,uint32_t(parts.stay.size()),uint32_t(links.size())};
    if (!(dispatch(NMB_CAP_TAKEOVER_MODULES,&request,sizeof request)&NMB_VOTE_DENY)) return;
    pending={std::move(parts.stay),links,id,oldOwner,newOwner};
    // They become ruins after Vanilla's rebuild, when the island has its new kontor.
    keep(pending.ruins,oldOwner,newOwner);
}
inline void hook(Byte* area) {
    original(area);
    if (!delivery_active() || !dispatch) return;
    const auto error=GetLastError();
    // Out of memory while collecting: nothing was changed, Vanilla continues.
    try { run(area); } catch (const std::bad_alloc&) {}
    SetLastError(error);
}
inline void rebuildHook(Byte* area,void* records,uint8_t secondParty,uint16_t owner) {
    rebuild(area,records,secondParty,owner);
    // Giving up an island uses the same function with a neutral owner.
    if ((pending.ruins.empty() && pending.links.empty()) || secondParty || owner!=pending.newOwner
        || load<uint16_t>(area,fields::TakeoverArea::id.offset)!=pending.area) return;
    const auto before=std::exchange(pending,{});
    if (!delivery_active() || !dispatch) return;
    const auto error=GetLastError();
    // Out of memory while pairing: nothing was attached, the result is Vanilla's.
    try { finish(before); } catch (const std::bad_alloc&) {}
    SetLastError(error);
}

inline void reserve(HookRegistry& reserved,Byte* exe,bool steam) {
    reserved.reserve(exe+at(steam).entry.rva);
    reserved.reserve(exe+at(steam).rebuild.rva);
}
// The buildings do not depend on the additional checks for the modules.
inline bool modulesOnly(const char* id) noexcept { return id && !std::strcmp(id,NMB_CAP_TAKEOVER_MODULES); }
inline bool prepare(const char* id,bool steam,Byte* exe) {
    moduleSites={};
    if (!modulesOnly(id)) {
        sites={};
        services={};
    }
    if (!exe) return false;
    const auto& s=at(steam);
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
    bool valid=true;
    for (const auto* span:{&s.entry,&s.collector,&s.mode,&s.owner,&s.profile,&s.participant,&s.resolve,&s.slot,&s.record})
        valid=valid && match::matches(alg,exe,*span);
    if (modulesOnly(id)) for (const auto* span:{&s.rebuild,&s.attach,&s.link,&s.accepts,&s.scope,&s.ruin,&s.target,&s.replacement})
        valid=valid && match::matches(alg,exe,*span);
    BCryptCloseAlgorithmProvider(alg,0);
    if (modulesOnly(id) && !enum_sources::direct(exe,s.rebuildCall,s.rebuild.rva)) return false;
    if (!valid || !enum_sources::direct(exe,s.entryCall,s.entry.rva)) return false;
    const auto function=[&]<class F>(F& out,const Span& span) { out=reinterpret_cast<F>(exe+span.rva); };
    services.game=reinterpret_cast<Byte**>(exe+s.game);
    services.assets=reinterpret_cast<Byte**>(exe+s.assets);
    function(services.profile,s.profile);
    function(services.participant,s.participant);
    function(services.slot,s.slot);
    function(services.resolve,s.resolve);
    function(services.owner,s.owner);
    function(services.record,s.record);
    services.threadBlock=currentThread;
    const HookSpec entry{"area.takeover",exe+s.entry.rva,reinterpret_cast<void*>(&hook),reinterpret_cast<void**>(&original)};
    if (!modulesOnly(id)) { sites={{entry}}; return true; }
    function(services.attach,s.attach);
    function(services.link,s.link);
    function(services.accepts,s.accepts);
    function(services.scope,s.scope);
    function(services.ruin,s.ruin);
    function(services.replacement,s.replacement);
    moduleSites={{entry,{"area.takeover_rebuild",exe+s.rebuild.rva,reinterpret_cast<void*>(&rebuildHook),reinterpret_cast<void**>(&rebuild)}}};
    return true;
}
inline std::span<const HookSpec> hooks(const char* id) noexcept {
    if (modulesOnly(id)) return moduleSites[0].target ? std::span<const HookSpec>(moduleSites) : std::span<const HookSpec>{};
    return sites[0].target ? std::span<const HookSpec>(sites) : std::span<const HookSpec>{};
}
} // namespace nmb::takeover
