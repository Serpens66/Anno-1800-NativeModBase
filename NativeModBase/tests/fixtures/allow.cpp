#include "slot_api.h"
#include "match_api.h"
#include "combat_api.h"
#include <Windows.h>
#include <stdexcept>

namespace {
uint32_t calls=0, sawLos=0;
uint64_t sequence=0;
uint32_t __cdecl Policy(const NmbEvent* event,void*) {
    ++calls;
    if (event && event->payload && event->payload_size >= sizeof(NmbFireTarget)) {
        sawLos=static_cast<const NmbFireTarget*>(event->payload)->native_has_los;
        sequence=event->sequence;
    }
    SetLastError(0xBEEF);
    return NMB_VOTE_NONE;
}
int __cdecl Init(const NmbApi* api) {
    const auto* match = NmbGetMatch(api);
    if (!match || match->setting("Rule","on") != 1 || match->setting("Rule","off") || match->setting("Bad|label","1")
        || match->setting_data("Data","abc",3) != 1) return 0;
    return NmbRequestSessionData(api) && NmbRequestPlace(api) && NmbRequestDlcSlotOrePersistence(api) && api->subscribe(NMB_CAP_FIRE_TARGET,Policy,nullptr);
}
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,"z.fixture.allow","test",Init};
}
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
extern "C" __declspec(dllexport) uint32_t __cdecl FixtureCalls() { return calls; }
extern "C" __declspec(dllexport) uint32_t __cdecl FixtureSawLos() { return sawLos; }
extern "C" __declspec(dllexport) uint64_t __cdecl FixtureSequence() { return sequence; }
