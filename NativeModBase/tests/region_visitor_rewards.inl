// Reduced subtrees of TourismFeature's Fair pool. Keep the 70:30 split,
// then follow just the first branch of each linked pool down to an item.
namespace visitor_rewards {
struct Row {uint32_t guid,group,min,max; int weight,level;};
static_assert(sizeof(Row)==24);
struct Node {Byte asset[64],property[64];};
inline Node pools[5]{},items[2]{};
constexpr uint32_t ids[]{190130,193230,193231,192728,192729,190615,190617};
void* asset(uint32_t guid) {
    for (unsigned i=0;i<7;++i)
        if (guid==ids[i]) return i<5?pools[i].asset:items[i-5].asset;
    return nullptr;
}

template<class XmlNode> int run(Byte* image,bool steam,void(*generate)(void*),Byte* state,Byte* participant,
    bool expanded,Byte* reader,XmlNode& xml,Byte* context,Byte* regionData) {
    auto root=children::read<Byte*>(image,steam?0x62bc260:0x62b6f80);
    VERIFY(root && !image[steam?0x62bc2b0:0x62b6fc8]);
    auto meta=root-8;
    alignas(16) Byte random[0x90]{};
    put(meta,0x348,random);
    Row rows[]{{193230,0,1,1,70,0},{193231,0,1,1,30,0},
        {192728,0,1,1,1,0},{192729,0,1,1,1,0},
        {190615,0,1,1,1,0},{190617,0,1,1,1,0}};
    for (unsigned i=0;i<5;++i) {
        auto& pool=pools[i];
        bind(pool.asset,0x2bd,pool.property);
        put(pool.property,0x10,i?rows+i+1:rows);
        put(pool.property,0x18,rows+i+2);
        put(pool.property,0x20,rows+i+2);
    }
    for (uint16_t i=0;i<2;++i) {
        bind(items[i].asset,0x2e1,items[i].property);
        put(items[i].property,0x10,uint16_t{4});
        put(items[i].property,0x18,i);
    }
    reward_regions::forward=true;
    rewardLookup=asset;
    auto check=[&](uint32_t value,uint32_t expected,unsigned draws,bool emptyRegion=false) {
        // The native generator advances indexes 1 and 2, rotates and adds
        // their state words. Exercise the boundary on either side of 70%.
        memset(random,0,sizeof random);
        put(random,0,1u);
        put(random,4,2u);
        put(random,8,std::rotr(value,9));
        put(state,0x58,0xfeedu);
        auto start=child_test::issued,freed=child_test::released;
        generate(state);
        auto actual=children::read<uint32_t>(state,0x58);
        auto consumed=children::read<uint32_t>(random,0x4c);
        auto allocated=child_test::issued-start;
        auto released=child_test::released-freed;
        if (actual!=expected || consumed!=draws || (allocated==0)!=emptyRegion || allocated!=released)
            fprintf(stderr,"Visitor %u/%u draws %u/%u allocations %zu/%zu\n",
                actual,expected,consumed,draws,size_t(allocated),size_t(released));
        return actual==expected &&
            consumed==draws && children::read<uint16_t>(participant,0)==5 &&
            (allocated==0)==emptyRegion && allocated==released && child_test::intact();
    };
    constexpr uint32_t boundary=static_cast<uint32_t>(((uint64_t{70}<<32)+99)/100);
    VERIFY(check(0,190615,1) && check(boundary-1,190615,1));
    VERIFY(check(boundary,190617,1) && check(UINT32_MAX,190617,1));
    // Original eligibility recursively rejects an empty linked pool.
    // Leaf items expose no 2A5 restriction property in this fixture.
    put(pools[1].property,0x18,rows+2);
    VERIFY(check(0,190617,1));
    put(pools[1].property,0x18,rows+3);
    rows[0].weight=rows[1].weight=0;
    // A nonzero pool with no result differs from the selector returning
    // zero. The caller still consumes the empty vector and clears +58.
    VERIFY(check(0,0,0));
    // Positive total, negative member. Rejection precedes the draw.
    rows[0].weight=-1;
    rows[1].weight=3;
    VERIFY(check(0,0,0));
    rows[0].weight=0;
    rows[1].weight=1;
    VERIFY(check(0,190617,0));
    VERIFY(reward_regions::exercise(image,steam,expanded,reader,xml,context,regionData,
        pools[0].asset,pools[0].property,[&](uint32_t expected){return check(0,expected,0,expected==0);})==0);
    rewardLookup=nullptr;
    put(meta,0x348,uintptr_t{});
    reward_regions::forward=false;
    return 0;
}
}
