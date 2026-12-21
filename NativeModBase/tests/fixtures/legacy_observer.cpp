#include "api.h"
#include "module_api.h"
namespace {
uint32_t calls=0;
uint32_t __cdecl ObserveFixture(const NmbEvent* event,void*) {
    if (event->payload_size==sizeof(uint32_t) && !*static_cast<const uint32_t*>(event->payload)) ++calls;
    return NMB_VOTE_NONE;
}
int __cdecl Init(const NmbApi* api) {
    return api->begin_group("loader") && api->subscribe(NMB_CAP_LOADER_PASS,ObserveFixture,nullptr)
        && api->submit_group(1);
}
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,"fixture.legacy","test",Init};
}
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
extern "C" __declspec(dllexport) uint32_t __cdecl FixtureCalls() { return calls; }
