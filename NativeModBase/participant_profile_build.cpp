#include "participant_profile_build.h"

extern "C" {
void *ProfileAdmitOriginal{},*ProfileFlagOriginal{},*ProfileAdvance{};
}

namespace nmb::participant {
bool ProfileBuild::run(void* cache,Builder produce,bool admitEnabled,bool flagEnabled,ProfileTable& result) {
    if (!cache || !produce || !admitEnabled || !flagEnabled ||
        !ProfileAdmitOriginal || !ProfileFlagOriginal || !ProfileAdvance) return false;
    for (auto outer=current_;outer;outer=outer->previous_)
        if (outer->cache_==cache) return false;

    ProfileBuild pass(cache);
    produce(cache);
    if (pass.failed_ || pass.pending_) return false;
    const auto flags=pass.flags_;
    for (unsigned i=0;i<candidates.count;++i)
        result.rows_[i]={flags[i]!=0,flags[stride+i]!=0,flags[2*stride+i]!=0,flags[3*stride+i]!=0,pass.present_[i]};
    return true;
}
}

extern "C" unsigned char* ProfileSlot(void* cache,uint16_t id,bool write) noexcept {
    using namespace nmb::participant;
    auto pass=ProfileBuild::current_;
    if (!pass || pass->failed_) return nullptr;
    if (pass->cache_!=cache) {
        pass->failed_=true;
        return nullptr;
    }
    const auto i=static_cast<unsigned>(id)-candidates.firstOrdinal;
    if (i>=candidates.count) return nullptr;
    // Do not publish a partial table if the paired store was missed.
    if (pass->pending_!=(write?id:0)) {
        pass->failed_=true;
        return nullptr;
    }
    if (write) pass->present_[i]=true;
    pass->pending_=write?0:id;
    return pass->flags_+i;
}
