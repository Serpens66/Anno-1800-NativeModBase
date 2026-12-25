#include "../region_xml.h"
#include "region_index.inl"
#include <intrin.h>
#include <barrier>

// Isolated PE images only. Supply storage and default objects in place
// of the asset manager and the uninitialized locale and heap.
namespace region_xml_test {
using namespace nmb::region;
using namespace nmb::region::xml;
using Byte=unsigned char;
alignas(16) Byte defaults[0x2000]{};
const void* getDefaults(void*) { return defaults; }
void reset(void*) {}
unsigned allocated{},released{};
void* allocate(size_t n) { ++allocated; return std::malloc(n); }
void release(void* p) { if(p) ++released; std::free(p); }
RegionTable names;
RegionTable::Conversion game{};
Reader original[3]{},properties[4]{};
using Row=void(*)(void*,void*);
using Product=void(*)(void*,void*,const void*);
Row rows[3]{};
Product production{};
using Text=Byte(*)(void*,const char*,void*);
Text textOriginal{};
const Layout* layout{};
Byte* image{};
uint16_t convert(const void* token,uint16_t fallback) {
    return Capture::parse(game,_ReturnAddress(),token,fallback);
}
Byte text(void* reader,const char* key,void* out) {
    auto result=textOriginal(reader,key,out);
    if (result) Capture::regionText(game,_ReturnAddress(),out);
    return result;
}
template<unsigned I> Byte choice(void* property,void* reader) {
    return Capture::choice(names,image,layout->choices[I],property,[&]{return properties[I](property,reader);});
}
template<unsigned I> void row(void* property,void* reader) {
    Capture::choice(names,image,layout->choices[I+4],property,[&]{rows[I](property,reader);return Byte{1};});
}
void product(void* property,void* reader,const void* parent) {
    Capture::choice(names,image,layout->choices[7],property,[&]{production(property,reader,parent);return Byte{1};});
}
template<unsigned I> Byte read(void* property,void* reader) {
    return Capture::read(names,image,layout->fields[I],original[I],property,reader);
}

// Force overlapping scopes without touching private-image allocator state.
struct Probe {
    unsigned index;
    const char* text;
    std::barrier<>* sync{};
    Probe* nested{};
    uint32_t mask{1};
    Byte result{1};
};
Byte simulate(void* property,void*) {
    auto& test=*static_cast<Probe*>(property);
    RegionTable::Conversion stub{};
    stub.parse=[](const void*,uint16_t fallback){return fallback;};
    stub.compare=[](const void* a,const char* b){SetLastError(125);return strcmp(static_cast<const char*>(a),b);};
    if (test.sync) test.sync->arrive_and_wait();
    auto here=image+layout->fields[test.index].afterParse;
    Capture::parse(stub,here+1,"Extra04",65535);
    Capture::parse(stub,here,"Extra05",12);
    if (test.nested) {
        Field inner=layout->fields[test.nested->index];
        inner.mask=offsetof(Probe,mask);
        Capture::read(names,image,inner,simulate,test.nested,nullptr);
    }
    SetLastError(42);
    Capture::parse(stub,here,test.text,65535);
    if (GetLastError()!=42) test.mask=0;
    if (test.sync) test.sync->arrive_and_wait();
    return test.result;
}
int isolation() {
    Probe inner{1,"Extra00"},outer{0,"Extra01",nullptr,&inner};
    Field field=layout->fields[0];
    field.mask=offsetof(Probe,mask);
    VERIFY(Capture::read(names,image,field,simulate,&outer,nullptr));
    VERIFY(inner.mask==257 && outer.mask==513);
    Probe rejected{0,"Extra02"};
    rejected.result=0;
    VERIFY(!Capture::read(names,image,field,simulate,&rejected,nullptr) && rejected.mask==1);
    std::barrier sync(2);
    Probe left{0,"Extra02",&sync},right{0,"Extra03",&sync};
    auto invoke=[&](Probe* p){Capture::read(names,image,field,simulate,p,nullptr);};
    std::thread worker(invoke,&left);
    invoke(&right);
    worker.join();
    VERIFY(left.mask==1025 && right.mask==2049);
    return 0;
}

int run(const nmb_test::OfflineImage& file,bool isSteam) {
    layout=isSteam?&steam:&ubisoft;
    image=file.base;
    game.compare=reinterpret_cast<decltype(game.compare)>(image+layout->compare);
    VERIFY(MH_Initialize()==MH_OK);
    auto hook=[&](size_t rva,auto target,void** trampoline=nullptr) {
        return file.Contains(rva,16) && MH_CreateHook(image+rva,
            reinterpret_cast<void*>(target),trampoline)==MH_OK;
    };
    VERIFY(hook(0x51370,pool_test::fold));
    VERIFY(hook(isSteam?0xea2a0:0xe9320,region_index_test::session));
    VERIFY(hook(isSteam?0x894470:0x890b20,region_index_test::guid));
    VERIFY(hook(isSteam?0x231c50:0x22e860,region_index_test::afterHit));
    VERIFY(hook(isSteam?0x43d5968:0x43d2088,allocate));
    VERIFY(hook(isSteam?0x43d5960:0x43d2080,release));
    for(auto offset:{0x2062910,0x2078fe0,0x22e2790,0x2364490,0x22aa9b0,0x232c790})
        VERIFY(hook(offset+(isSteam?0x39b0:0),getDefaults));
    VERIFY(hook(layout->text,text,reinterpret_cast<void**>(&textOriginal)));
    const Reader propertyHooks[]{choice<0>,choice<1>,choice<2>,choice<3>};
    const Row rowHooks[]{row<0>,row<1>,row<2>};
    for(unsigned i=0;i<4;++i)
        VERIFY(hook(layout->choices[i].reader,propertyHooks[i],reinterpret_cast<void**>(&properties[i])));
    for(unsigned i=0;i<3;++i)
        VERIFY(hook(layout->choices[i+4].reader,rowHooks[i],reinterpret_cast<void**>(&rows[i])));
    VERIFY(hook(layout->choices[7].reader,product,reinterpret_cast<void**>(&production)));
    VERIFY(hook(layout->parse,convert,reinterpret_cast<void**>(&game.parse)));
    const Reader hooks[]{read<0>,read<1>,read<2>};
    for(unsigned i=0;i<3;++i)
        VERIFY(hook(layout->fields[i].reader,hooks[i],reinterpret_cast<void**>(&original[i])));
    VERIFY(MH_EnableHook(MH_ALL_HOOKS)==MH_OK);
    for(unsigned i=0;i<24;++i) {
        NmbRegionAddition row{"test","",uint16_t(12+i),uint16_t(8+i)};
        sprintf_s(row.name,"Extra%02u",i);
        if (i==23) memset(row.name,'Z',63);
        VERIFY(names.append(&row,1));
    }
    const char* keys[]{"AutoSpawn_Regions","AssociatedRegions","ActiveInRegion","RegionID","TemplateRegion",
        "SetRegion","Regional","Region","Region","Region","RegionType"};
    const size_t offsets[]{0x30,0x70,0x178,0x18,0x42,0x1a,0x28,8,4,4,0};
    struct Node {
        uintptr_t unused{};
        const char* name;
        const char* value{};
        int32_t mode{-1};
        int32_t pad{};
        Node* child{};
        Node* next{};
    };
    const Reader raw[]{original[0],original[1],original[2],properties[0],properties[1],properties[2],properties[3]};
    for(unsigned i=0;i<11;++i) {
        Node root{0,"Extra"},item{0,keys[i]};
        root.child=&item;
        const auto site=i<3?layout->fields[i].reader:layout->choices[i-3].reader;
        auto reader=reinterpret_cast<Reader>(image+site);
        std::array<Byte,0x2000> control{};
        auto test=[&](const char* text,uint32_t expected,bool extended=true) {
            alignas(16) Byte property[0x2000]{},input[0x140]{};
            void* stack[8]{};
            using pool_test::put;
            static void* vtable[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(reset)};
            if(i<7) put(property,0,vtable);
            if (i<3) put(property,offsets[i],uint32_t{0x80000042});
            else put(property,offsets[i],uint16_t{5});
            put(input,8,stack);
            put(input,0x10,stack);
            put(input,0x18,stack+8);
            put(input,0x20,&root);
            put(input,0x138,&root);
            input[0x91]=1;
            item.name=text?keys[i]:"Absent";
            item.value=text?text:"";
            Byte ok=1;
            if (i<7) ok=(extended?reader:raw[i])(property,input);
            else if (i<10) (extended?reinterpret_cast<Row>(image+site):rows[i-7])(property,input);
            else (extended?reinterpret_cast<Product>(image+site):production)(property,input,nullptr);
            uint32_t actual{};
            memcpy(&actual,property+offsets[i],i<3?sizeof actual:sizeof(uint16_t));
            void *top{},*cursor{};
            memcpy(&cursor,input+0x20,8);
            memcpy(&top,input+0x10,8);
            if (actual!=expected) printf("field %u value %s got %x expected %x\n",i,item.value,actual,expected);
            // Compare all other bytes against the original reader on
            // the same input. No nested vectors are supplied in this case.
            memset(property+offsets[i],0,i<3?4:2);
            if (!extended) memcpy(control.data(),property,sizeof property);
            else if (text && !strcmp(text,"Extra00") && memcmp(control.data(),property,sizeof property)) return false;
            return ok && actual==expected && cursor==&root && top==stack && allocated==released;
        };
        if (i>=3) {
            VERIFY(test(nullptr,5));
            VERIFY(test("",5));
            VERIFY(test("Unknown",5));
            VERIFY(test("[NONE]",65535));
            VERIFY(test("Extra00",5,false));
            VERIFY(test("eXtra00",8));
            for(unsigned j=0;j<32;++j)
                VERIFY(test(j<8?RegionTable::fixed[j]:names.rows[j-8].name,j));
            continue;
        }
        VERIFY(test(nullptr,0x80000042));
        VERIFY(test("",0));
        VERIFY(test("Extra00",0,false));
        VERIFY(test("Extra00",256));
        VERIFY(test("Meta;Mod3;Extra00",129,false));
        VERIFY(test("Meta;Mod3;Extra00",385));
        VERIFY(test("Extra00;extra00;[NONE];Unknown;Moderate",258));
        std::string all;
        for(unsigned j=0;j<32;++j) {
            const auto key=j<8?RegionTable::fixed[j]:names.rows[j-8].name;
            VERIFY(test(key,uint32_t{1}<<j));
            if(j) all+=';';
            all+=key;
        }
        VERIFY(test(all.c_str(),UINT32_MAX));
    }
    VERIFY(allocated && allocated==released);
    VERIFY(isolation()==0);
    const auto before=allocated;
    VERIFY(region_index_test::run(file,isSteam)==0);
    VERIFY(allocated>before && allocated==released);
    VERIFY(MH_DisableHook(MH_ALL_HOOKS)==MH_OK && MH_Uninitialize()==MH_OK);
    printf("Region XML readers passed, %u balanced allocations\n",allocated);
    return 0;
}
}
