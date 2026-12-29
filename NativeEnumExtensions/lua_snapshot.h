#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// Borrow the native Lua frame only inside one C call.
// The host must authorize the actual module and supply an immutable SP snapshot.
namespace nee::difficulty {
struct Integer {
    std::int64_t value;
    std::uint32_t tag;
    std::uint32_t spare;
};
struct Call { Integer* function; };
struct State { std::byte prefix[16]; Integer* top; void* global; Call* current; };
static_assert(sizeof(Integer)==16 && offsetof(Integer,tag)==8);
static_assert(offsetof(State,top)==0x10 && offsetof(State,current)==0x20);
struct Result {
    std::uint64_t generation{};
    int fresh=-1;
    int selection=-1;
};
inline constexpr std::uint32_t integerTag=0x13;
inline constexpr int contextOnly=-1;

// Read and validate the generation before inspecting any Lua argument.
// If the provider changes worlds during lookup, discard the complete result.
template<class Read>
int query(State* L,Read read) noexcept {
    Result state{};
    if (!read(contextOnly,state) || !state.generation || state.generation>INT64_MAX ||
        (state.fresh!=0 && state.fresh!=1)) return 0;
    if (!L || !L->top || !L->current || !L->current->function) return 0;
    const auto top=reinterpret_cast<std::uintptr_t>(L->top);
    const auto fn=reinterpret_cast<std::uintptr_t>(L->current->function);
    if (top<=fn || (top-fn!=16 && top-fn!=32)) return 0;
    const bool requested=top-fn==32;
    if (requested) {
        Integer arg{};
        std::memcpy(&arg,L->top-1,sizeof arg);
        if (arg.tag!=integerTag || arg.value<0 || arg.value>INT16_MAX) return 0;
        Result choice{};
        if (!read(static_cast<int>(arg.value),choice) || choice.generation!=state.generation ||
            choice.fresh!=state.fresh || choice.selection<0) return 0;
        state=choice;
    }
    const Integer values[]={{static_cast<int64_t>(state.generation),integerTag,0},
                            {state.fresh,integerTag,0},{state.selection,integerTag,0}};
    const int count=requested?3:2;
    std::memcpy(L->top,values,count*sizeof(Integer));
    L->top+=count;
    return count;
}
}
