#include "api.h"
#include <stdint.h>
namespace {
uint32_t calls=0;
void __cdecl ObserveFixture(const AnnoHookEvent*) { ++calls; }
}
extern "C" __declspec(dllexport) int __cdecl AnnoHookModInit(const AnnoHookApi* api) {
    return api && api->version==ANNO_HOOK_API_VERSION
        && api->subscribe("fixture.legacy",ANNO_HOOK_MOD_LOADER_PASS,ObserveFixture);
}
extern "C" __declspec(dllexport) uint32_t __cdecl FixtureCalls() { return calls; }
