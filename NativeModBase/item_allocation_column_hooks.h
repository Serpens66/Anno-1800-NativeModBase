#pragma once
#include "item_allocation_catalog.h"
#include "item_allocation_hook_check.h"
#include "region_reward_pass.h"
#include <atomic>
#include <vector>
#include <algorithm>
#include <intrin.h>

namespace nmb::item_allocation {
// One publication for the two property families. A lease keeps only
// the copied rows alive. The caller still owns native asset lifetimes.
struct ColumnPass {
    const std::shared_ptr<const Names> names;
private:
    friend class ColumnSlot;
    region::RewardPass::Companion access_;
    std::atomic<bool> invalid_{};
public:
    // A native read can succeed while a companion row fails. Do not
    // publish a partial pair after the worker reports native success.
    void requireRow(bool retained) noexcept {
        if (access_ && !retained) invalid_=true;
    }
    bool writing() const noexcept {return !invalid_ && (!access_ || access_->writing());}
    bool readable() const noexcept {return !invalid_ && (!access_ || access_->published());}
    Catalog<Texts> texts;
    Catalog<Weights> weights;
    explicit ColumnPass(std::shared_ptr<const Names> table)
        :names(std::move(table)),texts(names),weights(names) {}
    template<class Family> Catalog<Family>* get() noexcept {
        if constexpr (std::is_same_v<Family,Texts>) return &texts;
        else return &weights;
    }
};
class ColumnSlot {
    std::atomic<std::shared_ptr<ColumnPass>> active_{};
    std::mutex mutex_;
    const void* reserved_{};
    // A withdrawn pass may still be leased when the native destructor
    // runs. Track it without extending its lifetime or pinning assets.
    std::vector<std::weak_ptr<ColumnPass>> passes_;
public:
    // A selection with no item names still owns the slot. Keep stock
    // readers untouched and refuse a different catalog until withdrawal.
    bool reserveStock(const void* owner) {
        std::lock_guard lock(mutex_);
        if (!owner || reserved_ || active_.load()) return false;
        reserved_=owner;
        return true;
    }
    void releaseStock(const void* owner) {
        std::lock_guard lock(mutex_);
        if (owner==reserved_) reserved_=nullptr;
    }
    std::shared_ptr<ColumnPass> current() const noexcept {
        auto pass=active_.load();
        return pass && pass->readable()?pass:nullptr;
    }
    std::shared_ptr<ColumnPass> writer() const noexcept {
        auto pass=active_.load();
        return pass && pass->writing()?pass:nullptr;
    }
    std::shared_ptr<ColumnPass> begin(std::shared_ptr<const Names> names,
                                     region::RewardPass* owner=nullptr,
                                     const region::RewardPass::Ticket& ticket={}) {
        std::lock_guard lock(mutex_);
        if (!names || reserved_ || active_.load() || bool(owner)!=bool(ticket)) return {};
        // Allocate everything before claiming the one-shot binding. Only
        // nonthrowing publication remains after the owner accepts it.
        auto pass=std::make_shared<ColumnPass>(std::move(names));
        std::erase_if(passes_,[](const auto& entry){return entry.expired();});
        passes_.reserve(passes_.size()+1);
        if (owner && !(pass->access_=owner->bind(ticket,pass->names->image(),pass->names->steam()))) return {};
        passes_.emplace_back(pass);
        active_.store(pass);
        return pass;
    }
    bool withdraw(std::shared_ptr<ColumnPass> expected) noexcept {
        return expected && active_.compare_exchange_strong(expected,nullptr);
    }
    // Never hold the slot or catalog locks across an engine call.
    // On XML reload the current catalog invalidates its own read ticket.
    template<class Family>
    std::shared_ptr<ColumnPass> invalidate(Byte* property,bool reading=false) {
        std::lock_guard lock(mutex_);
        auto selected=reading?writer():nullptr;
        for (auto& weak:passes_) {
            if (auto pass=weak.lock(); pass && pass!=selected) {
                // Vanilla is about to mutate this very address. Retaining
                // its old rows would pair them with different native data.
                // A foreign write must also prevent partial publication.
                if (pass->template get<Family>()->retire(property) && pass->access_ && !pass->writing())
                    pass->invalid_=true;
            }
        }
        return selected;
    }
};

// Install the four property vtable entries and observe the actual
// parent selected by reset and read. Never repeat the parent query.
template<class Family>
class ColumnHooks {
    static constexpr bool texts=std::is_same_v<Family,Texts>;
    static_assert(texts || std::is_same_v<Family,Weights>);
    struct Site {unsigned rva,length;const char* hash;};
    static constexpr Site sites_[2][5]{
        {
            {0x2293710,0x34,"ed1acb028ccd995f1e05e6fd16a79f20c547069339b14573f58a2e8ef2bd8f91"},
            {0x2293ef0,0xcc9,"e491840c316aa533ce0713120a6dd443871e368337a8417237e7267b64f23ba1"},
            {0x2293810,0x6db,"8133dc28acb31fbd586d54531ed2e14e776cb093524062cab3934df9b707936c"},
            {0x2294c40,0x46,"ee0682050fa3199afa8cef291e4c6ce5e6684acca09060969da32836670ab745"},
            {0x76e6120,0x85,"424a40e9d6dfc581b6066ee6ae98923394a0b25f9ab71519400f8fdf26b6c675"},
        },
        {
            {0x22970c0,0x34,"f88b3f69d637189de777645e59438f5c8c328f316815808844ef6b6dc7ba800f"},
            {0x22978a0,0xcc9,"bac049dc489d2072711bb35708dace5178d541513296e8c9bc50bedd5f24a366"},
            {0x22971c0,0x6db,"ebf5d731574f541f0834f85aca198a91b3cd349f787b37fa1775c85b04562292"},
            {0x22985f0,0x46,"fd764951a5232ada721aabd8b4eeae03ee3ce700c15908796e9fc2d4f247a88b"},
            {0x183e0510,0x85,"75b9a1fc837848a8776d96672629629d83709eacf0b595d8e6ea3a9b6df41d2f"},
        },
    };
    static constexpr Site weights_[2][5]{
        {
            {0x21e8cd0,0x34,"095cd4906335859a91b917b435adb97ee820662a402439cb6990c056252167e4"},
            {0x21e9080,0x2c7,"6d8774d504596177e472bdf267562f3f41d2b4cd686c860f8446f377aeec291e"},
            {0x21e8d70,0x30f,"903a821a6013c203ce4047dd43023ab2a1be47bddde64f159ae8ead34eff6b55"},
            {0x21e93d0,0x46,"2f7a4fa8888d5f8f95b08e2246c393ea2eaa847a3f5d41ae64d86818c457a621"},
            {0x21e9350,0x7e,"d53104e27d6913477678d234f8cadcd30e194ab2d6e5cc97c039f9693e371099"},
        },
        {
            {0x21ec680,0x34,"06068975d0ac12619e3e8b58823c2c968b4cc8daeb86c1f004ca4f1c432224a9"},
            {0x21eca30,0x2c7,"82e9a1673c989163307a68eef181655a37493ee79a310d57e9509a1e9fc2c140"},
            {0x21ec720,0x30f,"39543f6dd3bbf0d1b839a3f922c1421793f64825bf0d00ce2a628fe394f923ac"},
            {0x21ecd80,0x46,"874cb95f8dd84ff9ba2d63e27798f759ea4107ac221f37da376d85bbae18d7fc"},
            {0x21ecd00,0x7e,"d53104e27d6913477678d234f8cadcd30e194ab2d6e5cc97c039f9693e371099"},
        },
    };
    using Phase=HookCheck::Phase;
    ColumnSlot* slot_{};
    Byte* table_{};
    Byte* stub_{};
    const Byte* resetReturn_{};
    const Site* sitesPtr_{};
    std::array<HookSpec,5> specs_{};
    const HookRegistry* registry_{};
    friend class TextHooks;
    friend class FieldHooks;
    // The nested icon parser belongs to the outer ItemConfig read.
    // Even an unregistered nested read must hide its caller's table.
    inline static thread_local const Names* reading_{};
    struct Reading {
        const Names* prior{reading_};
        explicit Reading(const ColumnPass* pass) { reading_=pass?pass->names.get():nullptr; }
        Reading(const Reading&)=delete;
        ~Reading() {reading_=prior;}
    };
    const std::atomic<bool>* ready_{};
    bool ready() const noexcept {return ready_ && ready_->load(std::memory_order_acquire);}
    void* (*destroy_)(Byte*,unsigned){};
    Byte (*load_)(Byte*,Byte*){};
    void (*reset_)(Byte*){};
    Byte* (*clone_)(Byte*,Byte*){};
    Byte* (*parent_)(Byte*){};

    bool check(Phase phase) const noexcept {
        if constexpr (texts) {
            Byte bytes[5];
            int32_t rel{};
            if (!HookCheck::read(stub_,bytes,5) || bytes[0]!=0xe9) return false;
            memcpy(&rel,bytes+1,4);
            if (reinterpret_cast<intptr_t>(stub_)+5+rel!=reinterpret_cast<intptr_t>(specs_[4].target))
                return false;
        }
        constexpr unsigned offsets[]{0,8,0x18,0x40};
        Byte code[0xcc9];
        for (size_t i=0;i<specs_.size();++i) {
            auto& site=sitesPtr_[i];
            void* method{};
            if (i<4 && (!HookCheck::read(table_+offsets[i],&method,sizeof method) ||
                        method!=specs_[i].target)) return false;
            if (!HookCheck::verify(specs_[i],code,site.length,site.hash,phase)) return false;
        }
        return true;
    }
    bool available(const HookRegistry& registry) const noexcept {
        return HookCheck::available(registry,specs_,stub_,registry_!=nullptr);
    }
    template<ColumnHooks& S> static void* destroy(Byte* property,unsigned flags) {
        if (S.ready()) S.slot_->template invalidate<Family>(property);
        return S.destroy_(property,flags);
    }
    template<ColumnHooks& S> static Byte load(Byte* property,Byte* reader) {
        auto pass=S.ready()?S.slot_->template invalidate<Family>(property,true):nullptr;
        Reading scope(pass.get());
        if (!pass) return S.load_(property,reader);
        bool retained{};
        auto result=pass->template get<Family>()->read(property,reader,S.load_,&retained);
        pass->requireRow(retained);
        return result;
    }
    template<ColumnHooks& S> static void reset(Byte* property) {
        // The binder already invalidated the previous generation. Its
        // own virtual reset must not erase the pending read ticket.
        if (_ReturnAddress()!=S.resetReturn_)
            if (S.ready()) S.slot_->template invalidate<Family>(property);
        S.reset_(property);
    }
    template<ColumnHooks& S> static Byte* clone(Byte* source,Byte* owner) {
        auto pass=S.ready()?S.slot_->writer():nullptr;
        if (!pass) return S.clone_(source,owner);
        bool retained{};
        auto result=pass->template get<Family>()->clone(source,owner,S.clone_,&retained);
        if (result && result!=source) pass->requireRow(retained);
        return result;
    }
    template<ColumnHooks& S> static Byte* parent(Byte* property) {
        auto caller=_ReturnAddress();
        auto result=S.parent_(property);
        if (S.ready())
            Family::Read::observe(property,result,caller);
        return result;
    }
public:
    template<ColumnHooks& S>
    static bool stage(Byte* image,bool steamBuild,ColumnSlot& columns,HookRegistry& registry) {
        if (!image || S.registry_ || S.ready_) return false;
        S.slot_=&columns;
        S.sitesPtr_=texts?sites_[steamBuild]:weights_[steamBuild];
        S.table_=image+(texts?(steamBuild?0x52ebdd0:0x52e4fc8):(steamBuild?0x52db020:0x52d7670));
        S.resetReturn_=image+S.sitesPtr_[1].rva+(texts?0x34:0x28);
        if constexpr (texts) S.stub_=image+(steamBuild?0x2298570:0x2294bc0);
        auto bind=[&](size_t i,const char* name,auto target,auto& slot) {
            auto& site=S.sitesPtr_[i];
            S.specs_[i]={name,image+site.rva,reinterpret_cast<void*>(target),
                        reinterpret_cast<void**>(&slot),0,site.length};
            // Every entry starts with a complete five-byte instruction.
            // Verify that MinHook uses no preceding bytes before enable.
        };
        bind(0,texts?"enum.text.destroy":"enum.weight.destroy",&destroy<S>,S.destroy_);
        bind(1,texts?"enum.text.load":"enum.weight.load",&load<S>,S.load_);
        bind(2,texts?"enum.text.reset":"enum.weight.reset",&reset<S>,S.reset_);
        bind(3,texts?"enum.text.clone":"enum.weight.clone",&clone<S>,S.clone_);
        bind(4,texts?"enum.text.parent":"enum.weight.parent",&parent<S>,S.parent_);
        if (!S.available(registry) || !S.check(Phase::Original)) return false;
        for (auto& spec:S.specs_) if (!registry.require(spec)) return false;
        if constexpr (texts) registry.reserve(S.stub_,0,5);
        return true;
    }
    bool prepared() const noexcept {
        return registry_ && available(*registry_) && check(Phase::Created);
    }
private:
    bool enabled() const noexcept {
        return registry_ && available(*registry_) && check(Phase::Enabled);
    }
};
}
