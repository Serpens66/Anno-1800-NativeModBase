#pragma once
#include "enum_xml_tokens.h"
#include "item_allocation_column_hooks.h"

namespace nmb::item_allocation {
class FieldHooks {
    friend class TextHooks;
    using K=Fields::Kind;
    using Phase=HookCheck::Phase;
    using Reader=Byte(*)(Byte*,Byte*);
    using Row=void(*)(Byte*,Byte*);
    Reader item_{},socket_{};
    Row icon_{},filter_{};
    ColumnSlot* slot_{};
    const std::atomic<bool>* ready_{};
    Byte* image_{};
    bool steam_{};
    std::array<HookSpec,6> specs_{};
    static constexpr unsigned lengths[]{0xca7,0x218,0x1128,0x3a6,0x121,0x10f};
    static constexpr const char* hashes[2][6]{
        {"c9c37d6eb55eba07d7bc896738582116c508a2d4868eb59eb4dd2b95acab9a5f",
         "a1294bcd0c9853fbcc14e1c87f8513666080cbcea2532dace5ce8187ffc311af",
         "4b3281d10388bc4fa709413ece86964152a75b0671927c1eb229289765a26139",
         "6db7960641bdd42aefe805337246d6928be29b6d885da7aaca6e6175619f9760",
         "135bebfd930fcc3a39490a98e4050e3149b62eb0c09974618ed9791df8607a44",
         "aebd708193512b5816384147d022def08021bb29363dd75f2ac7cbf18466bd83"},
        {"2aaff8e161b61f3e4de7377f9fc48d8b1b69901cc7876967f65b311343bcc2e8",
         "1385680316962568323d975832790535bc2e9f6a0f994312b2fec63118d13768",
         "4b14f3c575df55917380e3eaf023cc8065e7cee974d4271ca314dc6753caa061",
         "3d9c2332d4ceef0d7fc379f4d7db3ef22ac20985c6c271788f646dc09772a972",
         "bd5dd9483edbba63b1f40ffb356b441e7fe1a04e2a6d13d43ff7295f5be95701",
         "4aef1515b6ce729dfd08ec0426a1710f0ddfe44963f53c9361e66bc8db198ffe"}
    };
    std::shared_ptr<ColumnPass> acquire() const noexcept {
        return ready_->load(std::memory_order_acquire)?slot_->writer():nullptr;
    }
    template<FieldHooks& S,K Kind>
    static Byte read(Byte* target,Byte* reader) {
        auto original=Kind==K::Item?S.item_:S.socket_;
        auto pass=S.acquire();
        if (pass) return Fields::property<Kind>(*pass->names,target,reader,original);
        Fields::Suspend stock;
        return original(target,reader);
    }
    template<FieldHooks& S,K Kind>
    static void row(Byte* target,Byte* reader) {
        auto original=Kind==K::Icon?S.icon_:S.filter_;
        // The second icon caller edits a process-wide default object.
        // Only the ItemConfig vector append owns a per-asset row.
        if constexpr (Kind==K::Icon) {
            auto names=ColumnHooks<Texts>::reading_;
            if (names && _ReturnAddress()==S.image_+(S.steam_?0x22980f0:0x2294740))
                return Fields::row<Kind>(*names,target,reader,original);
        } else {
            auto pass=S.acquire();
            if (pass) return Fields::row<Kind>(*pass->names,target,reader,original);
        }
        Fields::Suspend stock;
        original(target,reader);
    }
    bool check(const HookRegistry& registry,Phase phase) const noexcept {
        if (!HookCheck::available(registry,specs_,nullptr,false)) return false;
        Byte code[0x1128];
        for (size_t i=0;i<specs_.size();++i) {
            auto entry=i==1?HookCheck::Entry::Seven:HookCheck::Entry::Five;
            if (!HookCheck::verify(specs_[i],code,lengths[i],hashes[steam_][i],phase,entry)) return false;
        }
        // The original comparator is called directly by Fields::match.
        HookSpec compare{"enum.xml.compare",image_+0x50c20,nullptr,nullptr,0,0xd2};
        const auto range=*guarded_range(compare);
        auto overlaps=[&](HookRange r){return r.begin<range.end && range.begin<r.end;};
        for (auto& spec:registry.hooks()) if (overlaps(*guarded_range(spec))) return false;
        unsigned claimed=0;
        for (auto r:registry.reservations()) if (overlaps(r)) {
            if (r.begin!=range.begin || r.end!=range.end) return false;
            ++claimed;
        }
        return claimed==(phase==Phase::Original?0u:1u) &&
            HookCheck::verify(compare,code,0xd2,"c558f8b3fcea0f482095a0312cc14c80893a85bf54e6a0cc29a3cafc65fd21b0",Phase::Original);
    }
    template<FieldHooks& S>
    static bool stage(Byte* image,bool steam,HookRegistry& staged) {
        if (S.ready_) return false;
        return enum_xml::Tokens::require(staged,image,[&] {return stageFields<S>(image,steam,staged);});
    }
    template<FieldHooks& S>
    static bool stageFields(Byte* image,bool steam,HookRegistry& staged) {
        S.image_=image;
        S.steam_=steam;
        auto bind=[&](K kind,const char* id,auto detour,auto& original) {
            auto i=static_cast<size_t>(kind);
            S.specs_[i]={id,image+Fields::site(kind,steam).entry,reinterpret_cast<void*>(detour),
                         reinterpret_cast<void**>(&original),0,lengths[i]};
            return staged.require(S.specs_[i]);
        };
        if (!bind(K::Item,"enum.allocation.item_xml",read<S,K::Item>,S.item_) ||
            !bind(K::Icon,"enum.allocation.icon_xml",row<S,K::Icon>,S.icon_) ||
            !bind(K::Socket,"enum.allocation.socket_xml",read<S,K::Socket>,S.socket_) ||
            !bind(K::Filter,"enum.allocation.filter_xml",row<S,K::Filter>,S.filter_)) return false;
        for (auto& spec:staged.hooks()) {
            if (spec.target==image+0x77b40) S.specs_[4]=spec;
            if (spec.target==image+0x506f0) S.specs_[5]=spec;
        }
        if (!S.check(staged,Phase::Original)) return false;
        staged.reserve(image+0x50c20,0,0xd2);
        return true;
    }
};
}
