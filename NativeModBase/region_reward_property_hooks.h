#pragma once
#include "region_reward_pass.h"
#include "item_allocation_hook_check.h"

namespace nmb::region::property_hooks {
using Byte=unsigned char;
using Guard=item_allocation::HookCheck;
using Phase=Guard::Phase;
using Provider=RewardPass*(*)() noexcept;
inline std::atomic<Provider> provider{};
inline Byte (*reader)(Byte*,Byte*){};
inline Byte* (*clone)(Byte*,void*){};
inline void* (*destroy)(Byte*,unsigned){};
inline RewardPass* current() noexcept {
    auto get=provider.load(std::memory_order_acquire);
    if (!get) return nullptr;
    auto error=GetLastError();
    auto result=get();
    SetLastError(error);
    return result;
}
inline Byte Read(Byte* p,Byte* xml) {
    auto pass=current();
    return pass?pass->readProperty(p,xml,reader):reader(p,xml);
}
inline Byte* Clone(Byte* p,void* owner) {
    auto pass=current();
    return pass?pass->cloneProperty(p,owner,clone):clone(p,owner);
}
inline void* Destroy(Byte* p,unsigned flags) {
    auto pass=current();
    return pass?pass->destroyProperty(p,flags,destroy):destroy(p,flags);
}

// One host registration. The provider borrows a stable scheduler owner
// for the full native invocation and is published only after activation.
class Group final {
    Byte *image_,*table_;
    bool steam_;
    const HookRegistry* owner_{};
    bool checked_{};
    bool validate(const HookRegistry& registry,Phase phase,HookRegistry* stage=nullptr) const {
        if (provider || registry.rejection() || (!stage && owner_!=&registry)) return false;
        Byte code[0x180];
        auto address=[&](unsigned rva){return image_+rva+(steam_?0x39b0u:0);};
        auto slot=[&](unsigned index,unsigned rva) {
            Byte* value{};
            return Guard::read(table_+index*8,&value,8) && value==address(rva);
        };
        auto dependency=[&](Byte* p,size_t size,const char* hash) {
            auto start=reinterpret_cast<uintptr_t>(p);
            auto overlaps=[&](HookRange r){return r.begin<start+size && start<r.end;};
            for (auto& h:registry.hooks()) if (overlaps(*guarded_range(h))) return false;
            bool reserved=false;
            for (auto r:registry.reservations()) if (overlaps(r)) {
                if (stage || reserved || r.begin!=start || r.end!=start+size) return false;
                reserved=true;
            }
            if (stage) stage->reserve(p,0,size);
            else if (!reserved) return false;
            return !hash || Guard::verify({"dependency",p,nullptr,nullptr},code,size,hash,Phase::Original);
        };
        if (!slot(1,0x2364ef0) || !slot(8,0x23650f0) || !slot(0,0x2364dd0) || !slot(3,0x2364e40) ||
            !dependency(table_,0x48,nullptr) ||
            !dependency(address(0x2364e40),0xa7,"4772fdad442c2c77b090823081678a885db838229177e5aa59afd6c1873e80c5") ||
            !dependency(address(0x2365070),0x7e,"12a9ba4d1a4b1ad0a6bddd92b49b97560ff5ef4564a2976dcd17e43b63fac9ff")) return false;
        auto add=[&]<class F>(unsigned rva,size_t length,const char* u,const char* s,const char* name,F detour,F& original) {
            // The clone starts two bytes beyond the parent resolver.
            // Guard accepts only a regular five-byte jump, never patch-above.
            HookSpec spec{name,address(rva),reinterpret_cast<void*>(detour),reinterpret_cast<void**>(&original),
                          rva==0x23650f0?0u:5u,length};
            if (!Guard::available(registry,std::array{spec},nullptr,false) ||
                !Guard::verify(spec,code,length,steam_?s:u,phase)) return false;
            if (stage) return stage->require(spec);
            for (auto& h:registry.hooks())
                if (h.target==spec.target && h.detour==spec.detour && h.original==spec.original &&
                    h.guarded_before==spec.guarded_before && h.guarded_after==length && !strcmp(h.id,name)) return true;
            return false;
        };
        // Include all three chained unwind ranges of the XML reader.
        return add(0x2364ef0,0x180,
            "53134c554187f4a9b888eb49d59ded9284da834e006eaff8dcca394c00840d4e",
            "adc880ed92cc872652ec9afae79a8a5bfa7d05aa30ee76a46dd99b17c8f3aaa4",
            "enum.reward.read",Read,reader) &&
            add(0x23650f0,0xc5,
            "a81ac7be498aaa1d475964ae8de27ac2abe1c0618ab69c1b61ec67eef93cb766",
            "c80e40713b45bffe6e92bb1a77c64f85040a6e48198240fb3f8ad8b14b97ec34",
            "enum.reward.clone",Clone,clone) &&
            add(0x2364dd0,0x62,
            "df82d3d0fcd246df9bca492205bed93d741f1c56156a074abbe679bc849d885f",
            "a6c5a793f7a00519b7b5ca80ac511e5b2fba64257684489d855969addb655892",
            "enum.reward.destroy",Destroy,destroy);
    }
public:
    Group(Byte* image,bool steam):image_(image),table_(image+(steam?0x52ef7f0:0x52ec160)),steam_(steam) {}
    Group(const Group&)=delete;
    bool prepare(HookRegistry& registry) {
        if (owner_) return false;
        auto staged=registry;
        if (!validate(registry,Phase::Original,&staged)) return false;
        registry=std::move(staged);
        owner_=&registry;
        return true;
    }
    bool prepared(const HookRegistry& registry) {
        checked_=validate(registry,Phase::Created);
        return checked_;
    }
    template<class Activate>
    bool publish(const HookRegistry& registry,Provider get,Activate activate) {
        if (!get || !checked_ || !validate(registry,Phase::Enabled) || !activate()) return false;
        provider.store(get,std::memory_order_release);
        return true;
    }
    bool publish(const HookRegistry& registry,Provider get) {
        return publish(registry,get,[]{return true;});
    }
};
}
