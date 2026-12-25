#pragma once
#include <array>
#include <cstring>

namespace nmb {
/* Allow another capability to nest; refuse cycles of the same capability and
   bound total nesting. No allocation, registry mutation or global blanket veto. */
class EventScope {
public:
    explicit EventScope(const char* id) noexcept {
        if (!id || depth_==stack_.size()) return;
        for (size_t i=0;i<depth_;++i) if (!std::strcmp(stack_[i],id)) return;
        stack_[depth_++]=id;
        entered_=true;
    }
    ~EventScope() { if (entered_) stack_[--depth_]=nullptr; }
    explicit operator bool() const noexcept { return entered_; }
    static bool active() noexcept { return depth_ != 0; }
    EventScope(const EventScope&)=delete;
    EventScope& operator=(const EventScope&)=delete;
private:
    inline static thread_local std::array<const char*,16> stack_{};
    inline static thread_local size_t depth_=0;
    bool entered_=false;
};
} // namespace nmb
