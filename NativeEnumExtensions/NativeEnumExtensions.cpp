#include "unique_types_api.h"
#include "module_parent_api.h"
#include "world_directory.h"

namespace {
int __cdecl Initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    if (!api->begin_group || !api->submit_group || !api->log) return 0;
    // Keep the built-in mod families usable if the startup edit is too late.
    const bool parent = api->begin_group("module-parent") &&
        api->submit_group(NmbRequestModuleParent(api) ? 1 : 0);
    if (!parent) api->log("serp.nativeenumextensions: Area parent selection unavailable");
    // A late rejection of the shared parent hook must also withdraw the new families.
    static nee::SourceRegistration registration(api->log);
    static nee::WorldDirectory worlds(registration);
    const bool types = parent && api->begin_group("unique-types") &&
        api->submit_group(NmbRequestModuleParent(api) && NmbRequestUniqueTypes(api) &&
            NmbRequestEnumSources(api, nee::SourceRegistration::Receive, &registration) &&
            NmbRequestEnumArchive(api, nee::WorldDirectory::Receive, &worlds) ? 1 : 0);
    if (!types) api->log("serp.nativeenumextensions: UniqueType extension unavailable");
    return parent ? 1 : 0;
}

const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativeenumextensions", "0.1.0", Initialize};
}

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() {
    return &module;
}
