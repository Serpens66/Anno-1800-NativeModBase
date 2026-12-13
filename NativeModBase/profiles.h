#pragma once
#include "module_api.h"
#include <cstring>
#include <cstddef>

namespace nmb {
struct Profile {
    const char* id;
    const char* hash;
    const char* version;
    size_t loader, attack_dispatch, attack_call;
};
/* Exact identities; never infer profile from storefront name or fixed delta. */
inline constexpr Profile Profiles[] = {
    {"ubisoft-34203", "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535",
     "21.35902.2.34203", 0xA5160, 0x950350, 0x8B5E29},
    {"steam-34201", "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7",
     "21.35902.2.34201", 0xA5160, 0x953CA0, 0x8B9779},
};
inline const Profile* select_profile(const char* hash) noexcept {
    if (!hash) return nullptr;
    for (const auto& p : Profiles) if (std::strcmp(p.hash, hash) == 0) return &p;
    return nullptr;
}
} // namespace nmb
