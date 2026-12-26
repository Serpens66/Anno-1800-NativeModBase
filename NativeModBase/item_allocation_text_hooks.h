#pragma once
#include "item_allocation_text.h"
#include "item_allocation_display.h"
#include "item_allocation_search.h"
#include "item_allocation_rewards.h"
#include "region_bounds.h"
#include "item_allocation_column_hooks.h"
#include "item_allocation_field_hooks.h"
#include <atomic>
#include <intrin.h>
#include <optional>

namespace nmb::item_allocation {
// The first 31 bytes belong to the visitor entry hook. Reserve the
// remaining code through the relocated null branch's RET for this plan.
using SearchSite=std::array<region::bounds::Bound,1>;
inline constexpr SearchSite searchU{{{0xadb92f,0xadc71b,0xadbcff,0x59ef1c55766787e6ULL}}};
inline constexpr SearchSite searchS{{{0xadf2cf,0xae00bb,0xadf69f,0x6260261a1f3ce04eULL}}};
using SearchPlan=region::bounds::MaskPlan<searchU,searchS,43,64>;

// TextSource, direct labels and keyword search share one Item getter.
// ItemConfig's entry is a jump. Guard that instruction separately and
// intercept the real body, which retains the caller's return address.
class TextHooks final {
public:
    using Direct=void*(*)(void*,void*,uint32_t);
    using Label=void*(*)(void*,void*);
    using Dispatch=void(*)(void*,void*,void*,unsigned,void*,void*);
    using Getter=const Byte*(*)(const Byte*);
    struct Functions {
        Direct direct{};
        Label label{};
        Dispatch dispatch{};
        Getter item{};
        Search::Visit visit{};
        Getter config{};
        UpgradeSearch::Visit upgrade{};
        Getter bell{};
        DivingRewards::Generate generate{};
        DivingRewards::Notify notify{};
        Direct exclusive{};
    };
private:
    struct Body { unsigned length; const char* hash; };
    static constexpr Body bodies_[2][11]{
        {{0xe9,"4ecdb10cf33f8294483b53ce25652ef7aeff3a9a453fb93738a2b23cb2d83d1e"},
         {0xea,"ccefeaf657aed26b38be296f4152768fa2e7a90680c514c26bcea51b59321296"},
         {0x2b8a,"7deffbee17f58493d61b70f899a988151bedb788d9715f0b4f3858f8974b8d82"},
         {0xfd,"c28939fb8bf269f82ca33e661a3f3aa3fa720c62c9b9bd70328ac1106ffba4ba"},
         {0x37f,"eb906681bf7b1ac68eaa4d812c70e704d17bcfdf7c810b09d93715d63be5aac4"},
         {0x111,"1480f67844dd5c31beaa93153561eb1a3ab7ee97d70cdf78c59641eec3df5a18"},
         {0x1f,"831ebcbeaa1f937d689268d84cb3417559ad11d9a0748af98fae4253659b6242"},
         {0xfd,"1b497e7fae66f860b81cbd7178d6bb3bd816d62bd86db696ef56354d615e8f0b"},
         {0x68e,"8ecbac7514507140ed19b3e34cdbb2317896a77abe0b7fa9ec482404cb66b9a7"},
         {0x1f7,"9052d7ee25d2d91d8ae8eba65d1363e062d3e2852bc00cbbf07de2ac9d09c99d"},
         {0xeb,"a613cf2faa2dd2bea630cbe27cbc230cc17dcc5e607110fcc78bf3c1971bf756"}},
        {{0xe9,"3503ed22ed6ab796be3d050a6f5ff1d761280b57521fecaf914798d48ad24a6d"},
         {0xea,"4bcd440b23833137b5d3f7f671f0f2c144c1831bbfc2422339ec8e801b14ae8b"},
         {0x2b8a,"0ff3a872a966aea500bff1f4280db9a20c957d98ed2252fe113dfef7ecd28827"},
         {0xfd,"58ceed39b1db91ee7003e30a9fc467486b28755fd7cadf6e7b4f70e79ec2422a"},
         {0x37f,"457a79e9a711c5a59c59525ca2fdabefe7be23e6734178cfa87d4fc92aa56585"},
         {0x104,"a7a2f2e2036da4189ef05d30c790a8b2e99e41bafb6df0e28b27a23bf66b77c4"},
         {0x1f,"831ebcbeaa1f937d689268d84cb3417559ad11d9a0748af98fae4253659b6242"},
         {0xfd,"f5c250d025e36a2e1e9ace47cd5814f072efb7ab3bf25f4b1934fe0404af314b"},
         {0x68e,"f3a9635bed8db000eed3e71a725e2010df203da57204bdf7270092501c3cdbe1"},
         {0x1f7,"baae995ba59a48773b190dc2a98982f8ca46d71bc2f3811995a45ea3791fb909"},
         {0xeb,"4450b0be48267137b2ed7e3cdb99d5736aba4a1295829efb5eb5d25ff87df78e"}}
    };
    Byte* image_;
    bool steam_;
    std::array<HookSpec,11> specs_{};
    SearchPlan scan_;
    bool restartRequired_{};
    HookRegistry* registry_{};
    ColumnSlot active_{};
    FieldHooks* fields_{};
    ColumnHooks<Texts>* texts_{};
    ColumnHooks<Weights>* weights_{};
    std::atomic<bool> ready_{};

    using Phase=HookCheck::Phase;
    bool check(Phase phase) const noexcept {
        auto start=image_+(steam_?0x2028590:0x2024be0);
        Byte stub[5];
        int32_t displacement{};
        if (!HookCheck::read(start,stub,5) || stub[0]!=0xe9) return false;
        memcpy(&displacement,stub+1,4);
        if (reinterpret_cast<intptr_t>(start)+5+displacement!=reinterpret_cast<intptr_t>(specs_[5].target))
            return false;
        if (!steam_) {
            uint32_t key{};
            if (!HookCheck::read(image_+0x12311c84,&key,sizeof key) || (key^0x8844409du)!=0x2e3) return false;
        }
        Byte code[0x2b8a];
        for (size_t i=0;i<specs_.size();++i) {
            const auto& spec=specs_[i];
            auto body=bodies_[steam_][i];
            using Entry=HookCheck::Entry;
            static constexpr Entry entries[]{Entry::Five,Entry::Five,Entry::Five,Entry::Seven,
                Entry::Visitor,Entry::Seven,Entry::Upgrade,Entry::Seven,Entry::Producer,Entry::Five,Entry::Five};
            static_assert(std::size(entries)==std::tuple_size_v<decltype(specs_)>);
            auto entry=entries[i];
            if (!HookCheck::verify(spec,code,body.length,body.hash,phase,entry)) return false;
        }
        return true;
    }
    bool available(const HookRegistry& registry) const noexcept {
        return scan_.available(registry,registry_!=nullptr) && scan_.ready() &&
               HookCheck::available(registry,specs_,image_+(steam_?0x2028590:0x2024be0),registry_!=nullptr);
    }
public:
    TextHooks(Byte* image,bool steamBuild,Functions callbacks,Functions& originals)
        :image_(image),steam_(steamBuild),scan_(image,steamBuild) {
        auto readers=AllocationText::profile(steamBuild);
        auto search=Search::profile(steamBuild);
        auto bind=[&](size_t i,const char* name,unsigned rva,auto target,auto& slot) {
            specs_[i]={name,image+rva,reinterpret_cast<void*>(target),reinterpret_cast<void**>(&slot),
                       5,bodies_[steamBuild][i].length};
        };
        bind(0,"enum.allocation.direct",readers[0].entry,callbacks.direct,originals.direct);
        bind(1,"enum.allocation.label",readers[1].entry,callbacks.label,originals.label);
        bind(2,"enum.allocation.dispatch",readers[2].entry,callbacks.dispatch,originals.dispatch);
        bind(3,"enum.allocation.item",search.item,callbacks.item,originals.item);
        bind(4,"enum.allocation.search",search.visit,callbacks.visit,originals.visit);
        bind(5,"enum.allocation.config",steamBuild?0xfb38cf0:0x72c3550,callbacks.config,originals.config);
        auto upgrade=UpgradeSearch::profile(steamBuild);
        bind(6,"enum.allocation.upgrade",upgrade.visit,callbacks.upgrade,originals.upgrade);
        bind(7,"enum.allocation.bell",upgrade.getter,callbacks.bell,originals.bell);
        static_assert(UpgradeSearch::profile(false).getter==DivingRewards::profile(false).getter &&
                      UpgradeSearch::profile(true).getter==DivingRewards::profile(true).getter);
        auto diving=DivingRewards::profile(steamBuild);
        bind(8,"enum.allocation.generate",diving.generate,callbacks.generate,originals.generate);
        bind(9,"enum.allocation.notify",diving.notify,callbacks.notify,originals.notify);
        bind(10,"enum.allocation.exclusive",steamBuild?0xad1350:0xacd9b0,callbacks.exclusive,originals.exclusive);
    }
    bool prepare(HookRegistry& registry) {
        if (!image_ || registry_ || ready() || !available(registry) || !check(Phase::Original)) return false;
        auto staged=registry;
        for (const auto& spec:specs_) if (!staged.require(spec)) return false;
        staged.reserve(image_+(steam_?0x2028590:0x2024be0),0,5);
        std::swap(registry,staged);
        try {
            if (!scan_.reserve(registry)) {
                std::swap(registry,staged);
                return false;
            }
        } catch (...) {
            std::swap(registry,staged);
            throw;
        }
        registry_=&registry;
        return true;
    }
    // Prepare all groups before creation. Readers and writers share one
    // release store, including when a later validation rejects a site.
    template<ColumnHooks<Texts>& TextGroup,ColumnHooks<Weights>& WeightGroup,FieldHooks& FieldGroup>
    bool prepareColumns() {
        if (!registry_ || texts_ || weights_) return false;
        // A conflict on the last weight site cannot leave only the text
        // writers registered. No backend has been invoked at this point.
        auto staged=*registry_;
        if (!ColumnHooks<Texts>::stage<TextGroup>(image_,steam_,active_,staged) ||
            !ColumnHooks<Weights>::stage<WeightGroup>(image_,steam_,active_,staged) ||
            !FieldHooks::stage<FieldGroup>(image_,steam_,staged)) return false;
        *registry_=std::move(staged);
        TextGroup.registry_=WeightGroup.registry_=registry_;
        fields_=&FieldGroup;
        fields_->slot_=&active_;
        fields_->ready_=&ready_;
        texts_=&TextGroup;
        weights_=&WeightGroup;
        texts_->ready_=weights_->ready_=&ready_;
        return true;
    }
    // The host filters hooks before creation and again before queueing.
    // The sets have different diagnostic names but one owner.
    bool owns(const void* target) const noexcept {
        if (!texts_ || !weights_) return false;
        auto contains=[&](const auto& sites) {
            for (const auto& site:sites) if (site.target==target) return true;
            return false;
        };
        return contains(specs_) || contains(texts_->specs_) || contains(weights_->specs_) || contains(fields_->specs_);
    }
    bool prepared() const noexcept {
        return registry_ && texts_ && weights_ && !ready() && available(*registry_) &&
               check(Phase::Created) && fields_->check(*registry_,Phase::Created) && texts_->prepared() && weights_->prepared();
    }
    // MH_UNKNOWN can leave a widened image. Never detach the hooks
    // or resume ordinary startup after an indeterminate edit.
    bool restartRequired() const noexcept {return restartRequired_;}
    bool publish(bool expand=false) noexcept {
        if (restartRequired_ || !registry_ || !texts_ || !weights_ || ready() || !available(*registry_) ||
            !check(Phase::Enabled) || !fields_->check(*registry_,Phase::Enabled) || !texts_->enabled() || !weights_->enabled()) return false;
        // Once widened, the projection and both hooks must stay
        // installed for the life of this image, even between passes.
        if (expand) {
            auto status=scan_.install(*registry_);
            if (status==MH_UNKNOWN) restartRequired_=true;
            if (status!=MH_OK) return false;
        }
        texts_->registry_=weights_->registry_=nullptr;
        registry_=nullptr;
        ready_.store(true,std::memory_order_release);
        return true;
    }
    bool ready() const noexcept {return ready_.load(std::memory_order_acquire);}
    // Publish only fresh catalogs. An earlier loader completion must
    // never be able to withdraw a subsequent pass using the same names.
    std::shared_ptr<ColumnPass> begin(std::shared_ptr<const Names> names) noexcept {
        if (!ready() || !names || names->image()!=image_ || names->steam()!=steam_) return {};
        try { return active_.begin(std::move(names)); }
        catch (const std::bad_alloc&) { return {}; }
    }
    // For a real cache pass, only the matching synchronous loader may
    // write. Gameplay cannot see the rows before successful wait and join.
    std::shared_ptr<ColumnPass> beginBound(std::shared_ptr<const Names> names,region::RewardPass& owner,
                                          const region::RewardPass::Ticket& ticket) noexcept {
        if (!ready() || !names || names->image()!=image_ || names->steam()!=steam_) return {};
        try { return active_.begin(std::move(names),&owner,ticket); }
        catch (const std::bad_alloc&) { return {}; }
    }
    bool reserveStock(const void* owner) { return ready() && active_.reserveStock(owner); }
    void releaseStock(const void* owner) { active_.releaseStock(owner); }
    bool withdraw(std::shared_ptr<ColumnPass> expected) noexcept {
        return active_.withdraw(std::move(expected));
    }
    std::shared_ptr<ColumnPass> current() const noexcept {return active_.current();}
    const Byte* image() const noexcept {return image_;}
    bool isSteam() const noexcept {return steam_;}
};

// Host-owned for the entire hook lifetime. Take a lease per invocation
// so retiring an asset pass cannot free a catalog between getter calls.
struct TextState {
    // The projected icon walk outlives entry hooks. Keep its stock
    // getter independent of the lifetime of a MinHook trampoline.
    region::bounds::WalkCall::Target configEntry{};
    TextHooks::Functions originals{};
    std::optional<TextHooks> routes;
};
template<TextState& State>
class TextRouting {
    static void* exclusive(void* context,void* result,uint32_t key) {
        auto& hooks=*State.routes;
        if(!hooks.ready()) return State.originals.exclusive(context,result,key);
        auto lease=hooks.current();
        ExclusiveText scope(hooks.image(),hooks.isSteam(),lease?&lease->texts:nullptr);
        return State.originals.exclusive(context,result,key);
    }
    static void* direct(void* context,void* result,uint32_t key) {
        auto& hooks=*State.routes;
        if (!hooks.ready()) return State.originals.direct(context,result,key);
        auto lease=hooks.current();
        AllocationText scope(hooks.image(),AllocationText::profile(hooks.isSteam())[0],lease?&lease->texts:nullptr);
        return State.originals.direct(context,result,key);
    }
    static void* label(void* source,void* result) {
        auto& hooks=*State.routes;
        if (!hooks.ready()) return State.originals.label(source,result);
        auto lease=hooks.current();
        AllocationText scope(hooks.image(),AllocationText::profile(hooks.isSteam())[1],lease?&lease->texts:nullptr);
        return State.originals.label(source,result);
    }
    static void dispatch(void* source,void* context,void* args,unsigned index,void* out,void* extra) {
        auto& hooks=*State.routes;
        if (!hooks.ready()) return State.originals.dispatch(source,context,args,index,out,extra);
        auto lease=hooks.current();
        AllocationText scope(hooks.image(),AllocationText::profile(hooks.isSteam())[2],lease?&lease->texts:nullptr);
        State.originals.dispatch(source,context,args,index,out,extra);
    }
    static void visit(const Search::Captures* input,const Byte* record,uint32_t key) {
        auto& hooks=*State.routes;
        if (!hooks.ready()) return State.originals.visit(input,record,key);
        auto lease=hooks.current();
        Search::visit(hooks.image(),hooks.isSteam(),lease?&lease->texts:nullptr,
                      lease?&lease->weights:nullptr,State.originals.visit,input,record,key);
    }
    static void upgrade(void* helper,const Byte* asset,uint32_t label,uint32_t key,const void* labels) {
        auto caller=_ReturnAddress();
        auto& hooks=*State.routes;
        UpgradeSearch::chained(hooks.image(),hooks.isSteam(),caller,State.originals.upgrade,
                               helper,asset,label,key,labels);
    }
    static const Byte* bell(const Byte* asset) {
        auto caller=_ReturnAddress();
        auto result=State.originals.bell(asset);
        // Only the accumulation loop records a contribution. The
        // upgrade keyword caller alone gets a wider temporary view.
        DivingRewards::equipment(caller,result);
        auto& hooks=*State.routes;
        return UpgradeSearch::property(hooks.image(),hooks.isSteam(),caller,asset,result,UpgradeSearch::lookup);
    }
    static void generate(uint32_t guid,const Byte* bellProperty,const Byte* list,Byte* owner) {
        auto& hooks=*State.routes;
        auto pass=hooks.current();
        DivingRewards frame(hooks.image(),hooks.isSteam(),owner,pass?&pass->weights:nullptr);
        State.originals.generate(guid,bellProperty,list,owner);
    }
    static void notify(Byte* owner,Byte a,Byte b) {
        auto caller=_ReturnAddress();
        State.originals.notify(owner,a,b);
        DivingRewards::notified(caller,owner);
    }
    static const Byte* config(const Byte* record) {
        auto pc=_ReturnAddress();
        auto result=State.originals.config(record);
        return State.routes->ready()?ExclusiveText::config(pc,AllocationText::config(pc,result)):result;
    }
    static const Byte* item(const Byte* record) {
        auto pc=_ReturnAddress();
        auto result=State.originals.item(record);
        return State.routes->ready()?ExclusiveText::item(pc,AllocationText::item(pc,Search::item(pc,record,result))):result;
    }
public:
    // Bind once at serialized startup before installing DisplayPlan.
    static bool bindIcons(Byte* image,bool steamBuild) noexcept {
        if (!image || State.configEntry) return false;
        State.configEntry=reinterpret_cast<region::bounds::WalkCall::Target>(
            image+(steamBuild?0x2028590:0x2024be0));
        return true;
    }
    static const Byte* icons(void* asset) {
        if (!State.configEntry) return nullptr;
        auto lease=State.routes && State.routes->ready()?State.routes->current():nullptr;
        auto property=State.configEntry(asset);
        return IconView::select(property,lease?&lease->texts:nullptr);
    }
    static TextHooks::Functions callbacks() noexcept {return {direct,label,dispatch,item,visit,config,upgrade,bell,generate,notify,exclusive};}
};
}
