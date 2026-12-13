#include "module_api.h"
#include "combat_api.h"
#include <Windows.h>
#include <stdexcept>

namespace {
uint32_t __cdecl Policy(const NmbEvent*,void*) { return NMB_VOTE_DENY; }
int __cdecl Init(const NmbApi* api) { api->subscribe(NMB_CAP_FIRE_TARGET,Policy,nullptr); throw std::runtime_error("intentional initialization fixture"); }
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,"fixture.throwinit","test",Init};
}
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
