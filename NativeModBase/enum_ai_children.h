#pragma once
#include "enum_cache_scheduler.h"
#include "region_child_bindings.h"

namespace nmb::enum_sources::ai {
namespace c=region::children;
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Ticket=scheduler::Ticket;
inline void (*reset)(Byte*){};

// Trial only. A pointer is usable only during the caller's serialized
// owner operation. Never change the global WORD getter: 8 is also a miss.
struct Owner {
    Ticket ticket;
    c::Source source;
    c::Bindings bindings;
    c::Group group;
    Owner(Ticket t,c::Source s,c::Bindings b)
        :ticket(std::move(t)),source(s),bindings(std::move(b)),
         group(scheduler::base,scheduler::steam?c::steam:c::ubisoft) {}
};
inline std::mutex mutex;
inline std::unordered_map<Byte*,std::shared_ptr<Owner>> owners;
inline std::atomic<uint64_t> serial{};
inline Ticket pin(Byte* manager) {
    auto worker=scheduler::propertyOwner();
    auto ticket=worker?worker->lookupTicket():Ticket{};
    return ticket && manager && worker->pin(ticket,scheduler::sample(manager))?ticket:Ticket{};
}
inline Byte* manager() {
    return scheduler::field<Byte*>(scheduler::base,(scheduler::steam?c::steam:c::ubisoft).manager);
}
inline Byte* lookup(const Byte* context) {
    if (!context) return nullptr;
    auto parent=c::read<Byte*>(context,anno1800::game::RegionConstructionContext::runtime.offset);
    std::shared_ptr<Owner> row;
    {
        std::lock_guard lock(mutex);
        auto it=owners.find(parent);
        if (it==owners.end()) return nullptr;
        row=it->second;
    }
    if (pin(manager())!=row->ticket) return nullptr;
    auto id=row->bindings.resolve(row->group,row->source,context);
    if (!id || pin(manager())!=row->ticket) return nullptr;
    std::lock_guard lock(mutex);
    auto it=owners.find(parent);
    return it!=owners.end() && it->second==row?row->group.get(row->source,*id):nullptr;
}

__declspec(noinline) inline void Reset(Byte* parent) {
    auto site=_ReturnAddress();
    region::RewardPass::NativeError error;
    std::shared_ptr<Owner> row;
    {
        std::lock_guard lock(mutex);
        auto node=owners.extract(parent);
        if (node) row=std::move(node.mapped());
    }
    SetLastError(error.value);
    reset(parent);
    error.value=GetLastError();
    if (!scheduler::propertyOwner()) return;
    auto code=scheduler::base+(scheduler::steam?0x39c0:0);
    if (site==code+0x18c24b1) {
        // On registry replacement the manager address can repeat.
        // Destroy old storage but do not reset it through a new pass.
        if (row && pin(manager())==row->ticket) row->group.closing(row->source);
        return;
    }
    try {
        if (site==code+0x18c238c) {
            auto cache=manager();
            auto ticket=pin(cache);
            if (!ticket || !ticket->regions().count) return;
            c::Source source{parent,cache,++serial};
            auto bindings=c::Bindings::collect(scheduler::base,scheduler::steam,source,ticket->regions());
            if (!bindings || pin(cache)!=ticket) return;
            row=std::make_shared<Owner>(ticket,source,std::move(*bindings));
            // The original owner reset also resets each just-created
            // child once more after its constructor's own reset.
            if (!row->bindings.build(row->group,source) || !row->group.reset(source)) return;
        } else if (!row || pin(manager())!=row->ticket || !row->group.reset(row->source)) return;
        if (pin(manager())!=row->ticket) return;
        std::lock_guard lock(mutex);
        owners.try_emplace(parent,row);
    } catch (const std::bad_alloc&) {
        // The native reset has already completed. Drop incomplete extras.
    }
}

struct Site { unsigned u,s,nu,ns; const char *hu,*hs; };
inline constexpr Site sites[]{
    {0x18c2020,0x18c59e0,0x37f,0x37f,
     "6378c690259afb655e4e58bc6776d42eb4471ed6e76f869da79e0e82c4755c8a",
     "4791815bdb42050c749a62cec7b218cf1d21e1c207f4c99fec03fc5a5832b4dc"},
    {0x18c2490,0x18c5e50,0x26e,0x26e,
     "a11657d5d167d368a40f00bb63db805a375bb087e598a285ba8555b1087aa2fe",
     "4ff25b47caea94ff83587efc032606402ddd66db10051a69af0de344f51d3a8d"},
    {0x18ca3b0,0x18cdd70,0x4d6,0x4d6,
     "034ca7fcfd9cda6a1f6332ecfd2fec705e92385329390e8028e93b39c8ecd9fa",
     "1bd7bcc8fd8d8bdc46a3d8a04fc4ff42db13811595c8b3f4421cf5ccc5e5c741"},
    {0x18ca900,0x18ce2c0,0x646,0x646,
     "234795a6962fd7767488e75f562a54e9ae6da08c59c06ac4e3f9c9605d273b2d",
     "73cc6581e1d4f19cd98a40a2fc34adfc3c564220287d83a2b35fb1394607699e"},
    {0x18c2700,0x18c60c0,0x282,0x282,
     "d22b62d1dbff5481ab0719189f2776fbf634d54133d1340986b916937b463d34",
     "d01633f277e64b56c01cd2ceaf1efa143c50aebf2d403a3200b58e55ea4d304a"},
    {0x2039b70,0x203d520,0x9,0x9,
     "f4631182b8fd5eba1c82bb53041fc1429103aac957ae0c228761fab785c68b14",
     "b3865a35e0b6c13ee6007afc8677f047e2cbd048cf2a8102b5cf9f5166a3baa0"},
    {0x72d51e0,0xfb4b580,0x84,0x84,
     "d2ec5977e6e6e1a9a940ed939751d14093d3b9d68c47002dcefd0ac03cae6880",
     "d2ec5977e6e6e1a9a940ed939751d14093d3b9d68c47002dcefd0ac03cae6880"},
    {0x6eabc10,0xf7d8f50,0x237,0x22e,
     "bc4dd2a1885c521296755e5f7d0dc745b26264a1e29133f008281d2329478b7b",
     "5ee39d53130f093a9833c5614e89ee8c3dba9b16d1d980f6093c1ef43cbd3d40"},
    {0x20228e0,0x2026290,0xfd,0xfd,
     "1ede257f54077f68f0fb9d86ebf3c3f19832a9fb2de992b302b398b844f01119",
     "c797ae635b91acb2bbf43cfea49bfbce5e1fcdaf849e73dcc8c701331718839d"},
    {0x18c3ab0,0x18c7470,0x9,0x9,
     "1b77a37a75486438d9917a204fc88a484be48ede4784f918e456a3d222f9aa1c",
     "1f29bd17d94ce555d715d8bd62a35abf8d8dd31aaa6063d2c5a0eb60ad051766"}
};
class Plan {
    Byte* base_;
    bool steam_;
    HookSpec spec_;
public:
    Plan(Byte* base,bool steam):base_(base),steam_(steam),
        spec_{"enum.construction.reset",base+(steam?0x18c7470:0x18c3ab0),
              reinterpret_cast<void*>(Reset),reinterpret_cast<void**>(&reset),0,9} {}
    bool owns(const void* p) const noexcept {return p==spec_.target;}
    bool verify(const HookRegistry& registry,Phase phase,HookRegistry* stage=nullptr) const {
        if (!Guard::available(registry,std::array{spec_},nullptr,false)) return false;
        Byte code[0x646];
        for (auto& site:sites) {
            auto p=base_+(steam_?site.s:site.u);
            auto n=steam_?site.ns:site.nu;
            auto hash=steam_?site.hs:site.hu;
            if (owns(p)) {
                if (!Guard::verify(spec_,code,n,hash,phase,Guard::Entry::RelativeJump)) return false;
                if (stage) return stage->require(spec_);
                for (auto& h:registry.hooks())
                    if (owns(h.target) && h.detour==spec_.detour && h.original==spec_.original &&
                        !h.guarded_before && h.guarded_after==n && !strcmp(h.id,spec_.id)) return true;
                return false;
            }
            if (!Guard::verify({"dependency",p,nullptr,nullptr},code,n,hash,Phase::Original)) return false;
            auto start=reinterpret_cast<uintptr_t>(p);
            auto overlaps=[&](HookRange r){return r.begin<start+n && start<r.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto r:registry.reservations()) if (overlaps(r)) {
                if (stage || reserved || r.begin!=start || r.end!=start+n) return false;
                reserved=true;
            }
            if (stage) stage->reserve(p,0,n);
            else if (!reserved) return false;
        }
        return false;
    }
    bool prepare(HookRegistry& registry) const {
        auto stage=registry;
        if (!verify(registry,Phase::Original,&stage)) return false;
        registry=std::move(stage);
        return true;
    }
};
}
