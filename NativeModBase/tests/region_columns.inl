namespace column_test {
using namespace nmb::region::replacements;
uint32_t scalar{};
const uint32_t* getScalar() { return &scalar; }

template<class Node> int exercise(Byte* base,bool steam,Byte* reader,Node& root) {
    RegionTable names;
    NmbRegionAddition rows[]{{"A","North",12,8},{"B","South",13,9}};
    VERIFY(names.append(rows,2));
    using Read=void(*)(Original*,Byte*,const Original*);
    auto read=reinterpret_cast<Read>(base+(steam?0x2259540:0x2255b90));
    XmlColumns columns{reinterpret_cast<decltype(XmlColumns::enter)>(base+0x8c250),
                       reinterpret_cast<decltype(XmlColumns::number)>(base+0x90840)};
    Node group{0,"GUIDGroup"},native{0,"Moderate"},extra{0,"North"},
         field{0,"AssetGUID","700"},duplicate{0,"AssetGUID","800"},
         second{0,"North"},tail{0,"South"},zero{0,"AssetGUID","0"};
    auto saved=root.child;
    root.child=&group;
    group.child=&native;
    native.next=&extra;
    native.child=extra.child=&field;
    field.next=&duplicate;
    extra.next=&second;
    second.child=&zero;
    second.next=&tail;
    tail.child=&zero;
    void* initial{};
    memcpy(&initial,reader+0x10,8);
    auto balanced=[&] {
        void *cursor{},*top{};
        memcpy(&cursor,reader+0x20,8);
        memcpy(&top,reader+0x10,8);
        return cursor==&root && top==initial;
    };
    scalar=555;
    Original defaultRow;
    defaultRow.fill(scalar);
    read(&defaultRow,reader,nullptr);
    auto parent=columns.read(names,reader,defaultRow,nullptr,nullptr,scalar);
    VERIFY(balanced() && parent && defaultRow[0]==555 && defaultRow[1]==700 &&
           (*parent)[8]==700 && (*parent)[9]==0 && !(*parent)[10]);
    Original twins[]{defaultRow,defaultRow};
    Expanded variants[]{*parent,*parent};
    variants[0][8]=900;
    variants[1][8]=901;
    Inheritance from{defaultRow,*parent,twins,variants};
    scalar=333;
    Original child{};
    auto check=[&](uint32_t north,uint32_t south) {
        child=defaultRow;
        read(&child,reader,&defaultRow);
        auto result=columns.read(names,reader,child,&defaultRow,&from,scalar);
        if (!result || !balanced() || child[0]!=555 || child[1]!=north ||
            (*result)[8]!=north || (*result)[9]!=south) return false;
        auto map=Groups::make({&child,1},{&*result,1},1023);
        return map && map->select(555,8)==north && map->select(555,9)==south;
    };
    field.value="0";
    zero.value="777";
    VERIFY(check(0,777));
    field.value=nullptr;
    VERIFY(check(700,777));
    native.child=extra.child=nullptr;
    VERIFY(check(700,777));
    native.child=extra.child=&field;
    field.value="112";
    native.name="Moderate ";
    extra.name="North ";
    native.child=&zero;
    VERIFY(check(777,777)); // Exact duplicate wins over trailing space.
    native.child=&field;
    native.name="moderate";
    extra.name="north";
    second.name="Other";
    VERIFY(check(700,777));
    native.name="Moderate ";
    extra.name="North ";
    VERIFY(check(112,777));
    root.child=nullptr;
    VERIFY(check(700,0));
    VERIFY(!columns.read(names,reader,child,nullptr,&from,scalar));
    for (size_t j=0;j<2;++j) {
        auto result=columns.read(names,reader,child,twins+j,&from,scalar);
        VERIFY(result && (*result)[8]==900+j);
    }
    const Original unrelated=defaultRow;
    VERIFY(!columns.read(names,reader,child,&unrelated,&from,scalar));
    auto shortSet=from;
    shortSet.expanded=shortSet.expanded.first(1);
    VERIFY(!columns.read(names,reader,child,twins,&shortSet,scalar));
    auto mismatch=*parent;
    Inheritance wrong{defaultRow,mismatch,twins,variants};
    mismatch[2]++;
    VERIFY(!columns.read(names,reader,child,&defaultRow,&wrong,scalar));
    mismatch=*parent;
    mismatch[31]=1;
    VERIFY(!columns.read(names,reader,child,&defaultRow,&wrong,scalar));
    reader[0x91]=0;
    VERIFY(!columns.read(names,reader,child,&defaultRow,&from,scalar));
    reader[0x91]=1;
    Original unseeded{};
    read(&unseeded,reader,nullptr);
    VERIFY(unseeded[0]==0 && !columns.read(names,reader,unseeded,nullptr,nullptr,scalar));
    unseeded.fill(scalar);
    read(&unseeded,reader,nullptr);
    auto refresh=columns.read(names,reader,unseeded,nullptr,nullptr,scalar);
    VERIFY(refresh && (*refresh)[8]==scalar && (*refresh)[9]==scalar);
    VERIFY(!XmlColumns::leave(reader) && balanced());
    for (uint16_t i=2;i<24;++i) {
        NmbRegionAddition more{"A","New",uint16_t(12+i),uint16_t(8+i)};
        more.name[3]=char('A'+i);
        VERIFY(names.append(&more,1));
    }
    root.child=&group;
    tail.name=names.rows[23].name;
    auto* stack=static_cast<void**>(initial);
    stack[0]=&tail;
    put(reader,0x10,stack+1);
    read(&unseeded,reader,nullptr);
    auto last=columns.read(names,reader,unseeded,nullptr,nullptr,scalar);
    VERIFY(last && (*last)[31]==777 && (*last)[30]==scalar && stack[0]==&tail);
    void *top{},*cursor{};
    memcpy(&top,reader+0x10,8);
    memcpy(&cursor,reader+0x20,8);
    VERIFY(top==stack+1 && cursor==&root);
    put(reader,0x10,stack);
    root.child=saved;
    VERIFY(balanced());
    return 0;
}
}
