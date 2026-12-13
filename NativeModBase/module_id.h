#pragma once

#include <string_view>

namespace nmb {
inline constexpr size_t MaxModuleIdLength = 64;

inline bool ValidModuleId(std::string_view id) noexcept {
    return !id.empty() && id.size() <= MaxModuleIdLength &&
        id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-_") == std::string_view::npos;
}
}
