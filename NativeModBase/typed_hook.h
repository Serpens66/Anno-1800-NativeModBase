#pragma once
#include "module_api.h"
#include <cstring>
#include <type_traits>

// The compiler describes the ABI. Entry points, closures and original calls
// stay in the host, even if the module that registered first is rejected.
namespace nmb {
namespace typed_detail {
template<typename T> constexpr uint32_t kind() {
    using U = std::remove_cv_t<T>;
    if constexpr (std::is_void_v<U>) return NMB_VOID;
    else if constexpr (std::is_pointer_v<U>) return NMB_POINTER;
    else if constexpr (std::is_same_v<U, bool>) return NMB_BOOL;
    else if constexpr (std::is_same_v<U, float>) return NMB_F32;
    else if constexpr (std::is_same_v<U, double>) return NMB_F64;
    else if constexpr (std::is_enum_v<U>) return kind<std::underlying_type_t<U>>();
    else {
        static_assert(std::is_integral_v<U> && sizeof(U)<=8, "Unsupported Win64 argument or result");
        if constexpr (sizeof(U)==1) return std::is_signed_v<U> ? NMB_I8 : NMB_U8;
        else if constexpr (sizeof(U)==2) return std::is_signed_v<U> ? NMB_I16 : NMB_U16;
        else if constexpr (sizeof(U)==4) return std::is_signed_v<U> ? NMB_I32 : NMB_U32;
        else return std::is_signed_v<U> ? NMB_I64 : NMB_U64;
    }
}
template<class R,class... A> constexpr NmbSignature describe(R(*)(A...)) {
    static_assert(sizeof...(A)<=NMB_MAX_ARGS);
    return {sizeof...(A),kind<R>(),{kind<A>()...}};
}
template<class T> T unpack(uint64_t bits) {
    static_assert(kind<T>()!=NMB_POINTER && kind<T>()!=NMB_VOID);
    T value{};
    std::memcpy(&value,&bits,sizeof value);
    return value;
}
template<class T> uint64_t pack(T value) {
    static_assert(kind<T>()!=NMB_POINTER && kind<T>()!=NMB_VOID);
    uint64_t bits=0;
    std::memcpy(&bits,&value,sizeof value);
    return bits;
}
}
template<class F> constexpr NmbSignature signature() {
    return typed_detail::describe(static_cast<std::add_pointer_t<F>>(nullptr));
}
// A borrowed address is valid only under the target's lifetime contract.
// The host validates slot permissions again when accepting a callback edit.
inline uint64_t pointer_bit(const NmbFrame& f,uint32_t slot) {
    if (slot==NMB_RESULT_SLOT) return f.layout.result==NMB_POINTER ? NMB_RESULT_BIT : 0;
    return slot<NMB_MAX_ARGS && slot<f.layout.count && f.layout.args[slot]==NMB_POINTER
        ? UINT64_C(1)<<slot : 0;
}
inline uintptr_t identity(const NmbFrame& f,uint32_t slot=0) {
    const auto& p=f.pointers;
    if (!(pointer_bit(f,slot)&(p.observe|p.read|p.write|p.replace))) return 0;
    return slot==NMB_RESULT_SLOT ? (f.has_result ? f.result : 0) : f.args[slot];
}
template<class T> const T* object(const NmbFrame& f,uint32_t slot=0) {
    if (!(pointer_bit(f,slot)&(f.pointers.read|f.pointers.write))) return nullptr;
    return reinterpret_cast<const T*>(identity(f,slot));
}
template<class T> T* mutable_object(const NmbFrame& f,uint32_t slot=0) {
    if (!(pointer_bit(f,slot)&f.pointers.write)) return nullptr;
    return reinterpret_cast<T*>(identity(f,slot));
}
inline bool replace_pointer(NmbFrame& f,uint32_t slot,const void* ptr) {
    if (!(pointer_bit(f,slot)&f.pointers.replace)) return false;
    if (slot==NMB_RESULT_SLOT) {
        if (!f.has_result) return false;
        f.result=reinterpret_cast<uintptr_t>(ptr);
    } else {
        if (f.post) return false;
        f.args[slot]=reinterpret_cast<uintptr_t>(ptr);
    }
    return true;
}
inline bool skip_pointer(NmbFrame& f,const void* ptr) {
    if (f.post || !(f.permissions&NMB_SKIP) || f.layout.result!=NMB_POINTER || !(f.pointers.replace&NMB_RESULT_BIT)) return false;
    f.skipped=f.has_result=1;
    return replace_pointer(f,NMB_RESULT_SLOT,ptr);
}
template<class T> T argument(const NmbFrame& f,uint32_t i) {
    return i<f.layout.count && i<NMB_MAX_ARGS && f.layout.args[i]==typed_detail::kind<T>()
        ? typed_detail::unpack<T>(f.args[i]) : T{};
}
template<class T> bool set_argument(NmbFrame& f,uint32_t i,T value) {
    if (f.post || !(f.permissions&NMB_EDIT_ARGS) || i>=f.layout.count || i>=NMB_MAX_ARGS || f.layout.args[i]!=typed_detail::kind<T>()) return false;
    f.args[i]=typed_detail::pack(value);
    return true;
}
template<class T> T result(const NmbFrame& f) {
    return f.has_result && f.layout.result==typed_detail::kind<T>() ? typed_detail::unpack<T>(f.result) : T{};
}
template<class T> bool set_result(NmbFrame& f,T value) {
    if (!f.has_result || !(f.permissions&NMB_EDIT_RESULT) || f.layout.result!=typed_detail::kind<T>()) return false;
    f.result=typed_detail::pack(value);
    return true;
}
template<class T> bool skip(NmbFrame& f,T replacement) {
    if (f.post || !(f.permissions&NMB_SKIP) || f.layout.result!=typed_detail::kind<T>()) return false;
    if (f.skipped) return set_result(f,replacement);
    f.skipped=f.has_result=1;
    f.result=typed_detail::pack(replacement);
    return true;
}
inline bool skip(NmbFrame& f) {
    if (f.post || !(f.permissions&NMB_SKIP) || f.layout.result!=NMB_VOID) return false;
    f.skipped=1;
    return true;
}
}
