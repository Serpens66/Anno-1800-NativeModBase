#include "participant_profile_xml.h"
#include "participant_profiles.h"
#include <Windows.h>

namespace nmb::participant::profile_xml {
Compare compareName{};
std::atomic_bool allowNames{false};

struct Names {
    char rows[candidates.count][16]{};
    Names() noexcept {
        for (unsigned i=0;i<candidates.count;++i) candidates.name(i,rows[i]);
    }
};
static const Names names;
}

extern "C" uint16_t ExtraProfileToken(const void* token) noexcept {
    using namespace nmb::participant;
    using namespace profile_xml;
    if (!allowNames.load(std::memory_order_acquire) || !token || !compareName) return 0;
    const auto error=GetLastError();
    uint16_t result=0;
    for (unsigned i=0;i<candidates.count;++i) {
        if (!compareName(token,names.rows[i])) {
            result=static_cast<uint16_t>(candidates.firstOrdinal+i);
            break;
        }
    }
    SetLastError(error);
    return result;
}
