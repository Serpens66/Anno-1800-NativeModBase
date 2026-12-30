// Standalone offline caller. The image is used for verified read-only table data.
#include "tests/offline_image.h"
#include "profiles.h"
#include "enum_sources.h"
#include "region_menu_xml.h"
#include "quest_settings.h"
#include "fixed_region_menus.h"
#include "save_data_codec.h"
#include <chrono>
#include <cstdio>
#include <stdexcept>

namespace {
using namespace nee::saved;
namespace slots=nmb::fixed_slots;
namespace settings=nmb::quests::settings;
namespace sd=nmb::save_data;
using Clock=std::chrono::steady_clock;
volatile uint64_t witness{};
void require(bool ok) {
    if (!ok) throw std::runtime_error("invariant failed");
}

template<class Run>
void measure(const char* label,unsigned n,Run run) {
    std::array<double,21> times{};
    auto batch=[&] {
        const auto start=Clock::now();
        for (unsigned i=0;i<n;++i) witness=uint64_t(run(i));
        return std::chrono::duration<double,std::micro>(Clock::now()-start).count()/n;
    };
    batch();
    for (auto& t:times) t=batch();
    std::sort(times.begin(),times.end());
    std::printf("%-26s n=%u median_us=%.4f p95_us=%.4f\n",label,n,times[10],times[19]);
}

void sockets(unsigned char* base,bool steam) {
    using N=nmb::item_allocation::Names;
    using C=nmb::enum_sources::Catalog;
    auto setup=[&](unsigned mode) {
        auto c=C::makeFixed(base,steam,mode);
        require(c && c->items->fixedCount(true)==65450 && c->items->fixedCount(false)==65509);
        return c->items->groupCount(false);
    };
    measure("socket catalog",20,[&](unsigned){return setup(NMB_SOURCE_SOCKETS);});
    measure("socket tree item catalog",10,[&](unsigned){return setup(NMB_SOURCE_SOCKETS_TREES_ITEMS);});
    for (auto range:{slots::exclusive,slots::overlap}) {
        measure(range.firstOrdinal==80?"exclusive names":"overlap names",1,[&](unsigned) {
            uint64_t sum{};
            char key[9];
            for (unsigned i=0;i<range.count;++i) {
                require(range.name(i,key));
                sum+=key[3]+std::strlen(key);
            }
            return sum;
        });
    }
    using T=nmb::region::RegionTable;
    measure("region catalog",50,[&](unsigned) {
        T t{};
        require(T::makeFixed(base,steam,t) && t.isFixed());
        return t.count;
    });
    std::printf("sizeof Names=%zu Catalog=%zu RegionTable=%zu MenuRows=%zu QuestTracker=%zu QuestBook=%zu\n",
        sizeof(N),sizeof(C),sizeof(T),sizeof(nmb::region::menu::Rows),
        sizeof(nmb::quests::owner::Tracker),sizeof(nmb::quests::owner::Book));
}

unsigned char items[127]{};
unsigned writes{};
void quests() {
    namespace s=settings;
    s::row=[](unsigned char*,nmb::quests::owner::Id i){return items+i;};
    s::isOpen=[](unsigned char* p){return *p;};
    s::click=[](unsigned char*,unsigned char*){};
    s::save=[](unsigned,bool){++writes;return true;};
    unsigned char scene{};
    nmb::quests::owner::enabled=true;
    for (unsigned n:{20u,50u,111u,116u}) {
        const auto label="click batch "+std::to_string(n);
        measure(label.c_str(),100,[&](unsigned){
            unsigned before=writes;
            for (unsigned j=0;j<n;++j) s::onClick(&scene,items+11+j);
            require(writes-before==n);
            return writes;
        });
    }
}

void archive(unsigned peers,unsigned regions,unsigned extra) {
    DifficultyChoices choices{};
    for (auto& c:choices) c=uint16_t{1};
    std::vector<SavedMenu> rows;
    for (unsigned p=0;p<peers;++p) for (unsigned i=0;i<regions;++i) rows.push_back({p,12+i,{}});
    rows.front().value.left.resize(extra);
    const auto n=extra>1000?1u:peers==1?300u:6u;
    TrackerRows flags{};
    Bytes raw;
    require(EncodeFixedRecord(choices,rows,flags,raw)==Status::Ok);
    std::printf("record %zu bytes, %zu menus, %u extra pins\n",raw.size(),rows.size(),extra);
    sd::Records records{{"serp.nativeenumextensions",{1,raw}},{"test.other",{1,{4,5,6}}}};
    Bytes world;
    require(sd::Encode(records,world));
    measure("host envelope roundtrip",n,[&](unsigned) {
        sd::Records copy;
        Bytes result;
        require(sd::Decode(world,copy) && sd::Encode(copy,result) && result==world);
        return result.size();
    });
    measure("record decode",n,[&](unsigned) {
        DifficultyChoices cc{};
        std::optional<TrackerRows> tt;
        std::vector<SavedMenu> mm;
        require(DecodeFixedRecord(raw,cc,mm,&tt)==Status::Ok && tt && mm.size()==rows.size());
        return mm.size();
    });
    measure("record encode",n,[&](unsigned) {
        Bytes result;
        require(EncodeFixedRecord(choices,rows,flags,result)==Status::Ok && result==raw);
        return result.size();
    });
    Bytes changed;
    flags[0][0]=1;
    require(EncodeFixedRecord(choices,rows,flags,changed)==Status::Ok);
    measure("validated tracker edit",n,[&](unsigned) {
        DifficultyChoices cc{};
        std::optional<TrackerRows> tt;
        std::vector<SavedMenu> mm;
        Bytes bytes=raw;
        require(DecodeFixedRecord(bytes,cc,mm,&tt)==Status::Ok && tt);
        (*tt)[0][0]^=1;
        auto inner=std::span<const uint8_t>(bytes).subspan(trackerPrefix,bytes.size()-trackerBytes);
        require(WrapValidatedRecord(inner,*tt,bytes)==Status::Ok && bytes==changed);
        return bytes.size();
    });
}
}
int wmain(int argc,wchar_t** argv) try {
    if(argc!=3 || (wcscmp(argv[1],L"steam") && wcscmp(argv[1],L"ubisoft"))) return 2;
    const bool steam=!wcscmp(argv[1],L"steam");
    nmb_test::OfflineImage file;
    if(!file.Load(argv[2],nmb::Profiles[steam].hash,true)) return 3;
    std::puts(nmb::Profiles[steam].id);
    sockets(file.base,steam);
    quests();
    archive(1,1,2);
    archive(16,24,0);
    archive(16,24,200000);
    return 0;
} catch(const std::exception& e) {std::fprintf(stderr,"%s\n",e.what());return 1;}
