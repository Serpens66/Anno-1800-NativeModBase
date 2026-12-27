#pragma once
#include "region_child_bindings.h"
#include "region_session_selection.h"

namespace nmb::region::children {
// One invocation per survivor, in filter order. Owner, group, profile,
// registration and participant scope must remain pinned across the call.
class Requests {
    using List=anno1800::game::RegionSessionList;
    using Owner=anno1800::game::RegionSessionOwner;
    using Schedule=void(*)(Byte*,uint32_t,bool);
    priorities::Selection selection_;
    Schedule schedule_;
    const Byte *scheduler_,*simulation_,*clock_;
    const Byte* state() const {
        auto slot=read<uintptr_t>(scheduler_,0);
        if (slot<=8) return nullptr;
        return read<const Byte*>(reinterpret_cast<const Byte*>(slot-8),
            anno1800::game::RegionSessionScheduler::state.offset);
    }
public:
    Requests(Byte* image,bool isSteam)
        :selection_(image,isSteam),
         schedule_(reinterpret_cast<Schedule>(image+(isSteam?0x18c3530:0x18bfb70))),
         scheduler_(image+(isSteam?0x62d5c60:0x62d0998)),
         simulation_(image+(isSteam?0x62bc260:0x62b6f80)),
         clock_(image+(isSteam?0x62bc248:0x62b6f68)) {}

    // No result indicates a failed precondition. Zero skips the scheduler
    // because the Region is covered. A nonzero mask reports the submitted
    // request, not whether the native queue accepted or executed it.
    struct Submission { uint32_t mask,guid; };
    std::optional<Submission> offer(const Bindings& bindings,const Group& group,Source source,
            Byte* owner,const Bindings::PendingRow& item,const priorities::Table& priorities) const {
        if (!owner || !source.parent) return {};
        auto list=read<Byte*>(owner,Owner::list.offset);
        auto profile=read<const Byte*>(owner,Owner::profile.offset);
        auto queue=list?read<const Byte*>(list,List::queue.offset):nullptr;
        auto current=[&] {
            return profile && queue && read<const Byte*>(owner,Owner::runtime.offset)==source.parent &&
                read<const Byte*>(owner,Owner::profile.offset)==profile &&
                read<const Byte*>(owner,Owner::list.offset)==list &&
                read<const Byte*>(list,List::owner.offset)==owner &&
                read<const Byte*>(list,List::queue.offset)==queue &&
                read<const Byte*>(queue,anno1800::game::RegionSessionQueue::list.offset)==list;
        };
        if (!current()) return {};
        auto count=read<int32_t>(list,List::count.offset);
        if (count<0) return {};
        auto data=count>10?read<const Byte*>(list,List::external.offset):list;
        if (!data) return {};
        std::vector<SessionEntry> entries(static_cast<size_t>(count));
        if (count) memcpy(entries.data(),data,entries.size()*sizeof(SessionEntry));
        auto mask=bindings.mask(group,source,item,entries);
        if (!mask || !current()) return {};
        if (!*mask) return Submission{};
        auto manager=read<uintptr_t>(scheduler_,0);
        auto active=state();
        auto world=read<uintptr_t>(simulation_,0);
        if (!active || world<=8) return {};
        auto selected=selection_.select(list,priorities,*mask,[&](uint32_t guid,uint16_t ordinal){
            return priorities.contains(ordinal) && bindings.request(group,source,{guid,ordinal},{}).has_value();
        },priorities::Selection::Invalid::Skip);
        if (!selected || !current() || read<uintptr_t>(scheduler_,0)!=manager ||
            state()!=active) return {};
        // Require the global clock as well, even if a particular TLS
        // context could supply its own time. Never seed a fallback RNG.
        if (read<uintptr_t>(simulation_,0)!=world) return {};
        if (!selection_.immediate(list) && (!read<const Byte*>(clock_,0) ||
            !read<const Byte*>(reinterpret_cast<const Byte*>(world-8),
                anno1800::game::RegionSessionWorld::randomState.offset))) return {};
        // The native caller passes zero through as well. A busy queue or
        // an existing Session can independently suppress this submission.
        schedule_(list,*selected,false);
        return Submission{*mask,*selected};
    }
};
}
