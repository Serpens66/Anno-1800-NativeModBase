#pragma once
#include <atomic>

namespace nmb {
/* A partially installed hook must remain a transparent original-call adapter.
   No helper queries/policy effects are enabled before the complete activation.
   This is independent of registration-started and module initialization. */
inline std::atomic<bool> deliveryEnabled{false};
inline bool delivery_active() noexcept { return deliveryEnabled.load(std::memory_order_acquire); }
} // namespace nmb
