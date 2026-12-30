#pragma once
#include "enum_archive_live.h"

namespace nmb::enum_archive::live {
// One synchronous exchange on a private load candidate. A missing or
// incompatible receiver cannot modify the original record or its siblings.
struct RestoreButtons {
    uint32_t sizes[3]{};
    std::vector<NmbMenuButton> slots;
};
template<class Source>
struct MenuRestore {
    Source& source;
    inline static thread_local MenuRestore* active{};
    RestoreButtons buttons{};
    uint32_t seen{},waiting{},checks{};
    static int reject() noexcept {
        if (active && current) current->reject();
        return -1;
    }
    static bool allowed() noexcept {
        return active && current && current->editing && current->copied &&
            !current->submitted && !current->invalid;
    }
    static int __cdecl defaults(uint32_t ordinal,uint32_t* sizes,NmbMenuButton* out,uint32_t count) noexcept try {
        if (!allowed() || !sizes || ordinal<8 || ordinal>=32 || !active->source.live()) return reject();
        auto& self=*active;
        auto& b=self.buttons;
        if (out) {
            uint32_t expected[3]{};
            if (self.waiting!=ordinal || !count || count!=b.slots.size() ||
                !unique_types::read(sizes,expected,sizeof expected) || memcmp(expected,b.sizes,sizeof expected) ||
                !unique_types::read(b.slots.data(),out,count*sizeof(*out))) return reject();
            self.waiting=0;
            return 1;
        }
        const auto bit=1u<<ordinal;
        if (count || self.waiting || (self.seen&bit)) return reject();
        self.seen|=bit;
        b={};
        self.checks=0;
        if (!self.source.get(ordinal,b)) return self.source.live()?0:reject();
        if (!self.source.live() || b.sizes[0]>9 ||
            uint64_t(b.sizes[0])+b.sizes[1]+b.sizes[2]!=b.slots.size() ||
            b.slots.size()>NMB_ENUM_RECORD_LIMIT/5+9 ||
            !unique_types::read(b.sizes,sizes,sizeof b.sizes)) return reject();
        if (!b.slots.empty()) self.waiting=ordinal;
        self.checks=16*b.sizes[0];
        return 1;
    } catch (...) { return reject(); }
    static int __cdecl valid(uint32_t guid) noexcept try {
        if (!allowed() || active->waiting || !guid || !active->checks || !active->source.live()) return reject();
        --active->checks;
        const int result=active->source.valid(guid);
        return (result==0 || result==1) && active->source.live()?result:reject();
    } catch (...) { return reject(); }

    bool stage(Lease& dir,src::Dispatch dispatch) noexcept try {
        static_assert(sizeof(NmbMenuRestore)<=NMB_MAX_PAYLOAD &&
            sizeof(NmbMenuRestore)!=sizeof(NmbTrackerState) && sizeof(NmbMenuRestore)!=sizeof(NmbEnumPin) &&
            sizeof(NmbMenuRestore)!=sizeof(NmbEnumMenu) && sizeof(NmbMenuRestore)!=sizeof(NmbEnumWheel));
        if (!dir || dir->opaque || dir->recordOwner.empty() || !dir->generation || !dir->receipt ||
            !dispatch || current || src::current || active) return false;
        if (dir->envelope.empty()) return true;
        sd::Records records;
        if (!sd::Decode(dir->envelope,records)) return false;
        auto it=records.find(dir->recordOwner);
        if (it==records.end()) return true;
        auto& record=it->second;
        if (record.version!=1 || record.bytes.empty() || record.bytes.size()>NMB_ENUM_RECORD_LIMIT ||
            !source.live()) return false;
        Directory scratch;
        Exchange x{&record,scratch};
        x.editing=true;
        NmbMenuRestore request{{sizeof request,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_FIXED_MENU,0,
            dir->generation,dir->receipt,1,static_cast<uint32_t>(record.bytes.size()),
            nullptr,copyRecord,nullptr,freeze},defaults,valid};
        current=&x;
        active=this;
        const auto ok=dispatch(NMB_CAP_FIXED_REGION_MENUS,&request,sizeof request);
        active=nullptr;
        current=nullptr;
        if (!ok || waiting || x.invalid || !x.copied || !x.submitted || !source.live()) return false;
        if (record.bytes==x.output.bytes) return true;
        if (!seen) return false;
        record.bytes.swap(x.output.bytes);
        auto next=std::make_shared<Directory>(*dir);
        if (!sd::Encode(records,next->envelope) || !source.live()) return false;
        dir=std::move(next);
        return true;
    } catch (...) { return false; }
};
} // namespace nmb::enum_archive::live
