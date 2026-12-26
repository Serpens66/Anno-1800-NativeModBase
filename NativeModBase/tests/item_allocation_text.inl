namespace labels {
using pool_test::put;
using Route=AllocationText;
using Result=keyword::Label;
using keyword::originals;
using keyword::routes;
using Direct=Result*(*)(void*,Result*,uint32_t);
using Dispatch=void(*)(Byte*,void*,Byte*,unsigned,Byte*,void*);

Byte* imageBase{};
bool steamVersion{};
keyword::Record record{};
FieldHooks xmlFields;
ColumnHooks<Texts> textColumns;
ColumnHooks<Weights> weightColumns;

unsigned returned{};
uint32_t withdrawAt{};
long ownersAfterWithdrawal{};
std::shared_ptr<ColumnPass> replacement;

void* find(void*,uint32_t id) {
    if (withdrawAt==id) {
        withdrawAt=0;
        std::thread worker([] {
            auto retired=routes->current();
            if (!routes->withdraw(retired)) std::abort();
            ownersAfterWithdrawal=retired.use_count()-1;
            replacement=routes->begin(retired->names);
        });
        worker.join();
    }
    if (id==6000017) return asset(nullptr,id);
    return id==190615?&record:nullptr;
}
void integer(void* target,uint32_t id) {
    if (target!=&returned) std::abort();
    returned=id;
}
void stringResult(Result* value,void*,void*,unsigned next,Byte*) {
    if (next!=1) std::abort();
    returned=unsigned(value->size);
}
int install(Byte* image,bool isSteam) {
    imageBase=image;
    steamVersion=isSteam;
    auto callbacks=TextRouting<keyword::state>::callbacks();
    auto& hooks=routes.emplace(image,isSteam,callbacks,originals);
    auto& registry=keyword::registryHooks;
    TextHooks wrong(image,!isSteam,callbacks,originals);
    VERIFY(!wrong.prepare(registry) && registry.hooks().empty());
    nmb::HookRegistry conflict;
    conflict.reserve(image+Route::profile(isSteam)[2].itemReturn-1,0,1);
    VERIFY(!hooks.prepare(conflict) && conflict.hooks().empty());
    nmb::HookRegistry groupConflict;
    groupConflict.reserve(image+(isSteam?0xad13e8:0xacda48),0,1);
    VERIFY(!hooks.prepare(groupConflict) && groupConflict.hooks().empty());
    nmb::HookRegistry stub;
    stub.reserve(image+(isSteam?0x2028590:0x2024be0),0,5);
    VERIFY(!hooks.prepare(stub) && stub.hooks().empty());
    auto upgrade=UpgradeSearch::profile(isSteam);
    for (auto offset:{upgrade.visit+0x1e,upgrade.visit+0x1f,upgrade.after-1,
                      upgrade.visit+0xe0a,upgrade.getter+0xfc}) {
        nmb::HookRegistry overlap;
        overlap.reserve(image+offset,0,1);
        VERIFY(!hooks.prepare(overlap) && overlap.hooks().empty() && overlap.reservations().size()==1);
    }
    auto producer=DivingRewards::profile(isSteam);
    for (auto offset:{producer.generate,producer.notify,producer.getter,producer.rowReturn,producer.drawReturn}) {
        nmb::HookRegistry conflictSite;
        conflictSite.reserve(image+offset,0,1);
        VERIFY(!hooks.prepare(conflictSite) && conflictSite.hooks().empty());
    }
    nmb::HookRegistry busy;
    void* previous{};
    auto configTarget=image+(isSteam?0xfb38cf0:0x72c3550);
    VERIFY(busy.require({"existing",configTarget,image,&previous}));
    VERIFY(!hooks.prepare(busy) && !busy.rejection() && busy.hooks().size()==1 &&
           busy.reservations().empty() && !hooks.owns(configTarget));
    VERIFY(hooks.prepare(registry) && registry.hooks().size()==11 && !hooks.prepare(registry));
    VERIFY(!hooks.owns(configTarget));
    ColumnSlot unused;
    VERIFY(!ColumnHooks<Texts>::stage<textColumns>(image,!isSteam,unused,registry));
    VERIFY(!ColumnHooks<Weights>::stage<weightColumns>(image,!isSteam,unused,registry));
    nmb::HookRegistry collision;
    collision.reserve(image+(isSteam?0x2298570:0x2294bc0),0,5);
    collision.reserve(image+(isSteam?0x21ec720:0x21e8d70),0,1);
    VERIFY(!ColumnHooks<Texts>::stage<textColumns>(image,isSteam,unused,collision));
    VERIFY(!ColumnHooks<Weights>::stage<weightColumns>(image,isSteam,unused,collision));
    VERIFY(collision.hooks().empty());
    VERIFY(!hooks.prepared() && !hooks.publish());
    // Reject the last group without registering just the first one.
    nmb::HookRegistry late;
    TextHooks other(image,isSteam,callbacks,originals);
    VERIFY(other.prepare(late));
    late.reserve(image+(isSteam?0x21ecd00:0x21e9350),0,1);
    auto reservations=late.reservations().size();
    VERIFY((!other.prepareColumns<textColumns,weightColumns,xmlFields>()));
    VERIFY(late.hooks().size()==11 && late.reservations().size()==reservations && !other.publish());
    // A competing edit inside any shared parser, or on the last field,
    // must not claim either column family or leave orphan token hooks.
    for (auto rva:{0x50c20u+6,0x77b40u+0x101,0x506f0u+0x100,
                   Fields::site(Fields::Kind::Filter,isSteam).first}) {
        nmb::HookRegistry overlap;
        TextHooks group(image,isSteam,callbacks,originals);
        VERIFY(group.prepare(overlap));
        overlap.reserve(image+rva,0,1);
        auto before=overlap.reservations().size();
        VERIFY((!group.prepareColumns<textColumns,weightColumns,xmlFields>()));
        VERIFY(overlap.hooks().size()==11 && before==overlap.reservations().size() && !group.publish());
    }
    VERIFY(nmb::enum_xml::Tokens::require(registry,image) && registry.hooks().size()==13);
    VERIFY((hooks.prepareColumns<textColumns,weightColumns,xmlFields>()));
    VERIFY(registry.hooks().size()==27);
    VERIFY(std::count_if(registry.hooks().begin(),registry.hooks().end(),
        [&](const auto& spec){return spec.target==image+producer.getter;})==1);
    VERIFY(!hooks.prepared() && !hooks.publish());
    VERIFY(!hooks.owns(nullptr) && !hooks.owns(image) && !hooks.owns(configTarget+1));
    // A previous test host accidentally created only the ten column
    // hooks. Stop at that boundary before completing this test fixture.
    size_t created=0;
    auto create=[&](const nmb::HookSpec& spec) {
        if (!hooks.owns(spec.target)) return true;
        ++created;
        return MH_CreateHook(spec.target,spec.detour,spec.original)==MH_OK;
    };
    VERIFY(registry.create_all([&](const nmb::HookSpec& spec) {
        return !strncmp(spec.id,"enum.allocation.",16) || !strncmp(spec.id,"enum.xml.",9) || create(spec);
    }));
    VERIFY(created==10 && !hooks.prepared() && !hooks.publish() && !hooks.ready());
    for (const auto& spec:registry.hooks())
        if (!*spec.original) VERIFY(create(spec));
    VERIFY(created==27);
    VERIFY(hooks.prepared() && textColumns.prepared() && weightColumns.prepared() && !hooks.ready());
    VERIFY(MH_CreateHook(image+(isSteam?0xfeba30:0xfe8090),reinterpret_cast<void*>(integer),nullptr)==MH_OK);
    VERIFY(MH_CreateHook(image+(isSteam?0xfebff0:0xfe8650),reinterpret_cast<void*>(stringResult),nullptr)==MH_OK);
    return 0;
}
template<class Seed>
int activate(Seed seed,bool expanded) {
    auto entry=steamVersion?0x2028590u:0x2024be0u;
    auto sites=Route::profile(steamVersion);
    auto& hooks=*routes;
    auto damaged=[&](unsigned address,bool enabled) {
        auto saved=imageBase[address];
        if (!seed(address,Byte(saved^1))) return false;
        bool rejected=enabled?!hooks.publish():!hooks.prepared();
        return seed(address,saved) && FlushInstructionCache(GetCurrentProcess(),imageBase+address,1)
            && rejected && !hooks.ready();
    };
    auto checkColumns=[&](auto& columns,unsigned address,bool enabled) {
        auto saved=imageBase[address];
        if (!seed(address,Byte(saved^1))) return false;
        bool rejected=enabled?!hooks.publish():(!columns.prepared() && !hooks.prepared());
        return seed(address,saved) && FlushInstructionCache(GetCurrentProcess(),imageBase+address,1)
            && rejected;
    };
    auto textTable=steamVersion?0x52ebdd0u:0x52e4fc8u;
    auto weightTable=steamVersion?0x52db020u:0x52d7670u;
    for (unsigned offset:{0u,8u,24u,64u}) {
        VERIFY(checkColumns(textColumns,textTable+offset,false));
        VERIFY(checkColumns(weightColumns,weightTable+offset,false));
    }
    VERIFY(textColumns.prepared() && weightColumns.prepared());
    VERIFY(hooks.prepared() && !hooks.publish() && damaged(entry+1,false));
    VERIFY(damaged(steamVersion?0xad13e8:0xacda48,false) && hooks.prepared());
    VERIFY(damaged(sites[2].configReturn-1,false) && hooks.prepared());
    for (unsigned rva:{0x77b40u,0x506f0u,0x50c20u}) VERIFY(damaged(rva+9,false) && hooks.prepared());
    for (auto k:{Fields::Kind::Item,Fields::Kind::Icon,Fields::Kind::Socket,Fields::Kind::Filter})
        VERIFY(damaged(Fields::site(k,steamVersion).first-1,false) && hooks.prepared());
    auto saved=originals.item;
    originals.item=originals.config;
    bool refused=!hooks.prepared();
    originals.item=saved;
    VERIFY(refused && hooks.prepared());
    // Reproduce a host dropping the ten reader and producer hooks when filtering the queue.
    const auto& group=keyword::registryHooks.hooks();
    size_t queued=0;
    for (const auto& spec:group) {
        if (!hooks.owns(spec.target) || !strncmp(spec.id,"enum.allocation.",16) || !strncmp(spec.id,"enum.xml.",9)) continue;
        VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
        ++queued;
    }
    VERIFY(queued==10 && MH_ApplyQueued()==MH_OK && !hooks.publish() && !hooks.ready());
    queued=0;
    for (const auto& spec:group) {
        if (!hooks.owns(spec.target)) continue;
        VERIFY(MH_QueueEnableHook(spec.target)==MH_OK);
        ++queued;
    }
    VERIFY(queued==27 && MH_ApplyQueued()==MH_OK);
    // Check activation before enabling the other test services.
    for (const auto& spec:group) {
        nmb::HookPatch patch{spec};
        VERIFY(NmbMinHookGetPatch(spec.target,&patch.address,patch.expected.data(),
                                  patch.expected.size(),&patch.size));
        VERIFY(patch.address==spec.target && patch.size==5 &&
               !memcmp(spec.target,patch.expected.data(),5));
    }
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    VERIFY(damaged(sites[1].itemReturn-1,true) && damaged(entry+1,true));
    VERIFY(damaged(0x50c20+9,true) && damaged(0x506f0+8,true) &&
           damaged(Fields::site(Fields::Kind::Icon,steamVersion).first-1,true));
    VERIFY(checkColumns(textColumns,(steamVersion?0x2298570:0x2294bc0)+1,true));
    VERIFY(checkColumns(weightColumns,(steamVersion?0x21eca5b:0x21e90ab)+1,true));

    // No extension has been published. A stock lookup must pass through.
    Byte stock[0x310]{},item[0x58]{};
    put(stock,0x170+42*8,820u);
    put(item,0x10,uint16_t(42));
    config=stock;
    pool_test::bind(record.asset,0x2e1,item);
    auto registry=steamVersion?0x62da330:0x62d5060;
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(find)};
    auto instance=methods;
    VERIFY(!field<void*>(imageBase,registry) && seed(registry,&instance));
    Result result{};
    selected=0;
    auto direct=reinterpret_cast<Direct>(imageBase+sites[0].entry);
    VERIFY(direct(nullptr,&result,190615)==&result && result.size==6 && selected==820);
    config=nullptr;
    record={};
    VERIFY(seed(registry,uintptr_t{}));
    auto divingSites=DivingRewards::profile(steamVersion);
    VERIFY(damaged(divingSites.generate+0x681,true) && damaged(divingSites.notify+1,true));
    VERIFY(damaged(divingSites.rowReturn-1,true) && damaged(divingSites.drawReturn-1,true));
    auto scan=UpgradeSearch::profile(steamVersion);
    VERIFY(damaged(scan.visit+0xe0a,true) && damaged(scan.visit+0x1e,true));
    VERIFY(damaged(scan.getter+0x20,true) && damaged(scan.after-1,true));
    auto owner=steamVersion?0x62da320u:0x62d5050u;
    VERIFY(!field<void*>(imageBase,owner) && seed(owner,&instance));
    VERIFY(!hooks.publish(true) && !hooks.ready() && !hooks.restartRequired() && seed(owner,uintptr_t{}));
    VERIFY(hooks.publish(expanded) && hooks.ready() && !hooks.publish());
    // Null list follows the producer trampoline's relocated exit.
    reinterpret_cast<DivingRewards::Generate>(imageBase+divingSites.generate)(0,nullptr,nullptr,nullptr);
    return 0;
}
template<class Seed>
int checkBound(Byte* property,Seed seed,const std::array<Parsed,64>& parsed,bool published) {
    auto direct=reinterpret_cast<Direct>(imageBase+Route::profile(steamVersion)[0].entry);
    auto registry=steamVersion?0x62da330:0x62d5060;
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(find)};
    auto instance=methods;
    VERIFY(!field<void*>(imageBase,registry) && seed(registry,&instance));
    config=property;
    for (unsigned i:{42u,43u,44u,62u,63u}) {
        pool_test::bind(record.asset,0x2e1,parsed[i].item);
        Result result{};
        selected=UINT32_MAX;
        calls=0;
        bool valid=i<43 || published;
        VERIFY(direct(nullptr,&result,190615)==&result && result.size==(valid?6u:0u) &&
               calls==unsigned(valid) && (!valid || selected==i+1));
    }
    config=nullptr;
    record={};
    VERIFY(seed(registry,uintptr_t{}));
    return 0;
}
template<class Seed>
int exclusiveLabel(Byte* property,Seed seed,uint16_t code,uint32_t expected,bool valid=true) {
    auto direct=reinterpret_cast<Direct>(imageBase+(steamVersion?0xad1350:0xacd9b0));
    auto registry=steamVersion?0x62da330:0x62d5060;
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(find)};
    auto instance=methods;
    VERIFY(!field<void*>(imageBase,registry) && seed(registry,&instance));
    Byte item[0x58]{};
    put(item,0x1e,code);
    pool_test::bind(record.asset,0x2e1,item);
    config=property;
    Result result{};
    calls=0;
    selected=UINT32_MAX;
    VERIFY(direct(nullptr,&result,190615)==&result && result.size==(valid?6u:0u) &&
           calls==unsigned(valid) && (!valid || selected==expected));
    config=nullptr;
    record={};
    VERIFY(seed(registry,uintptr_t{}));
    return 0;
}
template<class Seed,class Reload>
int run(Byte* property,Reload reload,Seed seed,const std::array<Parsed,64>& parsed) {
    auto pass=reload();
    VERIFY(pass);
    auto sites=Route::profile(steamVersion);
    auto direct=reinterpret_cast<Direct>(imageBase+sites[0].entry);
    auto dispatch=reinterpret_cast<Dispatch>(imageBase+sites[2].entry);
    auto registry=steamVersion?0x62da330:0x62d5060;
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(find)};
    auto instance=methods;
    VERIFY(!field<void*>(imageBase,registry) && seed(registry,&instance));
    alignas(8) Byte source[24]{},args[32]{},token[96]{},key[16]{},out[32]{};
    put(source,8,190615u);
    put(args,8,uint64_t{1});
    put(args,16,token);
    put(token,0,key);
    put(out,8,&returned);
    auto check=[&](const Byte* item,uint32_t expected,bool valid) {
        pool_test::bind(record.asset,0x2e1,item);
        calls=0;
        selected=returned=UINT32_MAX;
        Result result{};
        if (direct(nullptr,&result,190615)!=&result) return false;
        if (result.size!=(valid?6:0) || calls!=unsigned(valid) || (valid && selected!=expected)) return false;
        // Case-sensitive TextSource CRC32 keys for the two zero-argument properties.
        put(key,8,0x131920fau);
        selected=UINT32_MAX;
        dispatch(source,nullptr,args,0,out,nullptr);
        if (returned!=result.size || calls!=2*unsigned(valid) || (valid && selected!=expected)) return false;
        returned=UINT32_MAX;
        put(out,0,UINT32_MAX);
        put(out,24,UINT32_MAX);
        put(key,8,0x18d2fab1u);
        dispatch(source,nullptr,args,0,out,nullptr);
        return returned==expected && field<unsigned>(out,0)==4 && field<unsigned>(out,24)==1;
    };
    auto cp=imageBase+sites[2].configReturn;
    auto ip=imageBase+sites[2].itemReturn;
    VERIFY(Route::config(cp,property)==property && Route::item(ip,parsed[63].item)==parsed[63].item);
    {
        Route outer(imageBase,sites[2],&pass->texts);
        VERIFY(Route::config(cp+1,property)==property && !Route::item(ip,parsed[63].item));
        SetLastError(142);
        auto first=Route::config(cp,property);
        VERIFY(GetLastError()==142 && first!=property && field<uint32_t>(first,0x170+8*63)==64);
        {
            Route inner(imageBase,sites[2],nullptr);
            auto second=Route::config(cp,property);
            VERIFY(second!=first && !field<uint32_t>(second,0x170+8*63));
            VERIFY(!Route::item(ip,parsed[63].item) && Route::item(ip+1,parsed[63].item)==parsed[63].item);
        }
        VERIFY(Route::item(ip,parsed[63].item)==parsed[63].item && field<uint32_t>(first,0x170+8*63)==64);
    }
    VERIFY(Route::config(cp,property)==property);
    VERIFY(routes->current()==pass);
    config=property;
    for (unsigned j=0;j<64;++j) VERIFY(check(parsed[j].item,j+1,true));
    // Withdraw before either original getter. The active call keeps
    // its lease until return, while the next call sees no extra rows.
    for (auto id:{6000017u,190615u}) {
        if (!routes->current()) pass=reload();
        VERIFY(pass && routes->current()==pass);
        auto owners=pass.use_count();
        withdrawAt=id;
        selected=0;
        Result result{};
        VERIFY(direct(nullptr,&result,190615)==&result && result.size==6 && selected==64);
        VERIFY(!withdrawAt && ownersAfterWithdrawal==owners && pass.use_count()==owners-1);
        // No new native read or destruction while the old call was
        // running. The next reader must see only the empty replacement.
        VERIFY(replacement && routes->current()==replacement && !routes->withdraw(pass));
        VERIFY(!replacement->texts.lookup(property) && check(parsed[63].item,0,false));
        VERIFY(routes->withdraw(replacement));
        replacement.reset();
    }
    pass=reload();
    VERIFY(pass);
    Byte unusual[0x58]{};
    for (auto index:{64,32767,32768,65534}) {
        put(unusual,16,uint16_t(index));
        VERIFY(check(unusual,0,false));
    }
    put(unusual,16,UINT16_MAX);
    VERIFY(check(unusual,field<uint32_t>(property,0x168),true));
    VERIFY(check(nullptr,0,false));
    config=nullptr;
    VERIFY(check(parsed[43].item,0,false));
    config=property;
    VERIFY(routes->withdraw(pass));
    VERIFY(check(parsed[42].item,43,true) && check(parsed[43].item,0,false));
    config=nullptr;
    record={};
    VERIFY(seed(registry,uintptr_t{}));
    return 0;
}
}
