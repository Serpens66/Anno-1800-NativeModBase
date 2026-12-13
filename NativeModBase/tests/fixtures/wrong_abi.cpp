#include "module_api.h"
#include "combat_api.h"
#include <Windows.h>
#include <stdexcept>

namespace {
uint32_t __cdecl Policy(const NmbEvent*,void*) { return NMB_VOTE_DENY; }
int __cdecl Init(const NmbApi* api) { return api->subscribe(NMB_CAP_FIRE_TARGET,Policy,nullptr); }
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION+1,NMB_ABI_VERSION+1,0,"fixture.wrongabi","test",Init};
}
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
