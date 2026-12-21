# Win64 MSVC only. Generate the configured public header and pre-process
# upstream's Intel syntax assembly in the build tree. No shell, Perl or NASM.
include(FetchContent)
FetchContent_Declare(libffi
    URL https://codeload.github.com/libffi/libffi/zip/refs/tags/v3.4.8
    URL_HASH SHA256=B3476D9F53EFAA0AE5FBF0C55FAA7281D0D902D984389255A4AA97591B9A6904
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(libffi)

function(nmb_configure_ffi)
    set(VERSION 3.4.8)
    set(TARGET X86_WIN64)
    set(HAVE_LONG_DOUBLE 0) # MSVC uses the double representation.
    set(FFI_EXEC_TRAMPOLINE_TABLE 0)
    set(gen "${libffi_BINARY_DIR}/include")
    set(src "${libffi_SOURCE_DIR}")
    set(x86 "${src}/src/x86")
    configure_file("${src}/include/ffi.h.in" "${gen}/ffi.h" @ONLY)
    configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/fficonfig.h.in" "${gen}/fficonfig.h" @ONLY)

    set(asm "${libffi_BINARY_DIR}/win64_intel.asm")
    add_custom_command(OUTPUT "${asm}"
        COMMAND "${CMAKE_C_COMPILER}" /nologo /EP /P /TC "/Fi${asm}"
            "/I${gen}" "/I${src}/include" "/I${x86}" "${x86}/win64_intel.S"
        DEPENDS "${x86}/win64_intel.S" "${gen}/ffi.h" "${gen}/fficonfig.h"
            "${src}/include/ffi_cfi.h" "${x86}/asmnames.h" "${x86}/ffitarget.h"
        VERBATIM)
    add_library(nmb_ffi STATIC "${asm}" "${x86}/ffiw64.c"
        "${src}/src/prep_cif.c" "${src}/src/types.c" "${src}/src/closures.c" "${src}/src/tramp.c")
    target_include_directories(nmb_ffi PUBLIC "${gen}" "${x86}" PRIVATE "${src}/include")
    target_compile_definitions(nmb_ffi PUBLIC FFI_STATIC_BUILD PRIVATE _CRT_SECURE_NO_WARNINGS)
endfunction()
nmb_configure_ffi()
