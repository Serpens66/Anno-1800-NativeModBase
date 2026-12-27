#include "../item_allocation_display.h"
#include "../enum_cache_scheduler.h"
#include "../item_allocation_text_hooks.h"
#include "../item_allocation_column_hooks.h"
#include "../item_allocation_search.h"
#include "../item_allocation_candidate.h"
#include "../item_allocation_catalog.h"
#include "../item_allocation_fields.h"

namespace allocation_test {
extern "C" uint32_t AllocationIcon(void*,const void*,const void*,const void*);
extern "C" uint32_t AllocationTextResult();
extern "C" uint32_t AllocationWeight(void*,const void*);
extern "C" uint32_t AllocationWeightResult();



struct Parsed {
    alignas(8) unsigned char item[0x58]{},socket[0x90]{},icon[16]{},filter[24]{};
};
namespace keyword {
int upgrades(unsigned char*,bool,unsigned,const nmb::item_allocation::Weights&,unsigned char*);
}
int consumers(unsigned char* image,bool steam,const nmb::item_allocation::Weights& isolated,unsigned char* bell,
              const nmb::item_allocation::Texts& texts,
              const nmb::item_allocation::Weights& weights,const std::array<Parsed,64>& parsed,bool expanded) {
    using namespace nmb::item_allocation;
    auto icon=image+(steam?nmb::item_allocation::steam:ubisoft)[2].start;
    auto search=image+(steam?0xadf68a:0xadbcea);
    IconView table;
    table.rows=texts.project().rows;
    auto upgrade=weights.project();
    struct Icon { uint16_t allocation{}; unsigned char rest[14]{}; } icons[2]{{63},{43}};
    Byte config[0x310]{};
    pool_test::put(config,0x2c8,icons);
    pool_test::put(config,0x2d0,icons+2);
    uint64_t container[4]{};
    for (unsigned count:{43u,64u}) {
        // In the joint run the full visitor chain already installed
        // the wider scan. The other run still covers both widths.
        if (count==43 && expanded) continue;
        VERIFY(MH_Initialize()==MH_OK);
        SearchPlan plan(image,steam);
        VERIFY(expanded?plan.matches(64):plan.ready());
        if (count==64 && !expanded) {
            nmb::HookRegistry registry;
            VERIFY(plan.reserve(registry) && plan.install(registry)==MH_OK && plan.matches(64));
        }
        auto stop=[](Byte* at,auto result) {
            return MH_CreateHook(at,reinterpret_cast<void*>(result),nullptr)==MH_OK;
        };
        VERIFY(stop(search+0x1a,AllocationWeightResult) && stop(search+0x2e,AllocationWeightResult));
        VERIFY(stop(icon+0xa2,AllocationTextResult));
        VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
        // Feed the unmodified reader output to the original predicates
        // and text lookup, including the first and last additional bit.
        const auto& sites=steam?nmb::item_allocation::steam:ubisoft;
        auto equip=reinterpret_cast<Byte(*)(const void*,uint64_t)>(image+sites[0].start);
        auto filter=reinterpret_cast<Byte(*)(void*,const void*,const void*,int)>(image+sites[1].start);
        for (auto& fields:parsed) {
            uint16_t allocation{};
            memcpy(&allocation,fields.item+0x10,sizeof allocation);
            VERIFY(allocation<64);
            Byte criteria[0x30]{};
            pool_test::put(criteria,0x10,fields.filter);
            pool_test::put(criteria,0x18,fields.filter+24);
            pool_test::put(criteria,0x20,fields.filter+24);
            pool_test::put(criteria,0x28,1u);
            pool_test::put(config,0x2c8,fields.icon);
            pool_test::put(config,0x2d0,fields.icon+16);
            VERIFY(AllocationIcon(icon+0x4a,fields.socket,config,&table)==allocation+1u);
            for (auto& candidate:parsed) {
                uint16_t index{};
                memcpy(&index,candidate.item+0x10,sizeof index);
                VERIFY(equip(fields.socket+0x18,index)==(index==allocation));
                VERIFY(filter(nullptr,candidate.item,criteria,0)==(index==allocation));
            }
        }
        pool_test::put(config,0x2c8,icons);
        pool_test::put(config,0x2d0,icons+2);
        // Keep only the negative weight decoded from XML, then sweep
        // all single-weight positions and the empty case.
        std::fill_n(upgrade.rows.begin(),63,0u);
        VERIFY(AllocationWeight(search,&upgrade)==(count==43?43u:63u));
        for (unsigned i=0;i<=64;++i) {
            upgrade.rows.fill(0);
            if (i<64) upgrade.rows[i]=9;
            VERIFY(AllocationWeight(search,&upgrade)==(std::min)(count,i));
        }
        for (unsigned i=0;i<64;++i) {
            icons[0].allocation=static_cast<uint16_t>(i);
            container[3]=uint64_t{1}<<i;
            VERIFY(AllocationIcon(icon+0x4a,container,config,&table)==texts.at(i)->text);
        }
        container[3]=0;
        VERIFY(!AllocationIcon(icon+0x4a,container,config,&table));
        VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
        VERIFY(plan.matches(static_cast<Byte>(count)));
        VERIFY(keyword::upgrades(image,steam,count,isolated,bell)==0);
        upgrade=weights.project();
    }
    return 0;
}
using Byte=unsigned char;
template<class T> T field(const Byte* src,size_t offset) {
    T value;
    memcpy(&value,src+offset,sizeof value);
    return value;
}

#include "item_allocation_search.inl"
#include "item_allocation_rewards.inl"

namespace display {
using namespace nmb::item_allocation;
using nmb::region::bounds::WalkCall;

Byte* config{};
bool missing{};
uint32_t guid{},selected{},delivered{},calls{},lookups{},sends{};
Byte* asset(void*,uint32_t id) {
    guid=id;
    static Byte entry[64]{};
    pool_test::bind(entry,0x2e3,config);
    return missing?nullptr:entry;
}
const Byte* project(void* value) {
    ++lookups;
    return TextRouting<keyword::state>::icons(value);
}
const void* localized(void*,uint32_t id,Byte) {
    if (keyword::index) return keyword::localize(id);
    ++calls;
    selected=id;
    static const keyword::Label result{L"result",6,7};
    return &result;
}
Byte* narrow(const wchar_t* input,Byte* out) {
    if (!wcscmp(input,L"result")) memcpy(out,"result",7);
    pool_test::put(out,0x10,uint64_t{6});
    pool_test::put(out,0x18,uint64_t{15});
    return out;
}
void make(void**,const char* value,size_t size) {
    if (size==6 && !strcmp(value,"result")) delivered=selected;
}
void* service() {return &delivered;}
void send(void* manager,Byte* slot,void**,Byte* context) {
    ++sends;
    if (manager!=&delivered || slot!=context+0x138) delivered=UINT32_MAX;
}
#include "item_allocation_text.inl"
int install(Byte* image,bool isSteam) {
    auto hook=[&](size_t rva,auto target){
        return MH_CreateHook(image+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(isSteam?0x40285e0:0x4024d00,localized));
    VERIFY(hook(0x5e6c0,narrow));
    VERIFY(hook(isSteam?0x23f1fb0:0x23ee600,make));
    VERIFY(hook(isSteam?0x2c447a0:0x2c40ec0,service));
    VERIFY(hook(isSteam?0x23f1110:0x23ed760,send));
    return 0;
}
template<class Seed>
int run(Byte* image,bool isSteam,Byte* property,Catalog<Texts>* pass,Seed seed,
        const std::array<Parsed,64>& parsed,bool projected=true) {
    auto present=reinterpret_cast<void(*)(void*,Byte*,const Byte*)>(
        image+(isSteam?0x2409870:0x2405ec0));
    auto registry=isSteam?0x62da330:0x62d5060;
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(asset)};
    void** instance=methods;
    auto previous=field<void*>(image,registry);
    VERIFY(!previous && seed(registry,&instance));
    auto check=[&](const Byte* socket,uint32_t expected,bool absent=false) {
        guid=calls=lookups=sends=0;
        selected=delivered=UINT32_MAX;
        Byte context[0x150]{};
        memset(context+0x140,0xff,16);
        present(nullptr,context,socket);
        return guid==6000017 && lookups==unsigned(projected && !missing) &&
            (absent?(!calls && !sends && field<uint32_t>(context,0x140)==UINT32_MAX &&
                     field<uint64_t>(context,0x148)==UINT64_MAX):
             (calls==1 && sends==1 && delivered==expected && !field<uint32_t>(context,0x140) &&
              !field<uint64_t>(context,0x148)));
    };
    auto lease=keyword::routes?keyword::routes->current():nullptr;
    VERIFY((lease?&lease->texts:nullptr)==pass);
    config=property;
    Byte icons[64][16]{};
    unsigned count=pass?64:43;
    for (unsigned i=0;i<count;++i) memcpy(icons[i],parsed[i].icon,16);
    auto oldBegin=field<Byte*>(property,0x2c8),oldEnd=field<Byte*>(property,0x2d0);
    if (pass) {
        VERIFY(oldBegin && oldEnd==oldBegin+32);
        VERIFY(field<uint16_t>(oldBegin,0)==63 && field<uint16_t>(oldBegin,16)==43);
        Byte mask[0x90]{};
        pool_test::put(mask,0x18,(uint64_t{1}<<43)|(uint64_t{1}<<63));
        VERIFY(check(mask,64) && check(parsed[43].socket,44) && check(parsed[42].socket,0));
    }
    pool_test::put(property,0x2c8,icons);
    pool_test::put(property,0x2d0,icons+count);
    for (unsigned i=0;i<count;++i) VERIFY(check(parsed[i].socket,i+1));
    VERIFY(check(nullptr,0));
    Byte both[0x90]{};
    VERIFY(check(both,0));
    pool_test::put(both,0x18,uint64_t{1}|(uint64_t{1}<<(count-1)));
    VERIFY(check(both,1));
    std::swap(icons[0],icons[count-1]);
    VERIFY(check(both,count));
    if (pass) {
        pass->retire(property);
        VERIFY(check(both,1) && check(parsed[42].socket,43) && check(parsed[63].socket,0));
        // Long, duplicate-heavy lists must not truncate a later stock icon.
        Byte repeated[130][16]{};
        for (auto& row:repeated) pool_test::put(row,0,uint16_t{63});
        pool_test::put(repeated[129],0,uint16_t{42});
        pool_test::put(property,0x2c8,repeated);
        pool_test::put(property,0x2d0,repeated+130);
        VERIFY(check(parsed[42].socket,43));
        for (unsigned i=0;i<129;++i) pool_test::put(repeated[i],0,uint16_t{0});
        VERIFY(check(parsed[42].socket,43) && check(parsed[0].socket,1));
        auto reduced=IconView::select(property,pass);
        auto start=field<const Byte*>(reduced,0x2c8);
        VERIFY(start && field<const Byte*>(reduced,0x2d0)==start+32);
        VERIFY(field<uint16_t>(start,0)==0 && field<uint16_t>(start,16)==42);
        pool_test::put(property,0x2c8,icons);
    }
    pool_test::put(property,0x2d0,icons);
    VERIFY(check(both,0));
    pool_test::put(property,0x2c8,oldBegin);
    pool_test::put(property,0x2d0,oldEnd);
    config=nullptr;
    VERIFY(check(both,0,true));
    missing=true;
    VERIFY(check(both,0,true));
    missing=false;
    if (lease) VERIFY(keyword::routes->withdraw(lease));
    VERIFY(seed(registry,previous));
    return 0;
}
int baseline(Byte* image,bool isSteam,bool projected) {
    std::array<Parsed,64> values{};
    Byte stock[0x310]{};
    for (unsigned i=0;i<43;++i) {
        pool_test::put(values[i].icon,0,uint16_t(i));
        pool_test::put(values[i].socket,0x18,uint64_t{1}<<i);
        pool_test::put(stock,0x170+i*8,i+1);
    }
    VERIFY(MH_Initialize()==MH_OK && install(image,isSteam)==0);

    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    auto seed=[&](size_t rva,auto value) {
        DWORD old{},discard{};
        if (!VirtualProtect(image+rva,sizeof value,PAGE_READWRITE,&old)) return false;
        pool_test::put(image,rva,value);
        return VirtualProtect(image+rva,sizeof value,old,&discard)!=0;
    };
    VERIFY(run(image,isSteam,stock,nullptr,seed,values,projected)==0);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}

// Synthetic owners and a guarded heap. The property vtables, asset
// getters and inheritance walks are original.
template<bool Textual,class Node,class Seed>
int lifetime(Byte* image,bool steam,Byte* reader,Node& root,
             const std::shared_ptr<const nmb::item_allocation::Names>& initialNames,Seed seed) {
    auto names=initialNames;
    using namespace nmb::item_allocation;
    namespace heap=pool_test::child_test;
    using pool_test::put;
    using Family=std::conditional_t<Textual,Texts,Weights>;
    using Other=std::conditional_t<Textual,Weights,Texts>;
    constexpr size_t size=Textual?0x310:0xe8;
    constexpr size_t offset=Textual?0x170:0x3c;
    constexpr size_t stride=Textual?8:4;
    auto ctor=reinterpret_cast<Byte*(*)(Byte*,Byte*)>(
        image+(Textual?0x2293600:0x21e8c30)+(steam?0x39b0:0));
    Byte ancestor[0x50]{},mid[0x50]{},owner[0x50]{},newOwner[0x50]{};
    auto base=ctor(heap::acquire(size),ancestor);
    auto child=ctor(heap::acquire(size),owner);
    auto table=field<Byte*>(base,0);
    auto read=field<Byte(*)(Byte*,Byte*)>(table,8);
    auto reset=field<void(*)(Byte*)>(table,0x18);
    auto clone=field<Byte*(*)(Byte*,Byte*)>(table,0x40);
    auto destroy=field<void*(*)(Byte*,unsigned)>(table,0);
    Node group{0,Textual?"AllocationText":"AllocationWeightUpgrade"},
        stock{0,"Mod20"},extra{0,"Extra20"},
        value{0,Textual?"Text":"AdditionalWeight","145"},
        first{0,Textual?"Text":"AdditionalWeight","947"},
        second{0,"ItemSearchText","650"};
    root.child=&group;
    group.child=&stock;
    stock.next=&extra;
    stock.child=&value;
    extra.child=&first;
    // ExclusiveGroupText ends immediately before AllocationText. Load
    // both tables in one pass so an off-by-one cannot hide in empty rows.
    Node exclusive{0,"ExclusiveGroupText"},groups[80]{},texts[80]{};
    Node custom{0,"Extra20"},caption{0,"Text","891"};
    char ids[80][12]{};
    if constexpr (Textual) {
        first.next=&second;
        group.next=&exclusive;
        exclusive.child=groups;
        std::array<Overlap,2> additions{{{"Creator","Extra20"},{"Creator","OtherGroup"}}};
        auto combined=Names::withOverlap(image,steam,Names::create(image,steam,names->rows()),additions);
        VERIFY(combined && combined->overlap().size()==2);
        if(names->exclusive().empty()) names=Names::withExclusive(image,steam,combined,additions);
        else {
            VERIFY(names->exclusive().front().name=="Extra0");
            custom.name="Extra0";
        }
        VERIFY(names && !names->overlap().empty() && names->exclusive().size()==2);
        VERIFY(!Names::withExclusive(image,steam,names,additions));
        for(auto reserved:{"mOd20","specialist","None","invalid","COUNT","extra20","2bad"}) {
            additions.back().name=reserved;
            VERIFY(!Names::withExclusive(image,steam,combined,additions));
        }
        custom.child=&caption;
        auto labels=image+(steam?0x52c3a70:0x52c01b0);
        for (unsigned i=0;i<80;++i) {
            sprintf_s(ids[i],"%u",7000+i);
            texts[i]={0,"Text",ids[i]};
            groups[i]={0,field<const char*>(labels,i*8),nullptr,-1,0,texts+i,i<79?groups+i+1:&custom};
        }
    }
    auto intactGroups=[](const Byte* object) {
        for (unsigned i=0;i<80;++i)
            if (field<uint32_t>(object,0x30+4*i)!=7000+i) return false;
        return field<uint32_t>(object,0x170)==31;
    };
    nmb::region::PoolCursor cursor(reader);
    Catalog<Family> catalog(names);
    auto parse=[&](Byte* property)->typename Catalog<Family>::Lease {
        if (!catalog.read(property,reader,read) || !cursor.restored()) return {};
        return catalog.lookup(property);
    };
    auto original=parse(base);
    if constexpr (Textual) VERIFY(intactGroups(base));
    VERIFY(field<uint32_t>(base,offset+42*stride)==145);
    VERIFY(original && cursor.restored());
    {
        typename Other::Read wrong(base);
        Other::Read::observe(base,nullptr,image+(Textual?0x21e8d92:0x2293830)+(steam?0x39b0:0));
        Other::Read::observe(base,nullptr,image+(Textual?0x21e90b0:0x2293f2c)+(steam?0x39b0:0));
        VERIFY(!wrong.afterRead(true,names,reader,nullptr));
    }
    {
        auto firstCall=image+(Textual?0x2293830:0x21e8d92)+(steam?0x39b0:0);
        auto secondCall=image+(Textual?0x2293f2c:0x21e90b0)+(steam?0x39b0:0);
        {
            typename Family::Read reversed(base);
            Family::Read::observe(base,nullptr,secondCall);
            Family::Read::observe(base,nullptr,firstCall);
            VERIFY(!reversed.afterRead(true,names,reader,nullptr));
        }
        typename Family::Read initial(base);
        VERIFY(!initial.afterRead(true,names,reader,nullptr));
        Family::Read::observe(base,nullptr,firstCall);
        VERIFY(!initial.afterRead(true,names,reader,nullptr));
        {
            typename Family::Read conflict(child);
            Family::Read::observe(child,base,firstCall);
            Family::Read::observe(child,nullptr,secondCall);
            VERIFY(!conflict.afterRead(true,names,reader,nullptr) && !initial.afterRead(true,names,reader,nullptr));
        }
        Family::Read::observe(base,nullptr,secondCall);
        VERIFY(initial.afterRead(true,names,reader,nullptr));
        Family::Read::observe(base,nullptr,firstCall);
        VERIFY(!initial.afterRead(true,names,reader,nullptr));
    }
    auto primary=[](auto row) {
        if constexpr (Textual) return row->text;
        else return *row;
    };
    VERIFY(primary(original->at(63))==947 && primary(original->at(42))==145);
    VERIFY(primary(original->at(43))==(Textual?31u:51u));
    pool_test::bind(ancestor,Textual?0x2e3:0x335,base);
    put(mid,0x40,ancestor);
    put(owner,0x40,mid);
    // Execute the unwrapped vtable calls against the registered host
    // routes, separately from the manual failure injection below.
    {
        auto& hooks=*keyword::routes;
        auto pair=hooks.begin(names);
        VERIFY(pair && pair->names==names && hooks.current()==pair && !hooks.begin(names));
        auto pass=pair->get<Family>();
        VERIFY(read(base,reader) && cursor.restored());
        auto parentRows=pass->lookup(base);
        VERIFY(parentRows && primary(parentRows->at(63))==947);
        if constexpr(Textual) {
            VERIFY(parentRows->groupView() && *parentRows->groupAt(80)==891 &&
                   *parentRows->groupAt(81)==39 && !parentRows->groupAt(82));
            VERIFY(display::labels::exclusiveLabel(base,seed,80,891)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,81,39)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,82,0,false)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,0,0,false)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,79,7079)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,UINT16_MAX,field<uint32_t>(base,0x2c))==0);
            put(base,0x30+79*4,999u);
            VERIFY(!parentRows->groupView() && display::labels::exclusiveLabel(base,seed,79,999)==0);
            VERIFY(display::labels::exclusiveLabel(base,seed,80,0,false)==0);
            put(base,0x30+79*4,7079u);
        }
        root.child=nullptr;
        VERIFY(read(child,reader) && cursor.restored());
        auto inheritedRows=pass->lookup(child);
        VERIFY(inheritedRows && primary(inheritedRows->at(63))==947 && primary(inheritedRows->at(42))==145);
        auto copy=clone(child,newOwner);
        VERIFY(copy && copy!=child);
        if constexpr (Textual) VERIFY(intactGroups(base) && intactGroups(child) && intactGroups(copy));
        auto cloneRows=pass->lookup(copy);
        VERIFY(cloneRows && primary(cloneRows->at(63))==947);
        if constexpr(Textual) {
            VERIFY(*inheritedRows->groupAt(80)==891 && *cloneRows->groupAt(80)==891);
            VERIFY(display::labels::exclusiveLabel(copy,seed,80,891)==0);
        }
        reset(child);
        VERIFY(!pass->lookup(child) && pass->lookup(copy)==cloneRows);
        VERIFY(read(child,reader) && pass->lookup(child) && pass->lookup(child)!=inheritedRows);
        destroy(copy,0);
        VERIFY(!pass->lookup(copy) && primary(cloneRows->at(63))==947);
        // Reuse the exact allocation, this time without a parent.
        VERIFY(ctor(copy,newOwner)==copy && read(copy,reader) && cursor.restored());
        auto fresh=pass->lookup(copy);
        VERIFY(fresh && primary(fresh->at(63))==(Textual?31u:51u));
        destroy(copy,1);
        VERIFY(!pass->lookup(copy) && pass->lookup(base)==parentRows && heap::intact());
        auto deferred=clone(child,newOwner);
        VERIFY(deferred && pass->lookup(deferred));
        VERIFY(hooks.withdraw(pair) && !hooks.current() && !hooks.withdraw(pair));
        if constexpr(Textual) VERIFY(display::labels::exclusiveLabel(base,seed,80,0,false)==0);
        destroy(deferred,0);
        VERIFY(!pass->lookup(deferred) && pass->lookup(base)==parentRows);
        auto next=hooks.begin(names);
        VERIFY(next && !hooks.withdraw(pair) && hooks.current()==next);
        VERIFY(!next->get<Family>()->lookup(child) && pass->lookup(child));
        auto successor=next->get<Family>();
        reset(child);
        VERIFY(!pass->lookup(child) && primary(inheritedRows->at(63))==947);
        root.child=&group;
        VERIFY(read(base,reader) && !pass->lookup(base) && successor->lookup(base));
        VERIFY(primary(successor->lookup(base)->at(63))==947 && field<uint32_t>(base,offset+42*stride)==145);
        root.child=nullptr;
        VERIFY(ctor(deferred,newOwner)==deferred && read(deferred,reader));
        VERIFY(successor->lookup(deferred) && !pass->lookup(deferred));
        VERIFY(hooks.withdraw(next));
        destroy(deferred,1);
        VERIFY(!successor->lookup(deferred) && heap::intact());
        pass->close();
        VERIFY(!pass->lookup(child) && primary(inheritedRows->at(63))==947);
    }
    root.child=nullptr;
    auto inherited=parse(child);
    VERIFY(inherited && primary(inherited->at(63))==947 && primary(inherited->at(42))==145);
    put(owner,0x40,ancestor);
    root.child=&group;
    group.child=&extra;
    first.value="0";
    first.next=nullptr;
    inherited.reset();
    auto changed=parse(child);
    VERIFY(changed && !primary(changed->at(63)) && primary(changed->at(42))==145);
    if constexpr (Textual) VERIFY(changed->at(63)->search==650);
    // Check native reset independently of XML, then clone a nonempty
    // icon vector so a shallow copy would fail after destruction.
    put(owner,0x40,static_cast<Byte*>(nullptr));
    catalog.retire(child);
    VERIFY(!catalog.lookup(child) && !primary(changed->at(63)));
    changed.reset();
    reset(child);
    VERIFY(field<uint32_t>(child,offset+42*stride)==(Textual?31u:51u));
    if constexpr (Textual) {
        auto icon=heap::acquire(16);
        auto path=heap::acquire(sizeof L"fixture");
        memcpy(path,L"fixture",sizeof L"fixture");
        put(icon,0,uint16_t{42});
        put(icon,8,path);
        put(base,0x2c8,icon);
        put(base,0x2d0,icon+16);
        put(base,0x2d8,icon+16);
    }
    auto target=catalog.clone(base,newOwner,clone);
    VERIFY(target && field<Byte*>(target,0)==table && heap::intact());
    auto copied=catalog.lookup(target);
    VERIFY(copied && !original->copyTo(base,target,owner));
    if constexpr (Textual) {
        auto icon=field<Byte*>(target,0x2c8);
        auto source=field<Byte*>(base,0x2c8);
        VERIFY(icon && icon!=source && field<Byte*>(target,0x2d0)==icon+16 &&
            field<Byte*>(icon,8)!=field<Byte*>(source,8));
    }
    // A retired or replaced parent must not satisfy an older read.
    put(owner,0x40,ancestor);
    VERIFY(catalog.read(child,reader,[&](Byte* p,Byte* r){
        auto success=read(p,r);
        catalog.retire(base);
        return success;
    }) && !catalog.lookup(child));
    VERIFY(!catalog.lookup(base) && catalog.lookup(target)==copied);
    VERIFY(parse(base));
    VERIFY(catalog.read(child,reader,[&](Byte* p,Byte* r){
        auto success=read(p,r);
        catalog.read(base,r,read);
        return success;
    }) && !catalog.lookup(child));
    VERIFY(parse(child));
    VERIFY(!catalog.read(child,reader,[](Byte*,Byte*){return Byte{};}) && !catalog.lookup(child));
    VERIFY(catalog.read(child,reader,[&](Byte* p,Byte* r){
        auto success=read(p,r);
        catalog.retire(p);
        return success;
    }) && !catalog.lookup(child));
    // Another thread replaces the target while the clone callback is
    // outstanding. The old callback must not erase the new mapping.
    typename Catalog<Family>::Lease newer;
    auto returned=catalog.clone(base,newOwner,[&](Byte*,Byte*){
        std::thread worker([&]{
            catalog.retire(child);
            catalog.read(child,reader,read);
            newer=catalog.lookup(child);
        });
        worker.join();
        return child;
    });
    VERIFY(returned==child && newer && catalog.lookup(child)==newer);
    catalog.retire(child);
    catalog.retire(base);
    original.reset();
    destroy(child,1);
    destroy(base,1);
    VERIFY(heap::intact() && primary(copied->at(63))==947 && primary(copied->at(42))==145);
    if constexpr (Textual) {
        auto icon=field<Byte*>(target,0x2c8);
        VERIFY(field<uint16_t>(icon,0)==42 && !wcscmp(field<wchar_t*>(icon,8),L"fixture"));
    }
    catalog.close();
    VERIFY(!catalog.lookup(target) && primary(copied->at(63))==947);
    copied.reset();
    destroy(target,1);
    root.child=nullptr;
    if constexpr(Textual) {
        auto groupTable=image+(steam?0x52c3a70:0x52c01b0);
        auto last=field<const char*>(groupTable,79*8);
        std::array<Overlap,1> single{{{"Creator","Example"}}};
        VERIFY(seed(size_t(groupTable-image)+79*8,"Replacement"));
        VERIFY(!Names::fixedGroups(image,steam,1,0));
        auto altered=Names::withExclusive(image,steam,nullptr,single);
        VERIFY(seed(size_t(groupTable-image)+79*8,last) && !altered);
        std::vector<Overlap> full;
        full.reserve(Names::exclusiveLimit+1);
        for(unsigned i=80;i<=UINT16_MAX;++i) full.push_back({"Creator","Group"+std::to_string(i)});
        VERIFY(!Names::withExclusive(image,steam,nullptr,full));
        full.pop_back();
        auto wide=Names::withExclusive(image,steam,nullptr,full);
        VERIFY(wide && wide->rows().empty() && wide->overlap().empty());
        auto& hooks=*keyword::routes;
        auto pair=hooks.begin(wide);
        VERIFY(pair);
        Node high{0,"Group32767"},negative{0,"Group32768"},end{0,"Group65534"};
        Node a{0,"Text","841"},b{0,"Text","842"},c{0,"Text","843"};
        root.child=&exclusive;
        exclusive.child=&high;
        high.child=&a;
        high.next=&negative;
        negative.child=&b;
        negative.next=&end;
        end.child=&c;
        auto large=ctor(heap::acquire(size),newOwner);
        VERIFY(read(large,reader) && cursor.restored() && pair->texts.lookup(large));
        // Use the actual Item binder with a group-only selection. Pass
        // its WORD straight to the original label lookup.
        auto itemBinder=reinterpret_cast<Byte(*)(Byte*,Byte*)>(
            image+Fields::site(Fields::Kind::Item,steam).entry);
        Node property{0,"ExclusiveGroup","Group65534"};
        root.child=&property;
        alignas(16) Byte item[0x58]{};
        static void* itemTable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(region_xml_test::reset)};
        put(item,0,itemTable);
        put(item,0x10,uint16_t{5});
        VERIFY(itemBinder(item,reader) && cursor.restored() && field<uint16_t>(item,0x10)==5);
        auto parsedCode=field<uint16_t>(item,0x1e);
        VERIFY(parsedCode==0xfffe && display::labels::exclusiveLabel(large,seed,parsedCode,843)==0);
        VERIFY(display::labels::exclusiveLabel(large,seed,0x7fff,841)==0);
        VERIFY(display::labels::exclusiveLabel(large,seed,0x8000,842)==0);
        VERIFY(display::labels::exclusiveLabel(large,seed,0xffff,field<uint32_t>(large,0x2c))==0);
        display::labels::withdrawAt=190615;
        VERIFY(display::labels::exclusiveLabel(large,seed,0xfffe,843)==0);
        VERIFY(display::labels::replacement && hooks.current()==display::labels::replacement);
        VERIFY(display::labels::exclusiveLabel(large,seed,0xfffe,0,false)==0);
        VERIFY(hooks.withdraw(display::labels::replacement));
        display::labels::replacement.reset();
        destroy(large,1);
        // B7 has five fewer dataset IDs than available WORD ordinals.
        auto fixed=Names::fixedGroups(image,steam,65450,65509);
        VERIFY(fixed && !Names::fixedGroups(image,steam,65451,0) && !Names::fixedGroups(image,steam,0,65510));
        auto fixedPass=hooks.begin(fixed);
        VERIFY(fixedPass);
        high.name="Mod32708";
        negative.name="Mod32709";
        end.name="Mod65470";
        root.child=&exclusive;
        auto fixedProperty=ctor(heap::acquire(size),newOwner);
        LARGE_INTEGER startTime{},endTime{},frequency{};
        VERIFY(QueryPerformanceFrequency(&frequency) && QueryPerformanceCounter(&startTime));
        VERIFY(read(fixedProperty,reader) && cursor.restored());
        VERIFY(QueryPerformanceCounter(&endTime));
        std::printf("Fixed B7 ItemConfig: 65450 extra keys, 3 overrides, %lld us\n",
            (endTime.QuadPart-startTime.QuadPart)*1000000/frequency.QuadPart);
        auto fixedRows=fixedPass->texts.lookup(fixedProperty);
        VERIFY(fixedRows && *fixedRows->groupAt(80)==39 && !fixedRows->groupAt(65530));
        VERIFY(display::labels::exclusiveLabel(fixedProperty,seed,32767,841)==0);
        VERIFY(display::labels::exclusiveLabel(fixedProperty,seed,32768,842)==0);
        VERIFY(display::labels::exclusiveLabel(fixedProperty,seed,65529,843)==0);
        auto fixedCopy=clone(fixedProperty,newOwner);
        VERIFY(fixedCopy && display::labels::exclusiveLabel(fixedCopy,seed,65529,843)==0);
        destroy(fixedCopy,1);
        destroy(fixedProperty,1);
        VERIFY(hooks.withdraw(fixedPass));
        root.child=nullptr;
    }
    VERIFY(heap::intact() && heap::issued==heap::released && cursor.restored());
    return 0;
}

namespace fields {
using namespace nmb::item_allocation;
inline std::array<uint16_t,3> radiusValues{};
using K=Fields::Kind;
using Reader=Byte(*)(Byte*,Byte*);
using Row=void(*)(Byte*,Byte*);
int prepare(Byte* image) {
    VERIFY(MH_CreateHook(image+0x51370,reinterpret_cast<void*>(pool_test::fold),nullptr)==MH_OK);
    return 0;
}
template<K Kind,class Node> int exercise(std::shared_ptr<const Names> tableNames,Byte* reader,Node& root,const char* key,std::array<Parsed,64>& parsed) {
    if constexpr(Kind==K::Socket) {
        Overlap extra[]{{"RadiusOwner","Extra0"},{"RadiusOwner","RadiusNorth"},{"RadiusOwner","RadiusSouth"}};
        if(tableNames->overlap().empty())
            tableNames=Names::withOverlap(tableNames->image(),tableNames->steam(),tableNames,extra);
        VERIFY(tableNames && tableNames->overlap().size()==3);
        for(size_t i=0;i<3;++i)
            VERIFY(tableNames->overlap()[i].owner==extra[i].owner && tableNames->overlap()[i].name==extra[i].name);
    }
    auto& names=*tableNames;
    using pool_test::put;
    namespace heap=pool_test::child_test;
    constexpr bool flags=Kind==K::Socket || Kind==K::Filter;
    constexpr bool property=Kind==K::Item || Kind==K::Socket;
    constexpr size_t width=flags?8:2;
    constexpr uint64_t inherited=flags?0x8000000000000042ULL:5;
    auto site=Fields::site(Kind,names.steam());
    auto hooked=names.image()+site.entry;
    void* entry{};
    for (auto& spec:keyword::registryHooks.hooks())
        if (spec.target==hooked) entry=*spec.original;
    VERIFY(entry);
    Node item{0,key};
    root.child=&item;
    nmb::region::PoolCursor cursor(reader);
    constexpr size_t size=Kind==K::Item?0x58:Kind==K::Socket?0x90:Kind==K::Icon?16:24;
    std::array<Byte,size> control{};
    unsigned index=64;
    std::array<Parsed,21> fixedRows{};
    bool fixedRead=false;
    constexpr size_t siblingOffset=Kind==K::Item?0x1e:0x28;
    uint16_t siblingSeed=3,siblingExpected=3;
    uint16_t* radiusOutput{};
    auto run=[&](const char* value,uint64_t expected,bool extended,bool patched=false) {
        alignas(16) std::array<Byte,size> object{};
        auto p=object.data();
        static void* table[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(region_xml_test::reset)};
        if constexpr (property) {
            put(p,0,table);
            put(p,siblingOffset,siblingSeed);
        }
        memcpy(p+site.offset,&inherited,width);
        item.name=value?key:"Absent";
        item.value=value?value:"";
        if constexpr (property) {
            auto original=reinterpret_cast<Reader>(patched?hooked:entry);
            auto ok=extended?Fields::property<Kind>(names,p,reader,original):original(p,reader);
            if (!ok) return false;
        } else {
            auto original=reinterpret_cast<Row>(patched?hooked:entry);
            if (extended) Fields::row<Kind>(names,p,reader,original);
            else original(p,reader);
        }
        if constexpr (property) {
            if (field<uint16_t>(p,siblingOffset)!=siblingExpected) return false;
            // Compare all other bytes against the original reader.
            if constexpr(Kind==K::Socket)
                if(radiusOutput && patched) *radiusOutput=field<uint16_t>(p,siblingOffset);
            put(p,siblingOffset,uint16_t{});
        }
        uint64_t actual{};
        memcpy(&actual,p+site.offset,width);
        // Pass actual hook outputs to the predicates. Icon rows come
        // from the native vector builder later, never a direct call.
        if (patched && actual==expected && index<64) {
            auto& out=fixedRead?fixedRows[index-43]:parsed[index];
            if constexpr (Kind==K::Item) memcpy(out.item,p,sizeof out.item);
            if constexpr (Kind==K::Socket) memcpy(out.socket,p,sizeof out.socket);
            if constexpr (Kind==K::Filter) memcpy(out.filter,p,sizeof out.filter);
        }
        memset(p+site.offset,0,width);
        if (!extended && !patched) control=object;
        if (expected!=actual) printf("%s %s expected %llx got %llx\n",key,item.value,expected,actual);
        return expected==actual && control==object && cursor.restored() && heap::intact() && heap::issued==heap::released;
    };
    auto pair=[&](const char* value,uint64_t raw,uint64_t extended) {
        if (!run(value,raw,false) || !run(value,extended,true)) return false;
        // Enter the actual patched reader. A direct icon call outside
        // the vector builder must retain its original default.
        auto& hooks=*keyword::routes;
        auto pass=hooks.begin(tableNames);
        if (!pass) return false;
        bool ok=run(value,Kind==K::Icon?raw:extended,false,true);
        return hooks.withdraw(pass) && ok;
    };
    if constexpr (property) {
        // Both readers also parse a separate socket enum through 77B40.
        // A sibling token must never win over the actual allocation token.
        constexpr bool exclusive=Kind==K::Item;
        auto siblingTable=names.image()+(exclusive?(names.steam()?0x52c3a70:0x52c01b0):
                                                 (names.steam()?0x52c3db0:0x52c0450));
        Node sibling{0,exclusive?"ExclusiveGroup":"SocketScopeRadiusOverlapCategory"};
        item.next=&sibling;
        auto checkSibling=[&](const char* value,uint16_t expected) {
            sibling.value=value;
            siblingExpected=expected;
            return pair("Extra0",flags?0:5,flags?uint64_t{1}<<43:43);
        };
        for (uint16_t i=0;i<(exclusive?80:26);++i) {
            // A missed lookup must fail even for ordinal 3.
            siblingSeed=i==3?4:3;
            VERIFY(checkSibling(field<const char*>(siblingTable,i*8),i));
        }
        siblingSeed=3;
        VERIFY(checkSibling("Extra20",3));
        VERIFY(checkSibling("[NONE]",UINT16_MAX));
        VERIFY(checkSibling("mOd1",exclusive?60:6));
        {
            auto& hooks=*keyword::routes;
            auto fixed=Names::fixedGroups(names.image(),names.steam(),65450,65509);
            VERIFY(fixed && fixed->rows().empty() && !Names::fixedGroups(names.image(),names.steam(),1,1,fixed));
            auto pass=hooks.begin(fixed);
            VERIFY(pass);
            auto checkFixed=[&](const char* text,uint16_t code) {
                sibling.value=text;
                siblingExpected=code;
                return run("Extra0",flags?0:5,false,true);
            };
            VERIFY(checkFixed("Mod20",exclusive?79:25) && checkFixed("mOd21",exclusive?80:26));
            VERIFY(checkFixed(exclusive?"Mod65470":"Mod65529",exclusive?65529:65534));
            VERIFY(checkFixed(exclusive?"Mod65471":"Mod65530",3));
            for(auto bad:{"xod21","Mod021","Mod21x","Mod-21","Mod21;Mod23","Mod123456789012345",""})
                VERIFY(checkFixed(bad,3));
            VERIFY(checkFixed("[NONE]",UINT16_MAX) && checkFixed("None",0));
            VERIFY(hooks.withdraw(pass));
            siblingExpected=3;
        }
        if constexpr(Kind==K::Item) {
            Overlap extra[]{{"Creator","Extra0"},{"Creator","NewGroup"}};
            auto combined=names.exclusive().empty()?Names::withExclusive(names.image(),names.steam(),tableNames,extra):tableNames;
            auto pure=Names::withExclusive(names.image(),names.steam(),nullptr,extra);
            VERIFY(combined && pure);
            auto& hooks=*keyword::routes;
            auto checkGroup=[&](const char* value,uint16_t raw,uint16_t expected) {
                sibling.value=value;
                siblingExpected=raw;
                if(!run("Extra0",5,false)) return false;
                siblingExpected=expected;
                for(auto& selection:{combined,pure}) {
                    auto pass=hooks.begin(selection);
                    if(!pass) return false;
                    auto ok=run("Extra0",selection==pure?5:43,false,true);
                    if(!hooks.withdraw(pass) || !ok) return false;
                }
                siblingExpected=raw;
                return run("Extra0",5,false,true);
            };
            siblingSeed=7;
            VERIFY(checkGroup("eXtra0",7,80) && checkGroup("NewGroup",7,81));
            VERIFY(checkGroup("NewGroup;Extra0",7,7) && checkGroup("Unknown",7,7));
            siblingSeed=81;
            VERIFY(checkGroup("",81,81) && checkGroup("Extra0",81,80));
            VERIFY(checkGroup("None",0,0) && checkGroup("Mod20",79,79));
            VERIFY(checkGroup("[NONE]",UINT16_MAX,UINT16_MAX));
            siblingSeed=3;
        }
        if constexpr(Kind==K::Socket) {
            auto& hooks=*keyword::routes;
            auto pure=Names::withOverlap(names.image(),names.steam(),nullptr,names.overlap());
            VERIFY(pure && pure->rows().empty() && !Names::withOverlap(names.image(),!names.steam(),nullptr,names.overlap()));
            VERIFY(!Names::withOverlap(names.image(),names.steam(),tableNames,names.overlap()));
            for(auto invalid:{"None","MOD20","Count","Invalid","0Bad","With Space",""}) {
                Overlap bad{"owner",invalid};
                VERIFY(!Names::withOverlap(names.image(),names.steam(),nullptr,{&bad,1}));
            }
            Overlap duplicate[]{{"A","Radius"},{"B","radius"}};
            VERIFY(!Names::withOverlap(names.image(),names.steam(),nullptr,duplicate));
            auto checkRadius=[&](const char* value,uint16_t raw,uint16_t expected){
                sibling.value=value;
                siblingExpected=raw;
                if(!run("Extra0",0,false)) return false;
                siblingExpected=expected;
                if(!run("Extra0",uint64_t{1}<<43,true)) return false;
                for(auto& selection:{tableNames,pure}) {
                    auto pass=hooks.begin(selection);
                    if(!pass) return false;
                    auto mask=selection==pure?0:uint64_t{1}<<43;
                    if(selection==tableNames && expected!=raw && expected>=26 && expected<29)
                        radiusOutput=&radiusValues[expected-26];
                    auto ok=run("Extra0",mask,false,true);
                    radiusOutput=nullptr;
                    if(!hooks.withdraw(pass) || !ok) return false;
                }
                siblingExpected=raw;
                return run("Extra0",0,false,true);
            };
            siblingSeed=28;
            VERIFY(checkRadius("eXtRa0",28,26) && checkRadius("radiusNORTH",28,27));
            VERIFY(checkRadius("Unknown",28,28) && checkRadius("",28,28));
            VERIFY(checkRadius("None",0,0) && checkRadius("[NONE]",UINT16_MAX,UINT16_MAX));
            VERIFY(checkRadius("RadiusNorth;RadiusSouth",28,28));
            siblingSeed=3;
            VERIFY(checkRadius("RadiusSouth",3,28));
            VERIFY(radiusValues[0]==26 && radiusValues[1]==27 && radiusValues[2]==28);
            std::vector<Overlap> maximum;
            maximum.reserve(Names::overlapLimit+1);
            for(size_t i=0;i<Names::overlapLimit;++i) maximum.push_back({"A","Radius"+std::to_string(i)});
            auto last=Names::withOverlap(names.image(),names.steam(),nullptr,maximum);
            VERIFY(last);
            sibling.value=maximum.back().name.c_str();
            siblingExpected=3;
            VERIFY(run("Extra0",0,false));
            auto maxPass=hooks.begin(last);
            siblingExpected=0xfffe;
            VERIFY(maxPass && run("Extra0",0,false,true) && hooks.withdraw(maxPass));
            maximum.push_back({"A","Overflow"});
            VERIFY(!Names::withOverlap(names.image(),names.steam(),nullptr,maximum));
            sibling.value=nullptr;
            std::puts("Socket overlap XML: combined and independent categories, withdrawal, inheritance and FFFE");
        }
        siblingExpected=3;
        item.next=nullptr;
    }
    {
        auto fixed=Names::fixedAllocations(names.image(),names.steam());
        VERIFY(fixed && fixed->rows().size()==21 && !Names::create(names.image(),names.steam(),fixed->rows()));
        auto combined=Names::fixedGroups(names.image(),names.steam(),65450,65509,fixed);
        auto& hooks=*keyword::routes;
        auto pass=hooks.begin(combined);
        VERIFY(pass);
        Node same{0,Kind==K::Item?"ExclusiveGroup":"SocketScopeRadiusOverlapCategory","Mod21"};
        if constexpr(property) {
            item.next=&same;
            siblingSeed=siblingExpected=3;
        }
        for(unsigned i=0;i<21;++i) {
            char keyName[10]{};
            sprintf_s(keyName,"Mod%u",21+i);
            const auto& row=combined->rows()[i];
            VERIFY(!strcmp(row.name,keyName) && !row.owner[0] && row.ordinal==43+i && row.id==57+i);
            // The standalone icon entry has no vector context.
            const uint64_t expected=flags?uint64_t{1}<<(43+i):Kind==K::Icon?5:43+i;
            siblingExpected=3;
            VERIFY(run(keyName,flags?0:5,false));
            siblingExpected=Kind==K::Item?80:26;
            index=43+i;
            fixedRead=true;
            VERIFY(run(keyName,expected,false,true));
            fixedRead=false;
            index=64;
        }
        if constexpr(property) {
            item.next=nullptr;
            siblingExpected=3;
            // A reused string may keep its heap even for a short new token.
            struct Token {const char* ptr; uint64_t unused,length,capacity;};
            char buffer[32]="Mod21";
            Token token{buffer,0,5,31};
            Byte target[size]{};
            auto invoke=[&](Byte*,Byte* r) -> Byte {
                auto pc=names.image()+(Kind==K::Item?0x2291399:0x2295ba6)+(names.steam()?0x39b0:0);
                Fields::text(r,pc,&token);
                return 1;
            };
            VERIFY(Fields::property<Kind>(*combined,target,reader,invoke) &&
                   field<uint16_t>(target,siblingOffset)==(Kind==K::Item?80:26));
        }
        VERIFY(run("Mod42",flags?0:5,false) && run("Mod42",flags?0:5,false,true));
        if constexpr(flags) {
            VERIFY(run("Mod20;Mod21;mOd41",uint64_t{1}<<42,false));
            VERIFY(run("Mod20;Mod21;mOd41",0x80000c0000000000ULL,false,true));
        }
        VERIFY(hooks.withdraw(pass));
    }
    Node unrelated{0,"Rarity","Extra20"};
    if constexpr (Kind==K::Item) item.next=&unrelated;
    VERIFY(pair(nullptr,inherited,inherited));
    VERIFY(pair("",flags?0:5,flags?0:5));
    VERIFY(pair("Unknown",flags?0:5,flags?0:5));
    VERIFY(pair("[NONE]",flags?0:65535,flags?0:65535));
    auto stock=names.image()+(names.steam()?0x52d1090:0x52cd630);
    std::string all;
    for (unsigned i=0;i<64;++i) {
        auto name=i<43?field<const char*>(stock,i*8):names.rows()[i-43].name;
        auto expected=flags?uint64_t{1}<<i:i;
        index=i;
        VERIFY(pair(name,i<43?expected:(flags?0:5),expected));
        if constexpr(Kind!=K::Icon) if (i>=43) {
            // Keep the dynamic control, then feed the fixed XML output
            // to the actual selection and mask consumers below.
            auto copy=[](auto& target,const auto& source) {
                if (memcmp(target,source,sizeof target)) return false;
                memcpy(target,source,sizeof target);
                return true;
            };
            if constexpr(Kind==K::Item) VERIFY(copy(parsed[i].item,fixedRows[i-43].item));
            if constexpr(Kind==K::Socket) VERIFY(copy(parsed[i].socket,fixedRows[i-43].socket));
            if constexpr(Kind==K::Filter) VERIFY(copy(parsed[i].filter,fixedRows[i-43].filter));
        }
        index=64;
        if (i) all+=';';
        all+=name;
    }
    if constexpr (flags) {
        VERIFY(pair("Mod20;Extra0;eXtrA20;Extra0;[NONE];Unknown;Ship",0x40000000400ULL,0x80000c0000000400ULL));
        VERIFY(pair(all.c_str(),(uint64_t{1}<<43)-1,UINT64_MAX));
    } else {
        VERIFY(pair("eXtra20",5,63));
        VERIFY(pair("Extra20;Ship",5,5));
    }
    if constexpr (Kind==K::Filter) {
        // Reverse nesting order for the shared splitter. Accept only the
        // tokens returned to the owning mask reader, including later tokens.
        nmb::region::RegionTable regions;
        NmbRegionAddition extra{"Creator","Extra20",12,8};
        VERIFY(regions.append(&extra,1));
        const auto& limits=names.steam()?nmb::region::xml::limitSteam:nmb::region::xml::limitUbisoft;
        auto limitRead=reinterpret_cast<region_xml_test::LimitRead>(names.image()+limits.reader);
        region_xml_test::Limit limit{};
        Byte target[size]{};
        item.name="Regions";
        item.value="Moderate;Extra20";
        nmb::region::xml::Capture::limit(regions,names.image(),limits,limit.mask,[&]{
            limitRead(&limit,reader,nullptr);
            item.name=key;
            item.value="Ship;Extra0";
            Fields::row<K::Filter>(names,target,reader,reinterpret_cast<Row>(entry));
        });
        VERIFY(limit.mask==258 && field<uint64_t>(target,8)==((uint64_t{1}<<43)|1024));
        VERIFY(cursor.restored() && heap::issued==heap::released);
    }
    if constexpr (Kind==K::Item) {
        auto original=reinterpret_cast<Reader>(entry);
        Byte outer[size]{},inner[size]{};
        static void* table[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(region_xml_test::reset)};
        put(outer,0,table);
        put(inner,0,table);
        item.value="Extra0";
        auto nested=[&](Byte* p,Byte* r)->Byte {
            auto ok=original(p,r);
            item.value="Extra20";
            return ok && Fields::property<K::Item>(names,inner,r,original);
        };
        VERIFY(Fields::property<K::Item>(names,outer,reader,nested));
        VERIFY(field<uint16_t>(outer,0x10)==43 && field<uint16_t>(inner,0x10)==63);
        auto fail=[&](Byte* p,Byte* r)->Byte {original(p,r);return 0;};
        VERIFY(!Fields::property<K::Item>(names,outer,reader,fail));
        VERIFY(field<uint16_t>(outer,0x10)==43 && cursor.restored() && heap::issued==heap::released);

        // A Region row nested inside the Item frame uses the same XML
        // helper and a name valid in both families, with another ordinal.
        nmb::region::RegionTable regions;
        NmbRegionAddition extra{"Creator","Extra20",12,8};
        VERIFY(regions.append(&extra,1));
        const auto& layout=names.steam()?nmb::region::xml::steam:nmb::region::xml::ubisoft;
        const auto& region=layout.choices[4];
        auto regionRead=reinterpret_cast<Row>(names.image()+region.reader);
        Byte good[0x80]{};
        item.value="Extra0";
        auto cross=[&](Byte* p,Byte* r)->Byte {
            auto ok=original(p,r);
            item.name="Region";
            item.value="Extra20";
            nmb::region::xml::Capture::choice(regions,names.image(),region,good,[&]{
                regionRead(good,r);
                return Byte{1};
            });
            return ok;
        };
        put(outer,0x10,uint16_t{5});
        VERIFY(Fields::property<K::Item>(names,outer,reader,cross));
        VERIFY(field<uint16_t>(outer,0x10)==43 && field<uint16_t>(good,region.offset)==8);
        VERIFY(cursor.restored() && heap::issued==heap::released);
    }
    root.child=nullptr;
    return 0;
}
}

std::shared_ptr<const nmb::item_allocation::Names> switchOnAllocation;
bool nestedStockIcon{};
bool checkStockIcon(const nmb::item_allocation::Names& names) {
    using namespace nmb::item_allocation;
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    Node root{0,"Root"},key{0,"Allocation","Extra20"};
    root.child=&key;
    void* stack[8]{};
    Byte reader[0x140]{};
    pool_test::put(reader,8,stack);
    pool_test::put(reader,0x10,stack);
    pool_test::put(reader,0x18,stack+8);
    pool_test::put(reader,0x20,&root);
    pool_test::put(reader,0x138,&root);
    reader[0x91]=1;
    nmb::region::PoolCursor cursor(reader);
    Byte outer[16]{5},inner[16]{6};
    auto entry=names.image()+Fields::site(Fields::Kind::Icon,names.steam()).entry;
    Fields::row<Fields::Kind::Icon>(names,outer,reader,[&](Byte*,Byte* r) {
        reinterpret_cast<fields::Row>(entry)(inner,r);
    });
    return field<uint16_t>(inner,0)==6 && field<uint16_t>(outer,0)==5 && cursor.restored();
}
unsigned char* allocateDuringConfig(size_t bytes) {
    if (switchOnAllocation) {
        auto& hooks=*keyword::routes;
        auto next=std::move(switchOnAllocation);
        auto current=hooks.current();
        nestedStockIcon=checkStockIcon(*current->names);
        if (!hooks.withdraw(current) || !hooks.begin(std::move(next))) std::abort();
    }
    return pool_test::child_test::acquire(bytes);
}
// This selector uses a compact GUID list, unlike AddItem's runtime
// socket rows. Only the asset registry and owner are test doubles.
template<class Seed>
int xmlSocketSelection(unsigned char* image,bool steam,Seed seed,const std::array<Parsed,64>& parsed) {
    using namespace nmb::item_allocation;
    using pool_test::put;
    struct Registry {
        void** methods;
        alignas(8) Byte assets[2][64];
        static Byte* lookup(Registry* self,uint32_t guid) {
            return guid==101 || guid==102 ? self->assets[guid-101] : nullptr;
        }
    };
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(Registry::lookup)};
    Registry registry{methods,{}};
    alignas(16) Byte owner[0x40]{},wrapper[16]{},building[32]{},container[64]{};
    uint64_t slots[2]{};
    put(owner,0,+slots);
    put(owner,8,slots+2);
    put(owner,0x38,+wrapper);
    put(wrapper,8,+building);
    put(building,0x18,+container);
    auto accepts=reinterpret_cast<Byte(*)(Byte*,int,uint32_t)>(image+(steam?0x142ace0:0x1427320));
    auto site=steam?0x62da330:0x62d5060;
    auto previous=field<void*>(image,site);
    VERIFY(!previous && seed(site,&registry));
    auto check=[&]() -> int {
        for (unsigned i=0;i<64;++i) {
            unsigned other=(i+1)%64;
            pool_test::bind(registry.assets[0],0x2e1,parsed[i].item);
            pool_test::bind(registry.assets[1],0x2e1,parsed[other].item);
            for (unsigned j=0;j<64;++j) {
                pool_test::bind(container,0x2e4,parsed[j].socket);
                VERIFY(accepts(owner,0,101)==Byte(j==i));
                VERIFY(accepts(owner,1,102)==Byte(j==other));
            }
            pool_test::bind(container,0x2e4,parsed[i].socket);
            slots[1]=102;
            VERIFY(accepts(owner,0,101) && !accepts(owner,0,102));
            slots[1]=0;
            VERIFY(!accepts(owner,-1,101) && !accepts(owner,2,101) && !accepts(owner,0,103));
            VERIFY(!slots[0] && !slots[1]);
        }
        return 0;
    };
    int result=check();
    VERIFY(seed(site,previous) && !result);
    std::puts("XML socket selection: 64 x 64 pairs on both empty slots, occupied neighbor and invalid inputs");
    return 0;
}

// An integration fixture can publish its own full table after the
// startup edits and before the first XML load. Keep the host standalone.
using RegisterNames=std::shared_ptr<const nmb::item_allocation::Names>(*)();
int columns(unsigned char* image,bool steam,bool joint,RegisterNames publishNames) {
    using namespace nmb::item_allocation;
    using pool_test::put;
    std::array<Addition,21> rows{};
    for (unsigned i=0;i<rows.size();++i) {
        rows[i]={"Creator","",uint16_t(57+i),uint16_t(43+i)};
        sprintf_s(rows[i].name,"Extra%u",i);
    }
    auto names=Names::create(image,steam,rows);
    memset(rows[1].name,'Y',16);
    memset(rows[2].name,'Z',63);
    auto fieldNames=Names::create(image,steam,rows);
    VERIFY(names && fieldNames && !Names::create(image,!steam,rows));
    for (auto bad:{"Mod20","none","COUNT","extra0","5Start","-"}) {
        strcpy_s(rows.back().name,bad);
        VERIFY(!Names::create(image,steam,rows));
    }
    auto small=Names::create(image,steam,std::span(rows).first(1));
    VERIFY(small);
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    Node root{0,"Root"},group{0,"AllocationText"},first{0,"Extra0"},last{0,"Extra20"},
        text{0,"Text","337"},search{0,"ItemSearchText","440"},weight{0,"AdditionalWeight","-7"};
    Byte reader[0x140]{};
    void* stack[8]{};
    put(reader,8,stack);
    put(reader,0x10,stack);
    put(reader,0x18,stack+8);
    put(reader,0x20,&root);
    put(reader,0x138,&root);
    reader[0x91]=1;
    nmb::region::PoolCursor cursor(reader);
    // Stand in for initialized singleton rows in the private PE.
    auto seed=[&](size_t rva,auto value) {
        DWORD old{},discard{};
        if (!VirtualProtect(image+rva,sizeof value,PAGE_READWRITE,&old)) return false;
        put(image,rva,value);
        return VirtualProtect(image+rva,sizeof value,old,&discard)!=0;
    };
    VERIFY(seed(steam?0x642ac3c:0x6425a0c,39u));
    VERIFY(seed(steam?0x642ac48:0x6425a18,Text{31,32}) && seed(steam?0x6428404:0x64231d4,51u));
    VERIFY(MH_Initialize()==MH_OK);
    auto replace=[&](size_t rva,auto target) {
        return MH_CreateHook(image+rva,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(replace(steam?0x43d8d00:0x43d5420,pool_test::child_test::compareBytes));
    VERIFY(replace(steam?0x43d8b60:0x43d5280,pool_test::child_test::zero));
    VERIFY(replace(steam?0x43d82b0:0x43d49d0,pool_test::child_test::moveBytes));
    VERIFY(replace(steam?0x43d5968:0x43d2088,allocateDuringConfig));
    VERIFY(replace(steam?0x43d5960:0x43d2080,pool_test::child_test::release));

    SearchPlan keywordPlan(image,steam);
    VERIFY(keywordPlan.ready());

    VERIFY(display::labels::install(image,steam)==0);
    for (auto guard:{0x6425a00,0x6425a08,0x6425a10,0x6425a20,0x6425a38,0x6425a40,0x64231c8,0x64231d0})
        VERIFY(seed(guard+(steam?0x5230:0),INT32_MIN));
    VERIFY(fields::prepare(image)==0 && display::install(image,steam)==0 && keyword::install(image,steam)==0);
    auto& hooks=*keyword::routes;
    VERIFY(!hooks.begin(names) && !hooks.current());
    VERIFY(display::labels::activate(seed,joint)==0);
    VERIFY(keywordPlan.matches(joint?64:43));
    if (publishNames) {
        fieldNames=publishNames();
        VERIFY(fieldNames && fieldNames->image()==image && fieldNames->steam()==steam &&
               fieldNames->rows().size()==21 && !strcmp(fieldNames->rows().front().name,"Extra0") &&
               !strcmp(fieldNames->rows().back().name,"Extra20"));
    }
    VERIFY(!hooks.begin(nullptr) && !hooks.withdraw(nullptr));
    {
        // Race a one-name and a full registration. Neither contender
        // may see or replace a half-published set of columns.
        std::atomic<bool> start{};
        std::shared_ptr<ColumnPass> one;
        std::thread contender([&]{
            start.wait(false);
            one=hooks.begin(small);
        });
        start.store(true);
        start.notify_one();
        auto full=hooks.begin(fieldNames);
        contender.join();
        VERIFY(bool(one)!=bool(full));
        auto winner=hooks.current();
        VERIFY(winner && winner==(one?one:full) && winner->names==(one?small:fieldNames));
        VERIFY(hooks.withdraw(winner));
        auto next=hooks.begin(one?fieldNames:small);
        VERIFY(next && !hooks.withdraw(winner) && hooks.current()==next && hooks.withdraw(next));
    }
    std::array<Parsed,64> parsed{};
    VERIFY(fields::exercise<fields::K::Icon>(fieldNames,reader,root,"Allocation",parsed)==0);
    VERIFY(fields::exercise<fields::K::Item>(fieldNames,reader,root,"Allocation",parsed)==0);
    VERIFY(fields::exercise<fields::K::Filter>(fieldNames,reader,root,"ItemTypes",parsed)==0);
    VERIFY(fields::exercise<fields::K::Socket>(fieldNames,reader,root,"SocketAllocation",parsed)==0);
    VERIFY(lifetime<false>(image,steam,reader,root,names,seed)==0);
    // OfflineImage makes all sections read/execute. The ItemConfig
    // resolver also writes data in a writable image section. Grant only
    // that data page write access, without execute permission.
    auto data=image+(steam?0xfa1385e:0x7b5f874);
    DWORD previous{},discard{};
    VERIFY(VirtualProtect(data,2,PAGE_READWRITE,&previous));
    auto textStatus=lifetime<true>(image,steam,reader,root,fieldNames,seed);
    VERIFY(VirtualProtect(data,2,previous,&discard) && textStatus==0);
    Byte config[0x310]{},bell[0xe8+8]{},child[0x310]{},clone[0x310]{};
    put(config,0x2c8,UINT64_MAX);
    put(bell,0xe8,UINT64_MAX);
    for (unsigned i=0;i<43;++i) {
        put(config,0x170+i*8,Text{i+1,i+101});
        put(bell,0x3c+i*4,i+201);
    }
    auto narrow=Texts::decode(small,reader,config,nullptr,nullptr);
    VERIFY(narrow && narrow->at(43)->text==31 && !narrow->at(44));
    root.child=&group;
    group.child=&first;
    first.next=&last;
    first.child=&text;
    last.child=&search;
    auto base=Texts::decode(names,reader,config,nullptr,nullptr);
    VERIFY(cursor.restored() && base && !base->at(64));
    VERIFY(base->at(43)->text==337 && base->at(43)->search==32 &&
        base->at(63)->text==31 && base->at(63)->search==440);
    last.child=&text;
    first.child=nullptr;
    auto inherited=Texts::decode(names,reader,child,config,base.get());
    VERIFY(cursor.restored() && inherited && inherited->at(43)->text==337 &&
        inherited->at(63)->text==337 && inherited->at(63)->search==440);
    VERIFY(!Texts::decode(small,reader,child,config,base.get()) &&
        !Texts::decode(names,reader,child,config,nullptr) &&
        !Texts::decode(names,reader,child,clone,base.get()));
    group.name="AllocationWeightUpgrade";
    last.child=&weight;
    auto weights=Weights::decode(names,reader,bell,nullptr,nullptr);
    VERIFY(cursor.restored() && weights && !weights->at(64));
    VERIFY(*weights->at(43)==51 && *weights->at(63)==uint32_t(-7));
    root.child=nullptr;
    auto copy=Weights::decode(names,reader,child,bell,weights.get());
    VERIFY(copy && *copy->at(63)==uint32_t(-7));
    root.child=&group;
    weight.value="0";
    auto cleared=Weights::decode(names,reader,child,bell,weights.get());
    VERIFY(cleared && !*cleared->at(63) && *weights->at(63)==uint32_t(-7));
    for (unsigned i=0;i<43;++i)
        VERIFY(base->at(i)->text==i+1 && base->at(i)->search==i+101 && *weights->at(i)==i+201);
    for (auto source:{config,bell}) {
        uint64_t guard{};
        memcpy(&guard,source+(source==config?0x2c8:0xe8),8);
        VERIFY(guard==UINT64_MAX);
        memcpy(clone,source,source==config?sizeof config:sizeof bell);
        put(clone,8,child);
        if (source==config) {
            auto result=base->copyTo(source,clone,child);
            VERIFY(result && result->at(63)->search==440 && !base->copyTo(source,clone,&root));
            source[0x170]^=1;
            VERIFY(!base->copyTo(source,clone,child));
            source[0x170]^=1;
            clone[0]^=1;
            VERIFY(!base->copyTo(source,clone,child));
        } else {
            auto result=weights->copyTo(source,clone,child);
            VERIFY(result && *result->at(63)==uint32_t(-7));
            clone[0xe7]^=1;
            VERIFY(!weights->copyTo(source,clone,child));
        }
    }
    Node entries[21]{},fields[21]{};
    char keys[21][32]{},values[21][32]{};
    group.name="AllocationText";
    group.child=entries;
    for (unsigned i=0;i<21;++i) {
        sprintf_s(keys[i],"Extra%u",i);
        sprintf_s(values[i],"%u",44+i);
        fields[i]={0,"Text",values[i]};
        entries[i]={0,keys[i],nullptr,-1,0,fields+i,i<20?entries+i+1:nullptr};
    }
    auto sweep=Texts::decode(names,reader,config,nullptr,nullptr);
    VERIFY(sweep && cursor.restored());
    for (unsigned i=0;i<64;++i) VERIFY(sweep->at(i)->text==i+1);
    // The full path reads all 64 distinct text values with the same
    // names used by the socket and icon XML readers.
    Node allEntries[64]{},allFields[64]{},searchFields[64]{};
    char ids[64][16]{};
    auto stock=image+(steam?0x52d1090:0x52cd630);
    for (unsigned i=0;i<64;++i) {
        auto key=i<43?field<const char*>(stock,i*8):fieldNames->rows()[i-43].name;
        sprintf_s(ids[i],"%u",i+1);
        searchFields[i]={0,"ItemSearchText",i==63?"810":i==62?"811":i==61?"812":"0"};
        allFields[i]={0,"Text",ids[i],-1,0,nullptr,searchFields+i};
        allEntries[i]={0,key,nullptr,-1,0,allFields+i,i<63?allEntries+i+1:nullptr};
    }
    Byte isolatedBell[0xe8]{};
    group.name="AllocationWeightUpgrade";
    group.child=allEntries;
    for (unsigned i=0;i<64;++i) {
        allFields[i].name="AdditionalWeight";
        allFields[i].value=i==63?"-7":"0";
        allFields[i].next=nullptr;
    }
    auto isolated=Weights::decode(fieldNames,reader,isolatedBell,nullptr,nullptr);
    alignas(8) Byte equipped[0xe8]{},equipmentOwner[0x50]{},lastOnly[0xe8]{},linkedOwner[0x50]{};
    auto equippedPass=hooks.begin(fieldNames);
    VERIFY(equippedPass);
    auto& equipment=equippedPass->weights;
    auto bellCtor=reinterpret_cast<Byte*(*)(Byte*,Byte*)>(image+(steam?0x21ec5e0:0x21e8c30));
    VERIFY(bellCtor(lastOnly,linkedOwner)==lastOnly);
    auto linkedTable=field<Byte*>(lastOnly,0);
    VERIFY(field<Byte(*)(Byte*,Byte*)>(linkedTable,8)(lastOnly,reader));
    auto linkedRows=equipment.lookup(lastOnly);
    VERIFY(linkedRows && *linkedRows->at(63)==uint32_t(-7));
    for (unsigned i=0;i<63;++i) VERIFY(!*linkedRows->at(i));
    Byte growingBell[0xe8]{};
    for (unsigned i=43;i<64;++i) allFields[i].value=ids[i];
    auto growing=Weights::decode(fieldNames,reader,growingBell,nullptr,nullptr);
    VERIFY(bellCtor(equipped,equipmentOwner)==equipped);
    auto bellTable=field<Byte*>(equipped,0);
    VERIFY(field<Byte(*)(Byte*,Byte*)>(bellTable,8)(equipped,reader));
    VERIFY(hooks.current()==equippedPass);
    VERIFY(equipment.lookup(equipped) && *equipment.lookup(equipped)->at(63)==64 &&
           !field<uint32_t>(equipped,0xe4) && !field<uint32_t>(equipped,0x1c));
    VERIFY(growing && cursor.restored());
    VERIFY(isolated && cursor.restored() && *isolated->at(63)==uint32_t(-7));
    for (unsigned i=0;i<64;++i) {
        if (i<63) VERIFY(!*isolated->at(i));
        allFields[i]={0,"Text",ids[i],-1,0,nullptr,searchFields+i};
    }
    group.name="AllocationText";
    Node vector{0,"AllocationIcons"},firstIcon{0,"Item"},secondIcon{0,"Item"},
        high{0,"Allocation","Extra20"},low{0,"Allocation","Extra0"};
    group.next=&vector;
    vector.child=&firstIcon;
    firstIcon.child=&high;
    firstIcon.next=&secondIcon;
    secondIcon.child=&low;
    auto ctor=reinterpret_cast<Byte*(*)(Byte*,Byte*)>(image+(steam?0x2296fb0:0x2293600));
    auto actual=ctor(pool_test::child_test::acquire(0x310),nullptr);
    auto methods=field<Byte*>(actual,0);
    auto readConfig=field<Byte(*)(Byte*,Byte*)>(methods,8);
    // Use reverse order so a vector index cannot stand in for the
    // parsed ordinal. Each row owns an empty icon path in this test.
    Node iconRows[64]{},iconValues[64]{};
    for (unsigned i=0;i<64;++i) {
        iconValues[i]={0,"Allocation",allEntries[63-i].name};
        iconRows[i]={0,"Item",nullptr,-1,0,iconValues+i,i<63?iconRows+i+1:nullptr};
    }
    vector.child=iconRows;
    VERIFY(readConfig(actual,reader) && cursor.restored());
    auto begin=field<Byte*>(actual,0x2c8);
    VERIFY(begin && field<Byte*>(actual,0x2d0)==begin+64*16);
    for (unsigned i=0;i<64;++i) {
        auto row=begin+i*16;
        VERIFY(field<uint16_t>(row,0)==63-i && !field<void*>(row,8));
        memcpy(parsed[63-i].icon,row,sizeof parsed[63-i].icon);
    }
    // Restore the two-entry configuration for precedence and reload tests.
    vector.child=&firstIcon;
    VERIFY(readConfig(actual,reader) && cursor.restored());
    VERIFY(equippedPass->texts.lookup(actual) && equippedPass->weights.lookup(equipped));
    VERIFY(keyword::run(actual,equippedPass,parsed,equipped,lastOnly,joint,seed)==0 && !hooks.current());
    field<void*(*)(Byte*,unsigned)>(linkedTable,0)(lastOnly,0);
    VERIFY(!equipment.lookup(lastOnly) && *linkedRows->at(63)==uint32_t(-7));
    {
        auto fixed=Names::fixedAllocations(image,steam);
        auto pass=hooks.begin(fixed);
        VERIFY(pass);
        vector.child=iconRows;
        for(unsigned i=0;i<21;++i) iconValues[i].value=fixed->rows()[20-i].name;
        VERIFY(readConfig(actual,reader) && cursor.restored());
        auto fixedIcons=field<Byte*>(actual,0x2c8);
        VERIFY(fixedIcons && field<Byte*>(actual,0x2d0)==fixedIcons+64*16);
        for(unsigned i=0;i<64;++i) {
            auto row=fixedIcons+i*16;
            VERIFY(field<uint16_t>(row,0)==63-i && !field<void*>(row,8));
            memcpy(parsed[63-i].icon,row,sizeof parsed[63-i].icon);
        }
        vector.child=&firstIcon;
        VERIFY(hooks.withdraw(pass));
    }
    // Each withdrawal is followed by a fresh native read. Even a reused
    // property address must start with neither family's previous rows.
    equippedPass->texts.close();
    auto reload=[&]() -> std::shared_ptr<ColumnPass> {
        auto fresh=hooks.begin(fieldNames);
        if (!fresh || hooks.withdraw(equippedPass) || fresh->weights.lookup(equipped) ||
            fresh->texts.lookup(actual) || !readConfig(actual,reader) || !cursor.restored() ||
            !fresh->texts.lookup(actual)) return {};
        return fresh;
    };
    VERIFY(display::labels::run(actual,reload,seed,parsed)==0);
    auto finalPass=reload();
    VERIFY(finalPass && display::run(image,steam,actual,&finalPass->texts,seed,parsed)==0);
    field<void*(*)(Byte*,unsigned)>(methods,0)(actual,1);
    // Withdraw during vector growth. Extra20 exists only on the
    // old pass, which owns both this read and its nested icon rows.
    auto pinned=hooks.begin(fieldNames);
    VERIFY(pinned);
    auto delayed=ctor(pool_test::child_test::acquire(0x310),nullptr);
    switchOnAllocation=small;
    VERIFY(readConfig(delayed,reader) && cursor.restored() && !switchOnAllocation && nestedStockIcon);
    auto replacement=hooks.current();
    auto icons=field<Byte*>(delayed,0x2c8);
    VERIFY(replacement && replacement->names==small && !replacement->texts.lookup(delayed) &&
        pinned->texts.lookup(delayed) && icons && field<Byte*>(delayed,0x2d0)==icons+32 &&
        field<uint16_t>(icons,0)==63 && field<uint16_t>(icons,16)==43);
    field<void*(*)(Byte*,unsigned)>(methods,0)(delayed,1);
    VERIFY(!pinned->texts.lookup(delayed) && hooks.withdraw(replacement));
    if (publishNames) {
        VERIFY(nmb::enum_sources::publishedCatalog());
        namespace source=nmb::enum_sources;
        using P=nmb::region::RewardPass;
        source::SelectedCache cachePass(hooks);
        auto& workerPass=cachePass.worker();
        Byte cache{},worker{},registry{},job{},buffer{},argument{};
        P::Sample empty{&cache,&cache,&worker,nullptr,nullptr,0,0};
        P::Sample running{&cache,&cache,&worker,&registry,&registry,1,0};
        auto drained=running,done=running;
        drained.issued=drained.done=3;
        done.issued=done.done=0;
        unsigned start=steam?0xa67f04u:0xa645b4u,finish=steam?0xa67f0cu:0xa645bcu;
        unsigned shift=steam?0x39b0u:0u;
        P::Job task{&job,&worker,&buffer,&argument,0};
        VERIFY(!cachePass.start(steam?0xe139cu:0xe0424u,empty));
        // A busy column slot must not leave the Region half published.
        auto occupied=hooks.begin(small);
        VERIFY(occupied && !cachePass.start(start,empty) && !workerPass.capture() &&
               hooks.current()==occupied && hooks.withdraw(occupied));
        auto property=ctor(pool_test::child_test::acquire(0x310),nullptr);
        auto ticket=cachePass.start(start,empty);
        VERIFY(ticket && !hooks.current());
        constexpr unsigned sites[]{0x20448e0u,0x2044b7au,0x2044ea5u};
        for (unsigned kind=0;kind<3;++kind) {
            task.kind=kind;
            VERIFY(workerPass.enqueue(ticket,task));
            if (!kind) VERIFY(workerPass.started(ticket,running));
            P::Dispatch dispatch(workerPass,task);
            P::Load load(workerPass,sites[kind]+shift,&registry);
            if (kind==2) {
                VERIFY(readConfig(property,reader) && cursor.restored());
                auto selectedIcons=field<Byte*>(property,0x2c8);
                VERIFY(selectedIcons && field<uint16_t>(selectedIcons,0)==63 && field<uint16_t>(selectedIcons,16)==43);
            }
            load.returned(true);
        }
        VERIFY(workerPass.join(ticket,0x2037edeu+shift,drained) && !hooks.current());
        VERIFY(workerPass.finish(ticket,finish,done) && workerPass.pin(ticket,done));
        auto leased=hooks.current();
        VERIFY(leased && leased->names==fieldNames && leased->texts.lookup(property));
        // Keep a separate worker inside Load across the exact same sort.
        // Its old access must close even if all native addresses still match.
        P waiting(steam);
        ColumnSlot extra;
        auto selected=source::publishedCatalog();
        VERIFY(selected && !extra.reserveStock(nullptr) && extra.reserveStock(&waiting));
        extra.releaseStock(&workerPass);
        VERIFY(!extra.begin(fieldNames) && !extra.reserveStock(&workerPass));
        extra.releaseStock(&waiting);
        auto pending=waiting.start(image,selected->regions,start,empty,
                                   {source::pass.published(),source::selectionActive});
        auto pendingColumns=extra.begin(fieldNames,&waiting,pending);
        task.kind=0;
        VERIFY(pendingColumns && !extra.reserveStock(&waiting) && waiting.enqueue(pending,task));
        {
            P::Dispatch dispatch(waiting,task);
            P::Load load(waiting,sites[0]+shift,&registry);
            VERIFY(extra.writer()==pendingColumns && pendingColumns->writing());
            std::thread retire([]{source::pass.begin();source::pass.finish();});
            retire.join();
            VERIFY(!extra.writer() && !pendingColumns->writing() && !waiting.capture());
            load.returned(true);
        }
        VERIFY(!waiting.started(pending,running) && !waiting.enqueue(pending,task));
        VERIFY(!hooks.current() && !leased->readable() && !workerPass.pin(ticket,done) &&
               !workerPass.capture() && !cachePass.start(start,empty));
        field<void*(*)(Byte*,unsigned)>(methods,0)(property,1);
        VERIFY(!leased->texts.lookup(property));
        printf("Selected cache: original XML, three jobs, publication and cross-thread retirement\n");
    }
    enum class Fault {None,Collision,Read,Clone};
    for (auto problem:{Fault::None,Fault::Collision,Fault::Read,Fault::Clone}) {
        const bool valid=problem==Fault::None;
        // Both epochs deliberately reuse every native address. Only
        // the dispatch and loader which own the ticket may add rows.
        using P=nmb::region::RewardPass;
        P owner(steam);
        nmb::region::RegionTable regions;
        Byte cache{},worker{},registry{},job{},buffer{},argument{};
        P::Sample empty{&cache,&cache,&worker,nullptr,nullptr,0,0};
        P::Sample running{&cache,&cache,&worker,&registry,&registry,1,0};
        auto drained=running,done=running;
        drained.issued=drained.done=3;
        done.issued=done.done=0;
        unsigned start=steam?0xa67f04u:0xa645b4u,finish=steam?0xa67f0cu:0xa645bcu;
        unsigned shift=steam?0x39b0u:0u;
        P::Job task{&job,&worker,&buffer,&argument,0};
        auto old=owner.start(image,regions,start,empty);
        VERIFY(!owner.bind(old,image,!steam) && !owner.bind(old,image+1,steam));
        auto before=hooks.beginBound(fieldNames,owner,old);
        VERIFY(before && !hooks.current() && !hooks.begin(small) && !owner.bind(old,image,steam));
        VERIFY(owner.enqueue(old,task));
        auto property=ctor(pool_test::child_test::acquire(0x310),nullptr);
        alignas(8) Byte positive[0xe8]{},negative[0xe8]{},owners[3][0x50]{};
        VERIFY(bellCtor(positive,owners[0])==positive && bellCtor(negative,owners[1])==negative);
        auto readBell=field<Byte(*)(Byte*,Byte*)>(bellTable,8);
        auto copyBell=field<Byte*(*)(Byte*,Byte*)>(bellTable,0x40);
        auto destroyBell=field<void*(*)(Byte*,unsigned)>(bellTable,0);
        Byte* copiedBell{};
        std::shared_ptr<ColumnPass> next;
        {
            P::Dispatch staleJob(owner,task);
            P::Load staleLoad(owner,0x20448e0u+shift,&registry);
            VERIFY(before->writing() && !hooks.current());
            auto fresh=owner.start(image,regions,start,empty);
            VERIFY(!before->writing() && hooks.withdraw(before));
            VERIFY(!hooks.beginBound(small,owner,old));
            next=hooks.beginBound(fieldNames,owner,fresh);
            VERIFY(next && !next->writing() && !hooks.current());
            VERIFY(readConfig(property,reader) && cursor.restored() && !next->texts.lookup(property));
            auto defaults=field<Byte*>(property,0x2c8);
            VERIFY(defaults && field<uint16_t>(defaults,0)!=63);
            constexpr unsigned pcs[]{0x20448e0u,0x2044b7au,0x2044ea5u};
            for (unsigned kind=0;kind<3;++kind) {
                task.kind=kind;
                VERIFY(owner.enqueue(fresh,task));
                if (!kind) VERIFY(owner.started(fresh,running) && !hooks.current());
                P::Dispatch dispatch(owner,task);
                VERIFY(!next->writing());
                P::Load load(owner,pcs[kind]+shift,&registry);
                VERIFY(next->writing() && !hooks.current());
                bool foreign=false;
                std::thread outsider([&]{foreign=next->writing() || bool(hooks.current());});
                outsider.join();
                VERIFY(!foreign);
                if (kind==2) {
                    VERIFY(readConfig(property,reader) && cursor.restored() && next->texts.lookup(property));
                    auto list=field<Byte*>(property,0x2c8);
                    VERIFY(list && field<uint16_t>(list,0)==63 && field<uint16_t>(list,16)==43);
                    // Preserve native success while forcing a companion
                    // failure in either the reader or the clone.
                    if (problem==Fault::Read) next->weights.close();
                    group.name="AllocationWeightUpgrade";
                    for (auto& cell:allFields) {
                        cell.name="AdditionalWeight";
                        cell.next=nullptr;
                    }
                    VERIFY(readBell(positive,reader) && cursor.restored());
                    VERIFY(next->writing()==(problem!=Fault::Read));
                    VERIFY(field<uint32_t>(positive,0x3c+42*4)==43);
                    auto loaded=next->weights.lookup(positive);
                    VERIFY(bool(loaded)==(problem!=Fault::Read));
                    if (loaded) VERIFY(*loaded->at(63)==64 && *loaded->at(44)==45);
                    if (problem==Fault::Clone) next->weights.close();
                    copiedBell=copyBell(positive,owners[2]);
                    VERIFY(copiedBell && copiedBell!=positive);
                    VERIFY(next->writing()==(valid || problem==Fault::Collision));
                    VERIFY(field<uint32_t>(copiedBell,0x3c+42*4)==43);
                    auto copied=next->weights.lookup(copiedBell);
                    VERIFY(bool(copied)==(valid || problem==Fault::Collision));
                    if (copied) VERIFY(*copied->at(63)==64 && *copied->at(44)==45);
                    allFields[63].value="-7";
                    VERIFY(readBell(negative,reader) && cursor.restored());
                    auto penalty=next->weights.lookup(negative);
                    VERIFY(bool(penalty)==(valid || problem==Fault::Collision));
                    if (penalty) VERIFY(*penalty->at(63)==uint32_t(-7));
                    VERIFY(next->writing()==(valid || problem==Fault::Collision));
                    group.name="AllocationText";
                    for (unsigned j=0;j<64;++j)
                        allFields[j]={0,"Text",ids[j],-1,0,nullptr,searchFields+j};
                }
                load.returned(true);
                VERIFY(!next->writing());
            }
            if (problem==Fault::Collision) {
                // A late reader now mutates the populated property in
                // Vanilla. Refuse the compromised catalog as a whole.
                VERIFY(readConfig(property,reader) && cursor.restored() && !next->texts.lookup(property));
            }
            VERIFY(owner.join(fresh,0x2037edeu+shift,drained) && !hooks.current());
            VERIFY(owner.finish(fresh,finish,done) && !hooks.current());
            bool visible=false;
            std::thread consumer([&]{visible=hooks.current()==next;});
            consumer.join();
            VERIFY(visible==valid);
            staleLoad.returned(true);
        }
        VERIFY(hooks.current()==(valid?next:nullptr) && !next->writing());
        VERIFY(display::labels::checkBound(property,seed,parsed,valid)==0);
        VERIFY(keyword::equipment::check(copiedBell,negative,seed,valid,true)==0);
        auto other=owner.start(image,regions,start,empty);
        VERIFY(!hooks.current() && hooks.withdraw(next) && !hooks.beginBound(small,owner,old));
        destroyBell(copiedBell,1);
        destroyBell(positive,0);
        destroyBell(negative,0);
        VERIFY(!next->weights.lookup(copiedBell) && !next->weights.lookup(positive) &&
               !next->weights.lookup(negative));
        field<void*(*)(Byte*,unsigned)>(methods,0)(property,1);
        VERIFY(!next->texts.lookup(property));
        task.kind=0;
        VERIFY(owner.enqueue(other,task) && !hooks.beginBound(fieldNames,owner,other));
    }
    VERIFY(pool_test::child_test::intact() && pool_test::child_test::issued==pool_test::child_test::released);
    reader[0x91]=0;
    VERIFY(!Weights::decode(names,reader,bell,nullptr,nullptr) && cursor.restored());
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    keyword::routes.reset();
    keyword::originals={};
    // The projected call remains in the private image after teardown.
    // It must still give the icon reader a valid stock-only projection.
    Byte stockAsset[64]{},stockConfig[0x310]{};
    pool_test::bind(stockAsset,0x2e3,stockConfig);
    put(stockConfig,0x170+42*8,820u);
    put(stockConfig,0x2c8,UINT64_MAX);
    auto view=TextRouting<keyword::state>::icons(stockAsset);
    VERIFY(view && field<uint32_t>(view,0x310+42*8)==820 && !field<uint32_t>(view,0x310+43*8));
    VERIFY(display::baseline(image,steam,true)==0);
    keyword::registryHooks={};
    // Run the selection sweep with distinct, nonzero values: zero also
    // represents an unsuccessful lookup in the native icon routine.
    VERIFY(xmlSocketSelection(image,steam,seed,parsed)==0);
    VERIFY(consumers(image,steam,*isolated,isolatedBell,*sweep,*weights,parsed,joint)==0);
    VERIFY(rewards::run(image,steam,isolatedBell,*isolated,bell,*weights,growingBell,*growing)==0);
    VERIFY(rewards::draw(image,steam,seed,isolatedBell,*isolated,growingBell,*growing,
                         parsed,joint,reader,root,equipment,equipped)==0);
    equipment.retire(equipped);
    field<void*(*)(Byte*,unsigned)>(bellTable,0)(equipped,0);
    return 0;
}

struct Item {
    unsigned char prefix[0x10]{};
    uint16_t allocation{};
    unsigned char other[0x3a]{};
    uint32_t category{};
};
struct Row {
    uint32_t asset{},padding{};
    uint64_t mask{};
    uint32_t category{},tail{};
};
struct Filter {
    unsigned char prefix[0x10]{};
    Row *begin,*end,*capacity;
    uint32_t infotip{};
};
static_assert(offsetof(Item,category)==0x4c && offsetof(Row,mask)==8 &&
              sizeof(Row)==24 && offsetof(Filter,end)==0x18);
extern "C" uintptr_t AllocationBlock(void*,const void*,const void*,const void*);
extern "C" uintptr_t AllocationSelected();
extern "C" uintptr_t AllocationPicker(void*,const void*,const void*);
uintptr_t accepted() { return 1; }
uintptr_t rejected() { return 0; }
uintptr_t invalid() { return 2; }

// Stop at the original branch destinations. In particular do not let an
// extended icon read the stock text array or execute an exception helper.
int blocks(nmb_test::OfflineImage& image,bool steam,unsigned count) {
    const auto& sites=steam?nmb::item_allocation::steam:nmb::item_allocation::ubisoft;
    auto icon=image.base+sites[2].start;
    auto socket=image.base+sites[3].start;
    auto lists=image.base+sites[4].start;
    auto picker=image.base+sites[5].start;
    auto stop=[](unsigned char* at,uintptr_t(*result)()) {
        return MH_CreateHook(at,reinterpret_cast<void*>(result),nullptr)==MH_OK;
    };
    VERIFY(stop(picker+0xed,accepted) && stop(picker+0x1d6,rejected) && stop(picker+0x495,invalid));
    VERIFY(stop(picker+0x2e8,accepted) && stop(picker+0x43c,rejected) && stop(picker+0x48f,invalid));
    VERIFY(stop(icon+0x96,AllocationSelected) && stop(icon+0xa2,rejected) && stop(icon+0x177,invalid));
    VERIFY(stop(socket+0x178,accepted) && stop(socket+0x157,rejected) && stop(socket+0x180,invalid));
    VERIFY(stop(lists+0x104,accepted) && stop(lists+0x146,rejected) && stop(lists+0x2bc,invalid));
    VERIFY(stop(lists+0x22c,accepted) && stop(lists+0x26f,rejected) && stop(lists+0x2b6,invalid));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    struct Container { uint64_t prefix[3]{},mask{}; } container;
    struct Icon { uint16_t allocation{}; unsigned char rest[14]{}; } icons[3]{};
    static_assert(sizeof(Icon)==16 && offsetof(Container,mask)==0x18);
    Item item{};
    item.category=17;
    Row row{42,0,0,17,0};
    for (unsigned i=0;i<count;++i) {
        item.allocation=static_cast<uint16_t>(i);
        icons[0].allocation=static_cast<uint16_t>((i+1)%count);
        icons[1].allocation=icons[2].allocation=item.allocation;
        for (unsigned j=0;j<count;++j) {
            row.mask=container.mask=uint64_t{1}<<j;
            for(auto entry:{picker+0xc3,picker+0x2bd})
                VERIFY(AllocationPicker(entry,&container,&item)==(i==j));
            VERIFY(AllocationBlock(socket+0x135,&container,&item,nullptr)==(i==j));
            for (auto entry:{lists+0xba,lists+0x1db})
                VERIFY(AllocationBlock(entry,&row,&item,nullptr)==(i==j));
            auto expected=j==icons[0].allocation?icons:(j==i?icons+1:nullptr);
            VERIFY(AllocationBlock(icon+0x60,&container,icons,icons+3)==reinterpret_cast<uintptr_t>(expected));
        }
        row.mask=container.mask=0;
        for(auto entry:{picker+0xc3,picker+0x2bd})
            VERIFY(!AllocationPicker(entry,&container,&item));
        VERIFY(!AllocationBlock(socket+0x135,&container,&item,nullptr));
        VERIFY(!AllocationBlock(icon+0x60,&container,icons,icons+3));
        for (auto entry:{lists+0xba,lists+0x1db}) {
            VERIFY(AllocationBlock(entry,&row,&item,nullptr)==1);
            row.category=18;
            VERIFY(!AllocationBlock(entry,&row,&item,nullptr));
            row.category=17;
        }
    }
    // List order wins even when a lower-numbered bit also matches.
    icons[0].allocation=static_cast<uint16_t>(count-1);
    icons[1].allocation=0;
    container.mask=(uint64_t{1}<<(count-1))|1;
    VERIFY(AllocationBlock(icon+0x60,&container,icons,icons+3)==reinterpret_cast<uintptr_t>(icons));
    for (unsigned bad:{count,0xffffu}) {
        item.allocation=icons[0].allocation=static_cast<uint16_t>(bad);
        row.mask=container.mask=1;
        VERIFY(AllocationBlock(icon+0x60,&container,icons,icons+3)==2);
        for(auto entry:{picker+0xc3,picker+0x2bd})
            VERIFY(AllocationPicker(entry,&container,&item)==2);
        VERIFY(AllocationBlock(socket+0x135,&container,&item,nullptr)==2);
        for (auto entry:{lists+0xba,lists+0x1db}) {
            VERIFY(AllocationBlock(entry,&row,&item,nullptr)==2);
            row.mask=0;
            VERIFY(AllocationBlock(entry,&row,&item,nullptr)==1);
            row.mask=1;
        }
    }
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    return 0;
}
int schedulerGuards(unsigned char* image,bool steam) {
    namespace sch=nmb::enum_sources::scheduler;
    const unsigned delta=steam?0x39b0u:0;
    const unsigned table=steam?0x52abf78u:0x52a7300u;
    nmb::HookRegistry registry;
    void* original=nullptr;
    auto untouched=image+0x1000;
    VERIFY(registry.require({"unrelated",untouched,image+0x2000,&original}));
    auto oldBase=sch::base;
    auto oldSteam=sch::steam;
    auto reject=[&](unsigned offset) {
        auto p=image+offset;
        DWORD old{},discard{};
        if (!VirtualProtect(p,1,PAGE_READWRITE,&old)) return false;
        *p^=1;
        bool accepted=sch::prepare(registry,image,steam);
        *p^=1;
        return VirtualProtect(p,1,old,&discard) && FlushInstructionCache(GetCurrentProcess(),p,1) &&
            !accepted && registry.hooks().size()==1 && registry.hooks()[0].target==untouched &&
            !original && oldBase==sch::base && oldSteam==sch::steam;
    };
    const unsigned reload=steam?0xa67ea7u:0xa64557u;
    for (unsigned byte:{0,2,61,73,81,91,100}) VERIFY(reject(reload+byte));
    for (unsigned site:{0x2037e55,0x2037e71,0x2037e78,0x2037ecf,0x2037ee3,0x2037eef,
                        0x2037e3b,0x1f757a5,0x2031dc3,0x2032466,0x203295b,0x204482f,0x2042bee})
        VERIFY(reject(site+delta));
    for (unsigned slot:{0x18,0x28,0x68,0x70}) VERIFY(reject(table+slot));
    for (unsigned site:{0x6b011,0x783c1}) VERIFY(reject(site));
    // Keep the 16-byte entry fingerprints intact while corrupting a
    // branch, a counter, a worker argument or a late call destination.
    for (unsigned site:{0x1fbb8cf,0x1fbb91b,0x1fbb925,0x1f7513d,0x1f755e4,0x20448a3,
            0x2044841,0x2044854,0x2044868,0x204485d,0x2044871,0x2044884,0x2044894,
            0x2037dd8,0x2043695,0x204396b,0x2044ae2,0x2044b34,0x2044e21,0x2043d70,
            0x2037e8e,0x2037eec,0x2037dd1,0x20448cd,0x20436d5,0x20439ab,0x2044b2d,
            0x2044e1a,0x204515a,0x1f7515b,0x1fbb983}) VERIFY(reject(site+delta));
    // A provider can own an address before a single byte is changed.
    for (unsigned site:{0x2037db0,0x1f75630,0x2044898,0x2031cc0,0x2031dd0,0x20324a0,0x2044040,0x2040c60}) {
        auto reserved=registry;
        reserved.reserve(image+site+delta,0,1);
        VERIFY(!sch::prepare(reserved,image,steam) && reserved.hooks().size()==1 &&
            reserved.reservations().size()==1 && !reserved.rejection() && oldBase==sch::base && oldSteam==sch::steam);
    }
    for (unsigned site:{reload,reload+100,table+0x29,0x6b011u,0x2037e55+delta,0x2037eef+delta,
                       0x2044e1a+delta,0x1fbb91b+delta,0x2042bee+delta}) {
        auto reserved=registry;
        reserved.reserve(image+site,0,1);
        VERIFY(!sch::prepare(reserved,image,steam) && reserved.hooks().size()==1 &&
               reserved.reservations().size()==1 && !reserved.rejection());
        auto other=registry;
        void* competitor=nullptr;
        VERIFY(other.require({"other",image+site,image+0x3000,&competitor,0,1}));
        VERIFY(!sch::prepare(other,image,steam) && other.hooks().size()==2 &&
               other.reservations().empty() && !other.rejection());
    }
    void* competing=nullptr;
    auto conflict=registry;
    VERIFY(conflict.require({"competing",image+0x2044898+delta,image+0x3000,&competing,0,1}));
    VERIFY(!sch::prepare(conflict,image,steam) && conflict.hooks().size()==2 && !conflict.rejection());
    registry.reserve(image+0x2044899+delta,0,1);
    VERIFY(sch::prepare(registry,image,steam) && registry.hooks().size()==9 && !original);
    VERIFY(!registry.require({"late",image+0x2044898+delta,image+0x3000,&competing,0,1}) &&
        registry.rejection() && registry.rejection()->reason==nmb::HookRejectionReason::overlapping_ranges);
    // This test stages only. Leave the actual owner free to bind later.
    sch::base=oldBase;
    sch::steam=oldSteam;
    std::puts("XML scheduler preflight: altered routes and reservations rejected, unrelated registration retained");
    return 0;
}

int run(nmb_test::OfflineImage& image,bool steam,bool joint,RegisterNames publishNames=nullptr) {
    VERIFY(schedulerGuards(image.base,steam)==0);
    namespace ia=nmb::item_allocation;
    const auto& sites=steam?ia::steam:ia::ubisoft;
    auto equip=reinterpret_cast<unsigned char(*)(const uint64_t*,uint64_t)>(image.base+sites[0].start);
    auto filter=reinterpret_cast<unsigned char(*)(void*,const Item*,const Filter*,int)>(image.base+sites[1].start);
    auto sweep=[&](unsigned count) -> int {
        Item item{};
        item.category=17;
        Row rows[2]{{77,1,0,0,1},{88,2,0,17,2}};
        Filter f{{},rows,rows+2,rows+2,1};
        VERIFY(!filter(nullptr,&item,&f,-1) && !filter(nullptr,&item,&f,2));
        for (unsigned i=0;i<count;++i) {
            item.allocation=static_cast<uint16_t>(i);
            // Only a filter row treats an empty mask as a wildcard.
            VERIFY(!equip(&rows[0].mask,i) && filter(nullptr,&item,&f,0));
            for (unsigned j=0;j<count;++j) {
                rows[1].mask=uint64_t{1}<<j;
                VERIFY(equip(&rows[1].mask,i)==(i==j));
                VERIFY(filter(nullptr,&item,&f,1)==(i==j));
            }
            rows[1].category=18;
            rows[1].mask=uint64_t{1}<<i;
            VERIFY(!filter(nullptr,&item,&f,1));
            rows[1].mask=0;
            VERIFY(!filter(nullptr,&item,&f,1));
            rows[1].category=17;
        }
        return 0;
    };
    VERIFY(display::baseline(image.base,steam,false)==0);
    VERIFY(ia::TextRouting<keyword::state>::bindIcons(image.base,steam));
    VERIFY(!ia::TextRouting<keyword::state>::bindIcons(image.base,!steam));
    auto cell=testWindow<display::WalkCall::Target>(image.base);
    VERIFY(cell);
    *cell=display::project;
    ia::DisplayPlan plan(image.base,steam,{cell,display::project}),wrong(image.base,!steam,{cell,display::project});
    VERIFY(!plan.ready());
    DWORD old{};
    VERIFY(VirtualProtect(cell,sizeof *cell,PAGE_READONLY,&old));
    VERIFY(plan.ready() && !wrong.ready() && sweep(plan.original)==0);
    VERIFY(MH_Initialize()==MH_OK && blocks(image,steam,plan.original)==0);
    VERIFY(MH_Uninitialize()==MH_OK && plan.matches(plan.original));
    auto& registry=keyword::registryHooks;
    for (auto& site:sites) if (site.additional[0]) {
        nmb::HookRegistry conflict;
        conflict.reserve(image.base+site.additional[0],0,1);
        VERIFY(!plan.reserve(conflict) && plan.matches(plan.original));
    }
    VERIFY(plan.reserve(registry) && !plan.reserve(registry));
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(plan.install(registry)==MH_OK && plan.matches(plan.width) && !plan.ready());
    VERIFY(sweep(plan.width)==0 && blocks(image,steam,plan.width)==0 && plan.matches(plan.width));
    VERIFY(MH_Uninitialize()==MH_OK);
    VERIFY(display::baseline(image.base,steam,true)==0);
    return columns(image.base,steam,joint,publishNames);
}
}
