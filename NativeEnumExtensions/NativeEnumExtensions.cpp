#include "unique_types_api.h"
#include "module_parent_api.h"

static_assert(NMB_FIXED_UNIQUE_COUNT == 89);
static_assert(NMB_FIXED_EXCLUSIVE_COUNT == 65450);
static_assert(NMB_FIXED_OVERLAP_COUNT == 65509);
static_assert(NMB_FIXED_TREE_COUNT == 236);
static_assert(NMB_FIXED_ITEM_COUNT == 21);

namespace {
int __cdecl Initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    if (!api->begin_group || !api->submit_group || !api->log) return 0;
    // Keep the built-in mod families usable if the startup edit is too late.
    const bool parent = api->begin_group("module-parent") &&
        api->submit_group(NmbRequestModuleParent(api) ? 1 : 0);
    if (!parent) api->log("serp.nativeenumextensions: Area parent selection unavailable");
    // A late rejection of the shared parent hook must also withdraw the new families.
    const auto requestTypes = [api] {
        return NmbRequestModuleParent(api) && NmbRequestFixedUniqueTypes(api);
    };
    const auto requestSockets = [&] {
        return requestTypes() && NmbRequestFixedSockets(api);
    };
    const bool types = parent && api->begin_group("unique-types") &&
        api->submit_group(requestTypes() ? 1 : 0);
    if (!types) api->log("serp.nativeenumextensions: UniqueType extension unavailable");
    const bool sockets = types && api->begin_group("sockets") &&
        api->submit_group(requestSockets() ? 1 : 0);
    if (!sockets) api->log("serp.nativeenumextensions: socket extensions unavailable");
    // Each group repeats the prerequisites checked again at activation.
    // Tree placement and item allocation can fail independently.
    const bool trees = sockets && api->begin_group("trees") &&
        api->submit_group(requestSockets() && NmbRequestFixedTrees(api) ? 1 : 0);
    if (!trees) api->log("serp.nativeenumextensions: FreeAreaType extension unavailable");
    const bool items = sockets && api->begin_group("items") &&
        api->submit_group(requestSockets() && NmbRequestFixedItems(api) ? 1 : 0);
    if (!items) api->log("serp.nativeenumextensions: ItemAllocation extension unavailable");
    return parent ? 1 : 0;
}

const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativeenumextensions", "0.1.0", Initialize};
}

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() {
    return &module;
}
