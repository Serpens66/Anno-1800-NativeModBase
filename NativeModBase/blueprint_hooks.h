#pragma once
#include "hook_registry.h"
#include <stdint.h>
#include <span>

namespace nmb {
void ReserveBlueprintSites(HookRegistry& reserved, unsigned char* base, bool steam);
bool PrepareBlueprintCapability(const char* id, bool steam, unsigned char* base) noexcept;
std::span<const HookSpec> BlueprintHooks(const char* id) noexcept;

using BlueprintDispatch = uint32_t (*)(const char*, const void*, uint32_t) noexcept;
/* Called by the host only after exact profile selection and before activation.
   No function in this interface writes instructions or exposes native pointers
   to a consumer. Host owns MinHook activation, rollback and module lifetime. */
bool PrepareBlueprint(bool steam, unsigned char* base) noexcept;
bool CreateBlueprintHooks() noexcept;
std::span<void* const> BlueprintTargets() noexcept;
/* Set once before enabling hooks; do not mutate during delivery. */
void SetBlueprintDispatch(BlueprintDispatch dispatch) noexcept;
} // namespace nmb
