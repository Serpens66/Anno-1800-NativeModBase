#pragma once
#include "hook_registry.h"
#include <span>

namespace nmb {
void ReserveModuleParentSites(HookRegistry& reserved, unsigned char* base, bool steam);
bool PrepareModuleParent(bool steam, unsigned char* image) noexcept;
std::span<const HookSpec> ModuleParentHooks() noexcept;

namespace module_parent {
struct Reference {
    uint64_t identity;
    const void* cached;
};
static_assert(sizeof(Reference) == 16 && offsetof(Reference, cached) == 8);

struct Services {
    using Property = const void* (*)(const void* asset);
    const void* assetManagerCell;
    Property building, uniqueness, moduleOwner;
    const void* (*handler)(uint16_t participant);
    Reference* (*lookupArea)(const void* handler, Reference* out, uint16_t type, uint16_t area);
    bool (*resolve)(Reference*);
};

/* Returns only an identity. The caller owns all native reference storage. */
uint64_t FindAreaParent(const Services&, uint32_t module, uint16_t area, uint16_t participant);
}
}
