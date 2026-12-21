#pragma once
#include "layouts/offsets.h"
#include "hook_registry.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace nmb {
void ReserveNotifySites(HookRegistry& reserved, unsigned char* base, bool steam);
std::span<const HookSpec> NotifyHooks() noexcept;

using NotifyDispatch = uint32_t (*)(const char*, const void*, uint32_t) noexcept;
bool PrepareNotify(bool steam, unsigned char* base) noexcept;
bool CreateNotifyHooks() noexcept;
std::span<void* const> NotifyTargets() noexcept;
void SetNotifyDispatch(NotifyDispatch dispatch) noexcept;

namespace notify_detail {
constexpr size_t JumpTargetSize = 0x48;
static_assert(anno1800::game::NotificationJumpTarget::y.offset == anno1800::game::NotificationJumpTarget::x.offset + sizeof(float)
    && anno1800::game::NotificationJumpTarget::z.offset == anno1800::game::NotificationJumpTarget::y.offset + sizeof(float));
struct JumpTarget {
    uint64_t object;
    std::array<float, 3> position;
    uint32_t session;
};
inline JumpTarget ReadTarget(const void* value) noexcept {
    JumpTarget result{};
    const auto* bytes = static_cast<const unsigned char*>(value);
    std::memcpy(&result.object, bytes + anno1800::game::NotificationJumpTarget::object.offset, sizeof result.object);
    std::memcpy(result.position.data(), bytes + anno1800::game::NotificationJumpTarget::x.offset, sizeof(float) * 3);
    std::memcpy(&result.session, bytes + anno1800::game::NotificationJumpTarget::session.offset, sizeof result.session);
    return result;
}
inline bool IsAttack(uint32_t guid) noexcept { return guid == 500694 || guid == 501653; }
inline bool CanNormalize(uint32_t guid, uint64_t incoming, const JumpTarget& left,
                         const JumpTarget& right) noexcept {
    if (!IsAttack(guid) || !incoming || incoming == UINT64_MAX
        || left.object != incoming || right.object != incoming || left.session != right.session) return false;
    bool moved = false;
    for (size_t i = 0; i != 3; ++i) {
        if (!std::isfinite(left.position[i]) || !std::isfinite(right.position[i])) return false;
        moved = moved || left.position[i] != right.position[i];
    }
    return moved;
}
/* The audited comparer reads this 0x48-byte subobject but never changes it,
   retains it or destroys its string. Borrowed string members stay unchanged.
   Never generalize this shallow view to arbitrary game objects or call paths. */
inline std::array<unsigned char, JumpTargetSize> PositionView(const void* right,
                                                             const JumpTarget& left) noexcept {
    std::array<unsigned char, JumpTargetSize> copy{};
    std::memcpy(copy.data(), right, copy.size());
    std::memcpy(copy.data() + anno1800::game::NotificationJumpTarget::x.offset, left.position.data(), sizeof(float) * 3);
    return copy;
}
} // namespace notify_detail
} // namespace nmb
