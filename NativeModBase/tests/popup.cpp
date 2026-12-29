#include "offline_image.h"
#include "../profiles.h"
#include <MinHook.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>

// Only the private image edit sees this failure, after the real cache flush.
static bool failNextFlush{};
static BOOL fixtureFlush(HANDLE process,LPCVOID address,SIZE_T length) {
    if (!FlushInstructionCache(process,address,length)) return FALSE;
    if (!failNextFlush) return TRUE;
    failNextFlush=false;
    return FALSE;
}
#define FlushInstructionCache fixtureFlush
#include "../popup_table.h"
#undef FlushInstructionCache

namespace {
namespace pop = nmb::popups;
using B = unsigned char;
using Sites = std::span<const pop::Site>;
constexpr unsigned vanilla=67, extra=60, total=vanilla+extra;
constexpr unsigned row=0x28, growth=row*extra, stockSize=0xff8, errorStart=0xa88;
static_assert(0x10+vanilla*row==errorStart && errorStart+26*0x30+9*0x10==stockSize);

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"popup.cpp:%d failed: %s\n",__LINE__,#expr); return false; } } while(false)

template<class T> T get(const B* p) {
    T result;
    std::memcpy(&result,p,sizeof result);
    return result;
}
template<class T> void put(B* p,T value) {
    std::memcpy(p,&value,sizeof value);
}
bool protection(const void* ptr,DWORD expected) {
    MEMORY_BASIC_INFORMATION info{};
    return VirtualQuery(ptr,&info,sizeof info) && info.Protect==expected;
}
bool flip(B* p) {
    DWORD old{},unused{};
    CHECK(VirtualProtect(p,1,PAGE_READWRITE,&old));
    *p^=1;
    CHECK(VirtualProtect(p,1,old,&unused));
    return !!FlushInstructionCache(GetCurrentProcess(),p,1);
}
bool pristine(B* image,Sites sites) {
    for (const auto& s:sites) {
        CHECK(!std::memcmp(image+s.rva,s.bytes,s.length));
        CHECK(protection(image+s.rva,PAGE_EXECUTE_READ));
    }
    return true;
}

struct Catalog {
    const B* text{};
    const B* ids{};
    const char* name(unsigned i) const { return get<const char*>(text+sizeof(void*)*i); }
    uint16_t id(unsigned i) const { return get<uint16_t>(ids+2*i); }
};

// Decode the published operands independently of Plan::matches().
bool published(B* image,Sites sites,Catalog stock,Catalog& out) {
    using pop::Change;
    unsigned kinds[5]{};
    for (const auto& s:sites) {
        const auto* code=image+s.rva;
        const auto* operand=image+s.operand;
        CHECK(protection(code,PAGE_EXECUTE_READ));
        const auto offset=s.operand-s.rva;
        const auto end=offset+(s.kind==Change::Count?1u:4u);
        CHECK(end<=s.length);
        CHECK(!std::memcmp(code,s.bytes,offset) && !std::memcmp(code+end,s.bytes+end,s.length-end));
        ++kinds[static_cast<unsigned>(s.kind)];
        if (s.kind==Change::Count) {
            CHECK(*operand==s.bytes[offset]+extra);
        } else if (s.kind==Change::Size) {
            CHECK(get<unsigned>(operand)==get<unsigned>(s.bytes+offset)+growth);
        } else {
            const auto displacement=get<int32_t>(operand);
            const auto origin=reinterpret_cast<intptr_t>(s.kind==Change::Indexed?image:code+s.length);
            const auto* target=reinterpret_cast<const B*>(origin+displacement);
            auto& current=s.kind==Change::Ids?out.ids:out.text;
            CHECK((!current || current==target) && protection(target,PAGE_READONLY));
            current=target;
        }
    }
    for (auto count:kinds) CHECK(count);
    for (unsigned i=0;i<vanilla;++i) {
        CHECK(!std::strcmp(stock.name(i),pop::names[i]) && stock.id(i)==pop::ids[i]);
        CHECK(!std::strcmp(stock.name(i),out.name(i)) && stock.id(i)==out.id(i));
    }
    for (unsigned i=0;i<extra;++i) {
        char expected[16]{};
        sprintf_s(expected,"Mod%u",i+1);
        CHECK(out.id(vanilla+i)==95+i && !std::strcmp(out.name(vanilla+i),expected));
    }
    return true;
}

using Object=std::array<B,stockSize+growth+64>;
using Construct=void*(*)(void*,void*);
bool construct(Construct ctor,Object& storage,unsigned count,void* owner) {
    storage.fill(0xa5);
    auto* p=storage.data()+32;
    CHECK(ctor(p,owner)==p && get<void*>(p+8)==owner);
    for (auto i=0u;i<count;++i) {
        const auto* slot=p+0x10+i*row;
        for (auto j=0u;j<0x25;++j) CHECK(!slot[j]);
    }
    const auto* errors=p+0x10+count*row;
    const auto* categories=errors+26*0x30;
    for (auto i=0u;i<26;++i) {
        const auto* entry=errors+i*0x30;
        CHECK(!get<uint16_t>(entry) && !get<uint64_t>(entry+4));
        for (unsigned j=0x10;j<=0x2a;++j) CHECK(!entry[j]);
    }
    for (auto i=0u;i<9;++i) CHECK(!get<uint64_t>(categories+i*0x10) && !categories[i*0x10+8]);
    for (unsigned i=0;i<32;++i) CHECK(storage[i]==0xa5);
    for (const auto* q=categories+9*0x10;q<storage.data()+storage.size();++q) CHECK(*q==0xa5);
    return true;
}

// Keep the actual lookup loop, formatter, archive ID mapper and dictionary reader.
// The private image has no initialized locale or FileDB writer backend.
struct Text { char bytes[16]; uint64_t size,capacity; };
struct Captured { unsigned calls{}; uint16_t id{}; bool valid{}; };
Captured saved;
void capture(void*,const char* key,uint32_t width,const uint16_t* value) {
    ++saved.calls;
    saved.valid=width==2 && !std::strcmp(key,"id");
    if (saved.valid) saved.id=*value;
}
// The destructor walks categories, error dialogs and generic dialogs in reverse.
// Empty vectors have unique backing addresses. Record deallocation without
// passing fixture-owned storage to the game's allocator.
constexpr unsigned resources=total+26+9;
const void* freed[resources]{};
unsigned releases{};
void release(void* ptr) {
    if (releases<resources) freed[releases]=ptr;
    ++releases;
}
bool destroy(B* base,bool steam,Object& storage) {
    alignas(16) B tag[resources][16]{};
    auto* p=storage.data()+32;
    for (unsigned i=0;i<resources;++i) {
        if (i>=total+26) {
            put(p+0xf68+growth+(i-total-26)*0x10,tag[i]);
            continue;
        }
        auto* v=i<total?p+0x10+i*row+8:p+errorStart+growth+(i-total)*0x30+0x10;
        put(v,tag[i]);
        put(v+8,tag[i]);
        put(v+16,tag[i]);
    }
    const auto dispose=reinterpret_cast<void(*)(void*)>(base+(steam?0x22572a0:0x22538f0));
    dispose(p);
    CHECK(releases==resources);
    for (unsigned i=0;i<resources;++i) CHECK(freed[i]==tag[resources-i-1]);
    return true;
}

// Run the two original row builders. Only the single-asset lookup is a
// fixture. The callback vector is empty and aliases the destination vector.
struct AssetStub {
    void** methods;
    B* property;
    unsigned requests{};
};
void* lookup(AssetStub* self,unsigned guid) {
    ++self->requests;
    return guid==500115?self:nullptr;
}
B* property(AssetStub* self) { return self->property; }
bool buildRows(B* base,bool steam,Object& storage) {
    using Generic=bool(*)(void*,B*,uint16_t,B*);
    using Error=bool(*)(void*,B*,uint16_t,unsigned,B*);
    const auto generic=reinterpret_cast<Generic>(base+(steam?0x35a050:0x356d60));
    const auto error=reinterpret_cast<Error>(base+(steam?0x35a410:0x357120));
    auto* entry=base+(steam?0x62da330:0x62d5060);
    CHECK(!get<void*>(entry));
    void* methods[]{nullptr,nullptr,nullptr,reinterpret_cast<void*>(lookup)};
    AssetStub asset{methods,storage.data()+32};
    DWORD old{},unused{};
    CHECK(VirtualProtect(entry,sizeof(void*),PAGE_READWRITE,&old));
    put(entry,&asset);
    CHECK(VirtualProtect(entry,sizeof(void*),old,&unused));
    auto* const errors=asset.property+errorStart+growth;
    auto* const categories=asset.property+0xf68+growth;
    for (unsigned i=0;i<9;++i) categories[i*16+8]=B(i%2);
    for (unsigned i=0;i<26;++i) {
        auto* e=errors+i*0x30;
        put(e,uint16_t(i%9));
        put(e+4,2000u+i);
        put(e+8,3000u+i);
    }
    for (uint16_t i=0;i<total;++i) {
        auto* e=asset.property+0x10+i*row;
        put(e,4000u+i);
        put(e+4,5000u+i);
        e[0x20]=B(i%2);
        e[0x22]=B(1-i%2);
        e[0x23]=B(i%2);
        e[0x24]=1;
        alignas(16) B result[0x88]{};
        CHECK(generic(nullptr,result,i,result+0x10));
        CHECK(get<unsigned>(result+8)==4000u+i && get<unsigned>(result+12)==5000u+i);
        CHECK(get<uint16_t>(result+0x28)==i && result[0x48]==e[0x20] && result[0x49]==e[0x22]);
        CHECK(result[0x4b]==e[0x23] && result[0x4c]==1);
    }
    for (uint16_t i=0;i<26;++i) {
        alignas(16) B result[0x88]{};
        CHECK(error(nullptr,result,i,8000u+i,result+0x10));
        CHECK(get<unsigned>(result+8)==2000u+i && get<unsigned>(result+12)==3000u+i);
        CHECK(result[0x50]==(i%9)%2 && result[0x80]==1);
        CHECK(get<unsigned>(result+0x78)==8000u+i && get<uint16_t>(result+0x7c)==i);
    }
    alignas(16) B result[0x88]{};
    CHECK(!generic(nullptr,result,total,result+0x10) && !generic(nullptr,result,0xffff,result+0x10));
    CHECK(!error(nullptr,result,26,0,result+0x10) && !error(nullptr,result,0xffff,0,result+0x10));
    CHECK(asset.requests==total+26);
    CHECK(VirtualProtect(entry,sizeof(void*),PAGE_READWRITE,&old));
    put(entry,uintptr_t{});
    CHECK(VirtualProtect(entry,sizeof(void*),old,&unused));
    return true;
}

bool substitutes(B* base,bool steam) {
    const auto hook=[&](unsigned rva,auto fn) {
        return MH_CreateHook(base+rva,reinterpret_cast<void*>(fn),nullptr)==MH_OK;
    };
    CHECK(hook(steam?0x2021390:0x201d9e0,property));
    CHECK(hook(0x51370,+[](B c)->B { return c>='A' && c<='Z'?B(c+32):c; }));
    CHECK(hook(steam?0x43d8d00:0x43d5420,+[](const void* a,const void* b,size_t n) {return std::memcmp(a,b,n);}));
    CHECK(hook(0x98e50,capture));
    CHECK(hook(steam?0x43d5960:0x43d2080,release));
    return MH_EnableHook(MH_ALL_HOOKS)==MH_OK;
}

// One-bucket dictionary and one attribute record. The original lookup
// advances a cursor in the two-word frame. No external pointers escape.
struct Reader {
    alignas(16) B db[0xa0]{},dict[0x90]{},bucket[16]{},node[0x38]{};
    alignas(16) B frame[16]{},group[0x30]{},link[0x18]{},field[16]{};
    Reader() {
        db[0x40]=1;
        put(db+0x50,dict);
        put(db+0x90,frame+sizeof frame);
        put(dict+0x10,dict);
        put(dict+0x20,bucket);
        put(bucket,node);
        put(bucket+8,node);
        put(node+0x10,Text{"id",2,15});
        put(node+0x30,uint16_t{0x8001});
        put(frame,group);
        put(group+0x18,link);
        put(group+0x28,1u);
        put(link+0x10,field);
        put(field+4,uint16_t{0x8001});
    }
};

bool codecs(B* base,bool steam,Catalog catalog) {
    using Format=Text*(*)(Text*,uint16_t);
    using Find=uint16_t(*)(const Text*,uint16_t);
    using Id=void(*)(void*,void*,uint16_t*,uint16_t);
    const auto format=reinterpret_cast<Format>(base+(steam?0x2146ca0:0x21432f0));
    const auto find=reinterpret_cast<Find>(base+(steam?0x2146bf0:0x2143240));
    const auto id=reinterpret_cast<Id>(base+(steam?0x1bd3510:0x1bcfb50));
    const auto shortName=[&](uint16_t ordinal,const char* expected) {
        // Only exercise the inline string path, with no imported allocator.
        Text output{};
        return format(&output,ordinal)==&output && output.capacity==15 &&
               output.size==std::strlen(expected) && !std::memcmp(output.bytes,expected,output.size+1);
    };
    CHECK(shortName(total,"count") && shortName(0xffff,"invalid"));

    Text none{"[NONE]",6,15},missing{"Mod61",5,15},mixed{"mOd60",5,15};
    CHECK(find(&none,5)==0xffff && find(&missing,8)==8 && find(&mixed,2)==126);
    const auto read=[&](uint16_t value,uint16_t fallback,unsigned width=2) {
        Reader r;
        put(r.field,width);
        put(r.field+8,value);
        uint16_t result=0xbeef;
        id(nullptr,r.db,&result,fallback);
        return result;
    };
    const auto write=[&](uint16_t ordinal,uint16_t fallback) {
        alignas(16) B db[0xa0]{};
        saved={};
        id(nullptr,db,&ordinal,fallback);
        return saved;
    };
    for (uint16_t i=0;i<total;++i) {
        if (std::strlen(catalog.name(i))<16) {
            CHECK(shortName(i,catalog.name(i)));
            Text name{};
            strcpy_s(name.bytes,catalog.name(i));
            name.size=std::strlen(name.bytes);
            name.capacity=15;
            CHECK(find(&name,0xffff)==i);
        }
        const auto result=write(i,0xffff);
        CHECK(result.calls==1 && result.valid && result.id==catalog.id(i));
        CHECK(read(result.id,0xffff)==i);
        CHECK(write(i,i).calls==0);
    }
    CHECK(write(total,0).calls==0 && write(0xffff,0).calls==0);
    CHECK(read(155,57)==57 && read(0xffff,0)==0 && read(95,0xffff,4)==0xffff);
    return true;
}
bool conflicts(B* base,bool steam) {
    const auto& guards=steam?pop::guardsS:pop::guardsU;
    nmb::HookRegistry empty,claimed;
    CHECK(pop::claim(base,steam,empty,&claimed));
    CHECK(claimed.reservations().size()==guards.size()+2);
    CHECK(!pop::claim(base,steam,claimed,nullptr));
    CHECK(!pop::claim(base,steam,empty,&claimed));
    nmb::HookRegistry region,regionClaims;
    void* reader{};
    nmb::HookSpec associated{"enum.region.associated",base+(steam?0x207af50:0x20775a0),base,&reader,5,0x1a3d};
    CHECK(region.require(associated) && regionClaims.require(associated));
    CHECK(!pop::claim(base,steam,region,nullptr));
    CHECK(pop::claim(base,steam,region,&regionClaims,&associated));
    CHECK(pop::claim(base,steam,region,nullptr,&associated));
    associated.detour=base+1;
    CHECK(!pop::claim(base,steam,region,nullptr,&associated));
    const auto collision=[&](B* byte) {
        nmb::HookRegistry reserved,hook;
        reserved.reserve(byte,0,1);
        CHECK(!pop::claim(base,steam,reserved,nullptr));
        CHECK(!pop::claim(base,steam,empty,&reserved));
        void* previous{};
        CHECK(hook.require({"competitor",byte,base,&previous,0,1}));
        CHECK(!pop::claim(base,steam,hook,nullptr));
        CHECK(!pop::claim(base,steam,empty,&hook));
        return true;
    };
    for (const auto& g:guards) CHECK(collision(base+g.end-1));
    CHECK(collision(base+(steam?0x52d1b50:0x52ce1e0)+sizeof pop::names-1));
    CHECK(collision(base+(steam?0x51dbae0:0x51d8910)+sizeof pop::ids-1));

    // During reload the registry alone can be null. Either publication
    // invalidates both initial preparation and an already prepared edit.
    for (auto* marker:{base+(steam?0x62da320:0x62d5050),base+(steam?0x62da330:0x62d5060)}) {
        pop::Plan late{base,steam};
        CHECK(late.build() && late.ready());
        CHECK(flip(marker) && !pop::prepare(nullptr,steam,base) && !late.ready());
        CHECK(NmbStartupEdit(late.apply,&late)!=MH_OK && !late.written_);
        CHECK(flip(marker) && late.ready());
    }
    return true;
}


bool run(nmb_test::OfflineImage& file,const wchar_t* path,bool steam) {
    CHECK(file.Load(path,nmb::Profiles[steam].hash,true));
    auto* const base=file.base;
    const Sites sites=steam?pop::steamLayout:pop::ubisoft;
    Catalog stock{base+(steam?0x52d1b50:0x52ce1e0),base+(steam?0x51dbae0:0x51d8910)};
    CHECK(pristine(base,sites));
    CHECK(!pop::prepare(nullptr,!steam,base) && pop::prepare(nullptr,steam,base));
    CHECK(conflicts(base,steam));
    alignas(16) Object before{},after{};
    unsigned owner{};
    const auto ctor=reinterpret_cast<Construct>(base+(steam?0x22571b0:0x2253800));
    CHECK(construct(ctor,before,vanilla,&owner));
    for (const auto& s:sites) {
        CHECK(flip(base+s.operand));
        CHECK(!pop::prepare(nullptr,steam,base));
        CHECK(flip(base+s.operand));
    }
    for (auto rva:{steam?0x52d1b50u:0x52ce1e0u,steam?0x51dbae0u:0x51d8910u}) {
        CHECK(flip(base+rva));
        CHECK(!pop::prepare(nullptr,steam,base));
        CHECK(flip(base+rva));
    }
    CHECK(pristine(base,sites) && pop::prepare(nullptr,steam,base));
    {
        pop::Plan stale{base,steam};
        CHECK(stale.build());
        CHECK(flip(base+sites.back().rva));
        CHECK(NmbStartupEdit(stale.apply,&stale)!=MH_OK && !stale.written_);
        CHECK(flip(base+sites.back().rva));
        CHECK(pristine(base,sites));
    }
    {
        pop::Plan interrupted{base,steam};
        CHECK(interrupted.build());
        failNextFlush=true;
        CHECK(NmbStartupEdit(interrupted.apply,&interrupted)!=MH_OK);
        CHECK(!failNextFlush && !interrupted.written_ && interrupted.restored_);
        CHECK(pristine(base,sites));
    }
    Catalog current{};
    {
        pop::Plan plan{base,steam};
        CHECK(plan.build());
        CHECK(NmbStartupEdit(plan.apply,&plan)==MH_OK);
        CHECK(plan.written_ && plan.restored_ && plan.matches());
        CHECK(published(base,sites,stock,current));
        CHECK(!pop::prepare(nullptr,steam,base));
        for (const auto& s:sites) {
            CHECK(flip(base+s.operand) && !plan.matches() && flip(base+s.operand));
        }
        CHECK(plan.matches());
    }
    // The catalog must survive disposal of the successful startup plan.
    CHECK(published(base,sites,stock,current));
    CHECK(construct(ctor,after,total,&owner));
    CHECK(!std::memcmp(before.data()+32,after.data()+32,errorStart));
    CHECK(!std::memcmp(before.data()+32+errorStart,after.data()+32+errorStart+growth,stockSize-errorStart));
    CHECK(substitutes(base,steam));
    CHECK(codecs(base,steam,current));
    CHECK(buildRows(base,steam,after));
    CHECK(destroy(base,steam,after));
    CHECK(MH_DisableHook(MH_ALL_HOOKS)==MH_OK);
    return true;
}
}

int wmain(int argc,wchar_t** argv) {
    if (argc!=3) return 1;
    const bool steam=!wcscmp(argv[2],L"steam");
    if ((!steam && wcscmp(argv[2],L"ubisoft")) || MH_Initialize()!=MH_OK) return 2;
    nmb_test::OfflineImage file;
    const bool passed=run(file,argv[1],steam);
    if (MH_Uninitialize()!=MH_OK || !passed) return 3;
    std::printf("GenericPopup %s: 127 mappings, lifetime, trailing arrays, short names, ID codecs, conflicts and rollback passed\n",
        steam?"Steam":"Ubisoft");
    return 0;
}
