#pragma once
#include "module_api.h"
#include <ffi.h>
#include <atomic>
#include <cstring>

namespace nmb {
// The descriptor crosses the SDK boundary, the call interface and all raw
// pointers stay in the host. One stable closure per dynamic entry, never per mod.
struct FfiEntry {
    ffi_cif cif{};
    ffi_type* types[NMB_MAX_ARGS]{};
    ffi_closure* closure{};
    void* code{};
    std::atomic<void*> original{};
    NmbSignature layout{};

    static ffi_type* type(uint32_t t) noexcept {
        switch(t) {
        case NMB_VOID: return &ffi_type_void;
        case NMB_BOOL: case NMB_U8: return &ffi_type_uint8;
        case NMB_I8: return &ffi_type_sint8;
        case NMB_I16: return &ffi_type_sint16;
        case NMB_U16: return &ffi_type_uint16;
        case NMB_I32: return &ffi_type_sint32;
        case NMB_U32: return &ffi_type_uint32;
        case NMB_I64: return &ffi_type_sint64;
        case NMB_U64: return &ffi_type_uint64;
        case NMB_F32: return &ffi_type_float;
        case NMB_F64: return &ffi_type_double;
        case NMB_POINTER: return &ffi_type_pointer;
        default: return nullptr;
        }
    }
    static bool valid(const NmbSignature& s) noexcept {
        if (s.count>NMB_MAX_ARGS || !type(s.result)) return false;
        for (uint32_t i=0;i<NMB_MAX_ARGS;++i)
            if (i<s.count ? (!s.args[i] || !type(s.args[i])) : s.args[i]!=0) return false;
        return true;
    }
    static bool scalar(uint32_t tag,uint64_t bits) noexcept {
        if (tag==NMB_BOOL || tag==NMB_POINTER) return bits<=1;
        const auto width=type(tag)->size;
        return width==8 || !(bits>>(8*width));
    }
    static uint64_t read(uint32_t tag,const void* data) noexcept {
        uint64_t bits=0;
        std::memcpy(&bits,data,type(tag)->size);
        return tag==NMB_POINTER || tag==NMB_BOOL ? uint64_t(bits!=0) : bits;
    }
    bool prepare(const NmbSignature& sig,void (*entry)(ffi_cif*,void*,void**,void*),void* site) {
        layout=sig;
        for (uint32_t i=0;i<sig.count;++i) types[i]=type(sig.args[i]);
        if (ffi_prep_cif(&cif,FFI_WIN64,sig.count,type(sig.result),types)!=FFI_OK) return false;
        closure=static_cast<ffi_closure*>(ffi_closure_alloc(sizeof(ffi_closure),&code));
        if (!closure) return false;
        if (code && ffi_prep_closure_loc(closure,&cif,entry,site,code)==FFI_OK) return true;
        ffi_closure_free(closure);
        closure=nullptr;
        return false;
    }
    // Like the published MinHook trampolines, live closures last until process
    // exit. Never free a reachable entry during CRT or another DLL's teardown.
};
inline bool allowed_frame(const NmbFrame& next,const NmbFrame& old,uint32_t permissions) noexcept {
    if (next.size!=old.size || next.post!=old.post || next.skipped>1 || next.skipped<old.skipped
        || std::memcmp(&next.layout,&old.layout,sizeof(old.layout))) return false;
    const auto& layout=old.layout;
    for (uint32_t i=0;i<NMB_MAX_ARGS;++i) if (next.args[i]!=old.args[i]) {
        if (i>=layout.count || old.post || !(permissions & NMB_EDIT_ARGS) ||
            layout.args[i]==NMB_POINTER || !FfiEntry::scalar(layout.args[i],next.args[i])) return false;
    }
    const bool veto=next.skipped!=old.skipped;
    if (veto && (old.post || !(permissions & NMB_SKIP) || layout.result==NMB_POINTER)) return false;
    if (next.has_result!=uint32_t(layout.result!=NMB_VOID && (next.skipped || old.post))) return false;
    if (next.result!=old.result && (!next.has_result || layout.result==NMB_POINTER ||
        (!veto && !(permissions & NMB_EDIT_RESULT)) || !FfiEntry::scalar(layout.result,next.result))) return false;
    return true;
}
}
