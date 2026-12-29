#pragma once
#include "enum_archive_live.h"

namespace nmb::enum_archive::live {
// Own the UI reply until the record and world have both been validated.
// A missing, unchanged record has no bytes, even after opening the tracker.
struct TrackerReply {
    inline static thread_local TrackerReply* pending{};
    std::array<uint8_t,NMB_TRACKER_BYTES> bits{};
    bool received{};
    static int __cdecl accept(const uint8_t* srcBits,uint32_t bytes) noexcept {
        if (!pending || !current) return 0;
        if (pending->received || !current->copied || current->submitted || current->invalid ||
            !srcBits || bytes!=pending->bits.size() ||
            !unique_types::read(srcBits,pending->bits.data(),bytes) || (pending->bits.back()&0xf0))
            return current->reject();
        pending->received=true;
        return 1;
    }
    static int __cdecl finish(const void* data,uint32_t size,const NmbEnumRoute* routes,uint32_t count) noexcept {
        if (!pending || !current) return 0;
        if (!pending->received || current->invalid || current->submitted || routes || count)
            return current->reject();
        if (size) return freeze(data,size,nullptr,0);
        if (data || current->input || pending->bits!=decltype(bits){}) return current->reject();
        current->submitted=true;
        return 1;
    }
    bool exchange(MenuInput input,std::vector<uint8_t>& out,src::Dispatch dispatch,
                  unsigned peer,unsigned mode,unsigned slot,bool minimized) {
        if (!dispatch || pending || current || src::current || peer>=16 || slot>=116 ||
            mode>NMB_TRACKER_SET || (mode==NMB_TRACKER_READ && (slot || minimized))) return false;
        sd::Record record{1,{input.bytes.begin(),input.bytes.end()}};
        Directory scratch;
        Exchange x{input.bytes.empty()?nullptr:&record,scratch};
        x.editing=true;
        NmbTrackerState request{};
        static_assert(sizeof request<=NMB_MAX_PAYLOAD && sizeof request!=sizeof(NmbEnumPin) &&
            sizeof request!=sizeof(NmbEnumWheel) && sizeof request!=sizeof(NmbEnumMenu));
        request.header={sizeof request,NMB_ENUM_ARCHIVE_VERSION,NMB_ENUM_FIXED_MENU,0,
            input.generation,input.receipt,input.bytes.empty()?0u:1u,static_cast<uint32_t>(input.bytes.size()),
            nullptr,copyRecord,nullptr,finish};
        request.peer=peer;
        request.mode=mode;
        request.slot=slot;
        request.minimized=minimized;
        request.submit_bits=accept;
        current=&x;
        pending=this;
        const auto ok=dispatch(NMB_CAP_FIXED_REGION_MENUS,&request,sizeof request);
        pending=nullptr;
        current=nullptr;
        if (!ok || x.invalid || !x.copied || !received || !x.submitted) return false;
        if (mode==NMB_TRACKER_READ) {
            if (record.bytes!=x.output.bytes) return false;
        } else if (bool(bits[slot/8]&(1u<<(slot%8)))!=minimized) return false;
        out.swap(x.output.bytes);
        return true;
    }
};

inline bool trackerState(const ArchiveView& view,unsigned peer,uint8_t* readBits,
                         unsigned slot=0,bool minimized=false) noexcept {
    if (!view.directory || !fixedSessions(*view.directory)) return false;
    TrackerReply reply;
    const auto ok=reviseMenus(view,[&](MenuInput input,std::vector<uint8_t>& out) {
        return reply.exchange(input,out,src::dispatch,peer,readBits?NMB_TRACKER_READ:NMB_TRACKER_SET,slot,minimized);
    },true);
    if (ok && readBits) std::memcpy(readBits,reply.bits.data(),reply.bits.size());
    return ok;
}
} // namespace nmb::enum_archive::live
