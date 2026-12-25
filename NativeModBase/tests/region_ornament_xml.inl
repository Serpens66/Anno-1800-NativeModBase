nmb::region::children::OrnamentCatalog* closeDuringDefault{};
Byte* emptyOrnament() {
    if (closeDuringDefault) {
        auto catalog=closeDuringDefault;
        closeDuringDefault=nullptr;
        std::thread closer([&]{catalog->close();});
        closer.join();
    }
    static Byte empty[0x130]{};
    return empty;
}
int ornamentXml(Byte* base,bool steam,nmb::region::children::Group& group,
                nmb::region::children::Source source,nmb::region::children::Identity id) {
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    Node root{0,"Ornaments"};
    Byte reader[0x140]{};
    void* stack[12]{};
    put(reader,8,stack);
    put(reader,0x10,stack);
    put(reader,0x18,stack+12);
    put(reader,0x20,&root);
    put(reader,0x138,&root);
    reader[0x91]=1;
    using namespace nmb::region::children;
    RegionTable names;
    NmbRegionAddition rows[]{{"A","North",12,8},{"B","South",13,9}};
    VERIFY(names.append(rows,2));
    Node per{0,"PerRegion"},north{0,"North"},entry{0,"PerRegionEntry"},usage{0,"PerUsage"},
         production{0,"Production"},regular{0,"RegularOrnamentals"},item{0,"Item"},
         ornament{0,"Ornamental","102083"},weight{0,"RelativeProbabilityWithinSameSizeGroup","50"},
         prob{0,"Probability2x2In3x3","0.25"},middle{0,"AvenueOrnamentals1x1Middle"},
         turn{0,"Item"},tree{0,"Ornamental","102087"};
    auto saved=root.child;
    root.child=&per;
    per.child=&north;
    north.child=&entry;
    entry.child=&usage;
    usage.next=&prob;
    usage.child=&production;
    production.child=&regular;
    regular.child=&item;
    item.child=&ornament;
    ornament.next=&weight;
    regular.next=&middle;
    middle.child=&turn;
    turn.child=&tree;
    auto outstanding=issued-released;
    auto initial=issued;
    auto parse=[&](uint16_t ordinal,const OrnamentRow* from=nullptr) {
        return OrnamentRow::parse(base,steam,reader,names,ordinal,from);
    };
    auto check=[](const OrnamentRow& row,float value) {
        auto data=row.view().data();
        auto a=read<const Byte*>(data,0),b=read<const Byte*>(data,0x28);
        return a && b && read<const Byte*>(data,8)==a+8 && read<const Byte*>(data,0x30)==b+8 &&
            read<unsigned>(a,0)==102083 && read<float>(a,4)==50 &&
            read<unsigned>(b,0)==102087 && read<float>(data,0x124)==value;
    };
    {
        auto first=parse(8);
        VERIFY(first && check(*first,0.25f));
        // Compare with the original eight-name reader at Moderate.
        alignas(16) Byte control[8*0x130]{};
        auto code=base+(steam?0x39b0:0);
        using Decode=void(*)(Byte*,Byte*,const Byte*);
        using Action=void(*)(Byte*);
        for (size_t j=0;j<8;++j)
            for (size_t k=0;k<4;++k)
                reinterpret_cast<Action>(code+0x2181b60)(control+0x130*j+0x48*k);
        north.name="Moderate";
        reinterpret_cast<Decode>(code+0x2183200)(control,reader,nullptr);
        north.name="North";
        for (size_t j=0;j<8;++j) {
            auto row=control+0x130*j;
            for (auto off:{0,0x28}) {
                auto p=read<const Byte*>(row,off);
                if (j==1) {
                    VERIFY(p && read<const Byte*>(row,off+8)==p+8);
                    VERIFY(!memcmp(p,read<const Byte*>(first->view().data(),off),off?6:8));
                } else VERIFY(!p);
            }
            VERIFY(read<float>(row,0x124)==(j==1?0.25f:0.f));
            for (size_t k=4;k;--k)
                reinterpret_cast<Action>(code+0x2181bb0)(row+0x48*(k-1));
        }
        auto south=parse(9);
        VERIFY(south && !read<const Byte*>(south->view().data(),0));
        VERIFY(!parse(9,first.get()) && !parse(10) && !parse(1));
        names.rows[0].owner[0]='C';
        VERIFY(!parse(8,first.get()));
        names.rows[0]=rows[0];
        names.rows[0].name[0]='F';
        VERIFY(!parse(8,first.get()));
        names.rows[0]=rows[0];
        reader[0x91]=0;
        VERIFY(!parse(8,first.get()));
        reader[0x91]=1;
        usage.child=nullptr;
        prob.value="0.75";
        auto second=parse(8,first.get());
        VERIFY(second && check(*second,0.75f) && check(*first,0.25f));
        for (auto off:{0,0x28})
            VERIFY(read<const Byte*>(first->view().data(),off)!=read<const Byte*>(second->view().data(),off));
        first.reset();
        root.child=nullptr;
        auto third=parse(8,second.get());
        second.reset();
        VERIFY(third && check(*third,0.75f));
        Ornaments ornaments(base,steam);
        VERIFY(ornaments.build(group,source,id,third->view()));
        third.reset();
        auto child=group.get(source,id);
        VERIFY(child && read<float>(child,0x434)==0.75f);
        VERIFY(read<int>(child,0x498)==1 && read<float>(child,0x448)==1);
        VERIFY(read<unsigned>(child,0x44c)==102083 && !read<int>(child,0x580));
        VERIFY(read<void*>(reader,0x20)==&root && read<void*>(reader,0x10)==stack);
    }
    {
        OrnamentCatalog catalog(base,steam,names);
        Byte a{},b{},c{},unknown{};
        root.child=&per;
        usage.child=&production;
        prob.value="0.25";
        VERIFY(catalog.decode(&a,nullptr,reader));
        VERIFY(issued-released==outstanding && intact());
        auto first=catalog.get(&a,8);
        VERIFY(first && check(*first,0.25f) && catalog.get(&a,9));
        VERIFY(!catalog.get(&a,7) && !catalog.get(&a,10) && !catalog.get(&a,32));
        VERIFY(catalog.assign(&b,&a) && catalog.get(&b,8)==first);
        catalog.retire(&a);
        VERIFY(!catalog.get(&a,8) && catalog.get(&b,8)==first);
        prob.value="0.75";
        usage.child=nullptr;
        VERIFY(catalog.decode(&c,&b,reader));
        auto changed=catalog.get(&c,8);
        VERIFY(changed && changed!=first && check(*changed,0.75f) && check(*first,0.25f));
        VERIFY(issued-released==outstanding && intact());
        VERIFY(!catalog.assign(&b,nullptr) && !catalog.get(&b,8));
        VERIFY(catalog.assign(&b,&c));
        VERIFY(!catalog.assign(&b,&unknown) && !catalog.get(&b,8));
        VERIFY(!catalog.decode(&c,&unknown,reader) && !catalog.get(&c,8));
        VERIFY(check(*changed,0.75f) && check(*first,0.25f));
        root.child=nullptr;
        VERIFY(catalog.decode(&a,nullptr,reader) && catalog.assign(&a,&a));
        auto empty=catalog.get(&a,8);
        VERIFY(empty && !read<const Byte*>(empty->view().data(),0));
        reader[0x91]=0;
        VERIFY(!catalog.decode(&a,nullptr,reader) && !catalog.get(&a,8));
        reader[0x91]=1;
        Ornaments ornaments(base,steam);
        VERIFY(ornaments.build(group,source,id,changed->view()));
        VERIFY(read<unsigned>(group.get(source,id),0x44c)==102083);
    }
    {
        Byte target{},other{};
        OrnamentCatalog prior(base,steam,names),next(base,steam,names);
        usage.child=&production;
        prob.value="0.25";
        root.child=&per;
        VERIFY(prior.decode(&target,nullptr,reader));
        VERIFY(issued-released==outstanding);
        std::barrier gate(2);
        bool pinned=false;
        std::thread consumer([&]{
            auto held=prior.get(&target,8);
            gate.arrive_and_wait();
            gate.arrive_and_wait();
            pinned=held && check(*held,0.25f) && !prior.get(&target,8);
        });
        gate.arrive_and_wait();
        // Cancel a different pending decode inside the native default
        // callback, then reuse the same address for the next generation.
        closeDuringDefault=&prior;
        bool rejected=!prior.decode(&other,nullptr,reader);
        prob.value="0.75";
        bool rebuilt=next.decode(&target,nullptr,reader);
        gate.arrive_and_wait();
        consumer.join();
        VERIFY(pinned && rejected && rebuilt && !closeDuringDefault);
        VERIFY(!prior.get(&other,8) && !prior.assign(&target,&other));
        VERIFY(!prior.decode(&target,nullptr,reader));
        auto active=next.get(&target,8);
        VERIFY(active && check(*active,0.75f));
        next.close();
        VERIFY(!next.get(&target,8) && check(*active,0.75f));
    }
    root.child=saved;
    VERIFY(issued>initial && issued-released==outstanding && intact());
    printf("Ornaments XML %zu native allocations balanced, Moderate and North verified\n",issued-initial);
    return 0;
}
