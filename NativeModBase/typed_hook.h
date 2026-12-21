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
template<class T> T argument(const NmbFrame& f,uint32_t i) {
    return i<f.layout.count && i<NMB_MAX_ARGS && f.layout.args[i]==typed_detail::kind<T>()
        ? typed_detail::unpack<T>(f.args[i]) : T{};
}
template<class T> bool set_argument(NmbFrame& f,uint32_t i,T value) {
    if (f.post || i>=f.layout.count || i>=NMB_MAX_ARGS || f.layout.args[i]!=typed_detail::kind<T>()) return false;
    f.args[i]=typed_detail::pack(value);
    return true;
}
template<class T> T result(const NmbFrame& f) {
    return f.has_result && f.layout.result==typed_detail::kind<T>() ? typed_detail::unpack<T>(f.result) : T{};
}
template<class T> bool set_result(NmbFrame& f,T value) {
    if (!f.has_result || f.layout.result!=typed_detail::kind<T>()) return false;
    f.result=typed_detail::pack(value);
    return true;
}
template<class T> bool skip(NmbFrame& f,T replacement) {
    if (f.post || f.layout.result!=typed_detail::kind<T>()) return false;
    f.skipped=f.has_result=1;
    return set_result(f,replacement);
}
inline bool skip(NmbFrame& f) {
    if (f.post || f.layout.result!=NMB_VOID) return false;
    f.skipped=1;
    return true;
}
}
