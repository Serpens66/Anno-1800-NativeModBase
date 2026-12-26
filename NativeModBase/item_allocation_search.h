#pragma once
#include "item_allocation_catalog.h"

namespace nmb::item_allocation {
// ADAC20 receives the five captures following the closure vtable.
// Only the third is replaced, and only for this synchronous invocation.
class Search {
public:
    struct Captures {
        void* helper;
        const void* registry;
        const Byte* const* balancing;
        const void* upgrades;
        const void* attributes;
    };
    static_assert(sizeof(Captures)==40 && offsetof(Captures,balancing)==16);
    using Visit=void(*)(const Captures*,const Byte*,uint32_t);
    struct Sites { unsigned visit,item,after; };
    static constexpr Sites profile(bool steamBuild) noexcept {
        return steamBuild?Sites{0xade5c0,0x2028390,0xade601}:Sites{0xadac20,0x20249e0,0xadac61};
    }
private:
    inline static thread_local Search* current_{};
    Search* prior_;
    const Byte *record_,*after_;
    Catalog<Texts>::Lease rows_;
    Catalog<Weights>* weights_;
    alignas(8) Byte omitted_[0x58]{};
    Search(const Byte* record,const Byte* after,Catalog<Texts>::Lease rows,Catalog<Weights>* weights)
        :prior_(current_),record_(record),after_(after),rows_(std::move(rows)),weights_(weights) { current_=this; }
    ~Search() { current_=prior_; }
    Search(const Search&)=delete;
public:
    // Only the Item getter in this exact visit may use the private copy.
    // Mask a missing extension for this keyword branch, preserving other
    // keywords on the same item. Never change the asset or its saved ID.
    static const Byte* item(const void* caller,const Byte* record,const Byte* result) noexcept {
        auto scope=current_;
        if (!scope || scope->after_!=caller || scope->record_!=record || !result) return result;
        uint16_t index;
        memcpy(&index,result+0x10,sizeof index);
        if (index<43 || index==UINT16_MAX || (scope->rows_ && scope->rows_->at(index))) return result;
        memcpy(scope->omitted_,result,sizeof scope->omitted_);
        memset(scope->omitted_+0x10,0,sizeof index);
        return scope->omitted_;
    }
    // The linked upgrade is a different asset. The final call always
    // receives the original record. Both borrow the enclosing pass.
    static Catalog<Weights>* upgrades(const Byte* image,bool steamBuild,const void* caller,
                                      const Byte* asset) noexcept {
        auto scope=current_;
        if (!scope || !asset || scope->after_!=image+profile(steamBuild).after) return nullptr;
        if (caller==image+(steamBuild?0xade7d1:0xadae31) ||
            (caller==image+(steamBuild?0xade913:0xadaf73) && asset==scope->record_))
            return scope->weights_;
        return nullptr;
    }
    static void visit(const Byte* image,bool steamBuild,Catalog<Texts>* catalog,
                      Catalog<Weights>* weights,Visit original,
                      const Captures* input,const Byte* record,uint32_t key) {
        if (!record || !input || !input->balancing || !*input->balancing) {
            original(input,record,key);
            return;
        }
        auto error=GetLastError();
        auto property=*input->balancing;
        Search scope(record,image+profile(steamBuild).after,
                     catalog?catalog->lookup(property):Catalog<Texts>::Lease{},weights);
        Texts::Projection view{};
        if (scope.rows_) view=scope.rows_->project();
        // Keep the entire rarity prefix, including the bytes the signed
        // Vanilla sentinel -1 reads immediately before the text table.
        memcpy(&view,property,0x170+43*sizeof(Text));
        auto address=reinterpret_cast<const Byte*>(&view);
        auto local=*input;
        local.balancing=&address;
        SetLastError(error);
        original(&local,record,key);
    }
};

// ADB910 uses the DivingBellUpgrade only until the next getter. Scope
// the temporary rows to the whole visitor, including nested keyword calls.
class UpgradeSearch {
public:
    using Visit=void(*)(void*,const Byte*,uint32_t,uint32_t,const void*);
    struct Sites { unsigned visit,getter,after; };
    static constexpr Sites profile(bool steamBuild) noexcept {
        return steamBuild?Sites{0xadf2b0,0x202d790,0xadf616}:Sites{0xadb910,0x2029de0,0xadbc76};
    }
private:
    inline static thread_local UpgradeSearch* current_{};
    UpgradeSearch* prior_;
    const Byte* after_;
    const Byte* asset_;
    Catalog<Weights>* catalog_{};
    alignas(8) Weights::Projection view_{};
public:
    UpgradeSearch(const Byte* image,bool steamBuild,const Byte* asset) noexcept
        :prior_(current_),after_(image+profile(steamBuild).after),asset_(asset) { current_=this; }
    ~UpgradeSearch() { current_=prior_; }
    UpgradeSearch(const UpgradeSearch&)=delete;

    static void chained(const Byte* image,bool steamBuild,const void* caller,Visit visit,
                        void* helper,const Byte* asset,uint32_t label,uint32_t key,const void* labels) {
        UpgradeSearch scope(image,steamBuild,asset);
        scope.catalog_=Search::upgrades(image,steamBuild,caller,asset);
        visit(helper,asset,label,key,labels);
    }
    static Catalog<Weights>::Lease lookup(const Byte* property) {
        auto frame=current_;
        return frame && frame->catalog_?frame->catalog_->lookup(property):Catalog<Weights>::Lease{};
    }

    // A widened scan must never see a short native array. For this one
    // return site keep stock fields even when no extension was registered.
    template<class Lookup>
    static const Byte* property(const Byte* image,bool steamBuild,const void* caller,
                                const Byte* asset,const Byte* result,Lookup lookup) {
        if (!result || caller!=image+profile(steamBuild).after) return result;
        auto frame=current_;
        if (!frame || frame->asset_!=asset || frame->after_!=caller) return nullptr;
        auto error=GetLastError();
        {
            auto rows=lookup(result);
            frame->view_=rows?rows->project():Weights::Projection{};
            memcpy(&frame->view_,result,0xe8);
        }
        SetLastError(error);
        return reinterpret_cast<const Byte*>(&frame->view_);
    }
};
}
