namespace workforce_test {
using namespace nmb::region::workforce;
using Owner=View;
const Tier* defaultTier() {
    static const Tier tier{23.5f,457};
    return &tier;
}
struct Result { float modifier,value; uint16_t chosen,stored; };
static_assert(sizeof(Row)==0x20 && offsetof(Row,modifier)==0x18 && sizeof(Tier)==8);
static_assert(offsetof(Owner,rows)==0x20 && sizeof(Result)==12);
extern "C" unsigned RunWorkforce(Byte*,Byte*,const Owner*,uint32_t,Result*);
unsigned absent() { return 0; }
unsigned found() { return 1; }
unsigned invalid() { return 2; }
template<class Node> int xml(Byte* base,bool steam,Byte* reader,Node& root,bool expanded) {
    using Read=void(*)(Row*,Byte*,const Row*);
    auto read=reinterpret_cast<Read>(base+(steam?0x22616d0:0x225dd20));
    Node list{0,"Tiers"},item{0,"Item"},vector{0,"VectorElement"},
        inherited{0,"InheritedIndex","1"},value{0,"WorkforceValue","12.5"},
        guid{0,"WorkforceGUID","42"},modifier{0,"GeneralModifier","1.75"};
    auto saved=root.child;
    root.child=&list;
    list.child=&item;
    list.next=&modifier;
    item.child=&vector;
    vector.child=&inherited;
    Tier original[]{{23,22},{47,42}},buffer[2]{};
    Row source{original,original+2,original+2,3,0};
    auto parse=[&](float amount,uint32_t id,float factor) {
        memcpy(buffer,original,sizeof buffer);
        Row row{buffer,buffer+2,buffer+2,source.modifier,0};
        read(&row,reader,&source);
        void *cursor{},*top{},*first{};
        memcpy(&cursor,reader+0x20,8);
        memcpy(&top,reader+0x10,8);
        memcpy(&first,reader+8,8);
        return cursor==&root && first==top && row.begin==buffer && row.end==buffer+1 &&
            row.limit==buffer+2 && buffer[0].value==amount && buffer[0].guid==id &&
            row.modifier==factor && original[1].value==47 && original[1].guid==42;
    };
    VERIFY(parse(47,42,1.75f));
    list.next=nullptr;
    inherited.value="-2";
    VERIFY(parse(23.5f,457,3));
    inherited.value="2";
    VERIFY(parse(23.5f,457,3));
    vector.next=&value;
    VERIFY(parse(12.5f,457,3));
    value.next=&guid;
    list.next=&modifier;
    VERIFY(parse(12.5f,42,1.75f));
    root.child=saved;
    Projection::Input inputs[33]{};
    inputs[7]=inputs[8]=inputs[31]={{buffer,1},1.75f};
    const Factors factors{1,2,3,4};
    const std::span<const Projection::Input> all(inputs);
    Projection tooFew(factors,all.first(7)),tooMany(factors,all);
    VERIFY(!tooFew.select(1) && !tooMany.select(1));
    Projection eight(factors,all.first(8)),full(factors,all.first(32));
    VERIFY(!eight.select(257) && !eight.select(0x80000000u) && !full.select(0));
    buffer[0]={};
    Byte building[0x158]{};
    for (unsigned j:{7u,8u,31u}) {
        if (!expanded && j>=8) continue;
        const auto mask=1u<<j;
        const auto* view=(expanded?full:eight).select(mask);
        VERIFY(view && view->factors.mine==4 && view->rows[j].begin!=buffer);
        put(building,0x70,mask);
        Result result{};
        VERIFY(RunWorkforce(base+(steam?0xa6a789:0xa66e39),building,view,42,&result)==1);
        VERIFY(result.modifier==1.75f && result.value==12.5f && result.chosen==j && result.stored==j);
    }
    return 0;
}
int exits(Byte* base,bool steam) {
    const auto offset=steam?0x3950:0;
    auto hook=[&](size_t address,auto target) {
        return MH_CreateHook(base+address+offset,reinterpret_cast<void*>(target),nullptr)==MH_OK;
    };
    VERIFY(hook(0xa66ed3,absent) && hook(0xa66f4f,found) && hook(0xa6799c,invalid));
    return 0;
}
int check(Byte* base,bool steam,bool expanded) {
    const auto offset=steam?0x3950:0;
    VERIFY(MH_Initialize()==MH_OK);
    VERIFY(exits(base,steam)==0);
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    Owner owner{};
    // Empty mask selects -1. Supply a harmless empty range in the
    // synthetic header instead of any native vtable or owner pointer.
    owner.factors.electricity=501.0f;
    Tier tiers[32][4]{};
    for (unsigned j=0;j<32;++j) {
        auto* p=tiers[j];
        p[0]={111,9};
        p[1]={float(j+100),42};
        p[2]={222,42};
        p[3]={0,43};
        owner.rows[j]={p,p+4,p+4,float(j+200),0};
    }
    Byte building[0x158]{};
    auto probe=[&](uint32_t mask,uint32_t tier,uint16_t expected) {
        put(building,0x70,mask);
        put(building,0x74,~mask);
        Result result{};
        auto route=RunWorkforce(base+offset+0xa66e39,building,&owner,tier,&result);
        const bool match=tier==42 && expected<32 && owner.rows[expected].begin!=owner.rows[expected].end;
        return result.chosen==expected && result.stored==expected &&
            result.modifier==(expected==65535?501.0f:float(expected+200)) &&
            result.value==(match?float(expected+100):0.0f) &&
            route==unsigned(!tier || match);
    };
    VERIFY(probe(0,0,65535));
    VERIFY(probe(0,42,65535)); // Synthetic header has a controlled empty range.
    for (uint16_t j=0;j<32;++j) {
        const auto mask=1u<<j;
        if (!expanded && j>=8) {
            VERIFY(probe(mask,0,65535) && probe(mask|2,42,1));
            continue;
        }
        VERIFY(probe(mask,0,j) && probe(mask,42,j) && probe(mask,43,j) && probe(mask,44,j));
        for (unsigned k=j;k<32;++k) VERIFY(probe(mask|(1u<<k),42,j));
        owner.rows[j].end=owner.rows[j].begin;
        VERIFY(probe(mask,42,j));
        owner.rows[j].end=owner.rows[j].limit;
    }
    auto* p=tiers[0];
    p[1].value=-0.0f;
    Result zero{};
    put(building,0x70,1u);
    VERIFY(!RunWorkforce(base+offset+0xa66e39,building,&owner,42,&zero) &&
        zero.value==0.0f && std::signbit(zero.value));
    p[1].value=std::numeric_limits<float>::quiet_NaN();
    Result nan{};
    VERIFY(RunWorkforce(base+offset+0xa66e39,building,&owner,42,&nan)==1 && std::isnan(nan.value));
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    return 0;
}
}
