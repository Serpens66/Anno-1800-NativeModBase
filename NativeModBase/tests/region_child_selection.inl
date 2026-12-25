template<class Select>
int selectionCases(Byte* ref,Byte* extra,uint16_t low,uint16_t ordinal,Select select,
                   Reset entry,const children::BuildingSelection& selection) {
    using namespace nmb::region::children;
    // The test borrows a complete, private one-bucket source. Restore the
    // constructor-owned map before reset so the game never frees our rows.
    Byte saved[2][64]{};
    Byte head[48]{},node[48]{},source[0x1e8]{};
    Byte* pair[]{node,node};
    put(head,0,node);
    put(head,8,node);
    put(node,0,head);
    put(node,8,head);
    put(node,0x18,source);
    put(node,0x20,source+sizeof source);
    put(node,0x28,source+sizeof source);
    put(source,0x1c8,401u);
    put(source,0x1cc,402u);
    put(source,0x1dc,2);
    size_t index=0;
    for (auto child:{ref,extra}) {
        auto map=child+0x3c8;
        memcpy(saved[index++],map,64);
        put(map,8,head);
        put(map,16,uint64_t{1});
        put(map,24,pair);
        put(map,32,pair+2);
        put(map,40,pair+2);
        put(map,48,uint64_t{});
        put(map,56,uint64_t{1});
    }
    struct Sample {uint32_t unused; float factor; uint32_t key;};
    constexpr unsigned seed=0x5a5a1234;
    struct Trial {int count; float first; uint32_t key,expected;};
    const Trial cases[]{
        {0,0,6,seed},{1,0,6,seed},{1,0.0000009f,6,seed},
        {1,-0.000001f,6,99},{1,0.000001f,9,100},{1,NAN,4,99},
        {1,1,0,100},{2,1,88,0},{2,0,88,100},{8,1,8,30},{9,0,7,100},
        {9,1,6,99},{0,0,6,seed}
    };
    for (auto t:cases) {
        Sample items[9]{};
        items[0]={0,t.first,t.key};
        if (t.count>1) items[t.count-1]={0,2,9};
        put(source,0x1a8,t.count);
        if (t.count>8) put(source,0x148,items);
        else memcpy(source+0x148,items,8*sizeof(Sample));
        for (auto child:{ref,extra}) put(child,8,seed);
        select(low);
        entry(ref);
        select(ordinal);
        VERIFY(selection.refresh(extra) && intact());
        for (auto child:{ref,extra}) {
            VERIFY(read<uint32_t>(child,8)==t.expected);
            auto count=read<uint64_t>(child,0x2e8);
            VERIFY(count==(t.count==0?0u:(t.count>2?3u:(t.count==2?2u:1u))));
            auto end=read<Byte*>(child,0x2e0);
            auto current=read<Byte*>(end,0);
            for (size_t i=0;i<count;++i) {
                VERIFY(current && current!=end);
                auto key=read<uint32_t>(current,16);
                int hits=0;
                for (int k=0;k<t.count;++k) if (items[k].key==key) ++hits;
                VERIFY(hits>0 && read<int>(current,0x2c)==hits*2);
                auto values=hits>2?read<Byte*>(current,0x18):current+0x18;
                for (int k=0;k<2*hits;++k) VERIFY(read<unsigned>(values,k*4)==401u+k%2);
                current=read<Byte*>(current,0);
            }
            VERIFY(current==end);
        }
    }
    memcpy(ref+0x3c8,saved[0],64);
    memcpy(extra+0x3c8,saved[1],64);
    return 0;
}
