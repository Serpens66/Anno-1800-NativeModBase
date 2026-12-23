cmake_minimum_required(VERSION 3.24)
project(NativeModBase LANGUAGES C CXX ASM_MASM)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR NOT CMAKE_VS_PLATFORM_NAME STREQUAL "x64")
    message(FATAL_ERROR "Use the Visual Studio generator with -A x64.")
endif()

include(FetchContent)
include(cmake/libffi.cmake)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(BUILD_SHARED_LIBS OFF)
FetchContent_Declare(minhook
    URL https://codeload.github.com/TsudaKageyu/minhook/zip/c3fcafdc10146beb5919319d0683e44e3c30d537
    URL_HASH SHA256=cdcb160f734d81bd4d235dfea79e3f5a661c8ef0ab74fa814272aa5449069034
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(minhook)

# Keep the verified upstream tree untouched. Build a hash-pinned, reviewed copy
# with checked thread/protection failure paths instead of assuming upstream's
# successful return proves that every thread operation succeeded.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(NMB_HARDENED_HOOK "${CMAKE_CURRENT_BINARY_DIR}/minhook_hardened.c")
execute_process(COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/harden_minhook.py"
    "${minhook_SOURCE_DIR}/src/hook.c" "${NMB_HARDENED_HOOK}"
    COMMAND_ERROR_IS_FATAL ANY)
get_target_property(NMB_MINHOOK_SOURCES minhook SOURCES)
list(FILTER NMB_MINHOOK_SOURCES EXCLUDE REGEX "(^|/)hook\\.c$")
list(APPEND NMB_MINHOOK_SOURCES "${NMB_HARDENED_HOOK}")
set_property(TARGET minhook PROPERTY SOURCES "${NMB_MINHOOK_SOURCES}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS cmake/harden_minhook.py)

# The game ships MSVCP140 14.23. Its lock routine requires runtime
# initialization even for an uncontended mutex (MSVC 14.41 default faults).
add_compile_definitions($<$<COMPILE_LANGUAGE:CXX>:_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR>)

add_library(NativeModBase MODULE host.cpp hooks.asm blueprint_hooks.cpp combat_hooks.cpp notify_hooks.cpp module_parent_hooks.cpp)
target_compile_features(NativeModBase PRIVATE cxx_std_20)
target_compile_options(NativeModBase PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
target_compile_definitions(NativeModBase PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(NativeModBase PRIVATE minhook bcrypt nmb_ffi)
set_target_properties(NativeModBase PROPERTIES SUFFIX ".asi")

# Built only by explicit request. Never install this in the normal package.
add_library(NativeModBaseOreTrace MODULE EXCLUDE_FROM_ALL host.cpp hooks.asm blueprint_hooks.cpp combat_hooks.cpp notify_hooks.cpp module_parent_hooks.cpp)
target_compile_features(NativeModBaseOreTrace PRIVATE cxx_std_20)
target_compile_options(NativeModBaseOreTrace PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
target_compile_definitions(NativeModBaseOreTrace PRIVATE NMB_ORE_TRACE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(NativeModBaseOreTrace PRIVATE minhook bcrypt nmb_ffi)
set_target_properties(NativeModBaseOreTrace PROPERTIES SUFFIX ".asi")

install(TARGETS NativeModBase RUNTIME DESTINATION scripts COMPONENT NativeMods LIBRARY DESTINATION scripts COMPONENT NativeMods)
install(FILES "${minhook_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses RENAME MinHook.txt COMPONENT NativeMods)
install(FILES docs/shared-hooks.md docs/session-data.md DESTINATION docs COMPONENT NativeMods)
install(FILES package-readme.md DESTINATION . RENAME README.md COMPONENT NativeMods)
install(FILES "${libffi_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME libffi.txt COMPONENT NativeMods)
install(FILES api.h typed_hook.h module_api.h blueprint_api.h combat_api.h notify_api.h slot_api.h save_data_api.h session_data_api.h module_parent_api.h DESTINATION sdk/NativeModBase COMPONENT NativeMods)

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests/shared)
    add_executable(NmbArchitectureTests tests/architecture.cpp)
    target_compile_features(NmbArchitectureTests PRIVATE cxx_std_20)
    target_compile_options(NmbArchitectureTests PRIVATE /W4 /EHsc)
    add_test(NAME independent_hook_architecture COMMAND NmbArchitectureTests)
    add_library(NmbClaimFixture MODULE tests/fixtures/claim.cpp)
    target_include_directories(NmbClaimFixture PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(NmbClaimFixture PRIVATE cxx_std_20)
    add_executable(NmbHostClaimTests tests/host_claim.cpp)
    target_compile_features(NmbHostClaimTests PRIVATE cxx_std_20)
    target_compile_options(NmbHostClaimTests PRIVATE /W4 /EHsc)
    add_dependencies(NmbHostClaimTests NmbClaimFixture)
    add_test(NAME process_host_ownership COMMAND NmbHostClaimTests "$<TARGET_FILE:NmbClaimFixture>")
    add_executable(NmbPolicyTests tests/policies.cpp)
    target_compile_features(NmbPolicyTests PRIVATE cxx_std_20)
    target_include_directories(NmbPolicyTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(NmbPolicyTests PRIVATE /W4 /EHsc)
    add_test(NAME policy_composition COMMAND NmbPolicyTests)
    add_executable(NmbFireAdapterTests tests/fire_adapters.cpp)
    target_compile_features(NmbFireAdapterTests PRIVATE cxx_std_20)
    target_compile_options(NmbFireAdapterTests PRIVATE /W4 /EHsc)
    target_compile_definitions(NmbFireAdapterTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(NmbFireAdapterTests PRIVATE minhook bcrypt)
    add_test(NAME fire_adapters COMMAND NmbFireAdapterTests)
    add_executable(NmbBlueprintAdapterTests tests/blueprint_adapters.cpp)
    target_compile_features(NmbBlueprintAdapterTests PRIVATE cxx_std_20)
    target_compile_options(NmbBlueprintAdapterTests PRIVATE /W4 /EHsc)
    target_compile_definitions(NmbBlueprintAdapterTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(NmbBlueprintAdapterTests PRIVATE minhook bcrypt)
    add_test(NAME blueprint_adapters COMMAND NmbBlueprintAdapterTests)
    add_executable(NmbCombatTests tests/combat.cpp)
    target_compile_features(NmbCombatTests PRIVATE cxx_std_20)
    target_include_directories(NmbCombatTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(NmbCombatTests PRIVATE /W4 /EHsc)
    add_test(NAME combat_ownership COMMAND NmbCombatTests)
    add_executable(NmbMinHookFailureTests tests/minhook_failures.c)
    target_compile_definitions(NmbMinHookFailureTests PRIVATE NMB_HOOK_SOURCE="${NMB_HARDENED_HOOK}")
    target_link_libraries(NmbMinHookFailureTests PRIVATE minhook)
    target_include_directories(NmbMinHookFailureTests PRIVATE "${minhook_SOURCE_DIR}/src")
    add_test(NAME minhook_failure_paths COMMAND NmbMinHookFailureTests)
    add_executable(NmbSlotOreStateTests tests/slot_ore_state.cpp)
    target_compile_features(NmbSlotOreStateTests PRIVATE cxx_std_20)
    target_include_directories(NmbSlotOreStateTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(NmbSlotOreStateTests PRIVATE /W4 /EHsc)
    add_test(NAME dlc_slot_ore_state COMMAND NmbSlotOreStateTests)
    add_executable(NmbSaveDataCodecTests tests/save_data_codec.cpp)
    target_compile_features(NmbSaveDataCodecTests PRIVATE cxx_std_20)
    target_compile_options(NmbSaveDataCodecTests PRIVATE /W4 /EHsc)
    add_test(NAME save_data_codec COMMAND NmbSaveDataCodecTests)
    add_executable(NmbSaveDataProviderTests tests/save_data_provider.cpp)
    target_compile_features(NmbSaveDataProviderTests PRIVATE cxx_std_20)
    target_compile_options(NmbSaveDataProviderTests PRIVATE /W4 /EHsc)
    add_test(NAME save_data_provider COMMAND NmbSaveDataProviderTests)
    add_executable(NmbNotifyPolicyTests tests/notify_policy.cpp)
    target_compile_features(NmbNotifyPolicyTests PRIVATE cxx_std_20)
    target_compile_options(NmbNotifyPolicyTests PRIVATE /W4 /EHsc)
    add_test(NAME notify_layout COMMAND NmbNotifyPolicyTests)
    add_executable(NmbNotifyNativeTests tests/notify_native.cpp)
    target_compile_features(NmbNotifyNativeTests PRIVATE cxx_std_20)
    target_compile_options(NmbNotifyNativeTests PRIVATE /W4 /EHsc)
    target_link_libraries(NmbNotifyNativeTests PRIVATE bcrypt)
    add_executable(NmbSlotOreNativeTests tests/slot_ore_native.cpp)
    target_compile_features(NmbSlotOreNativeTests PRIVATE cxx_std_20)
    target_compile_options(NmbSlotOreNativeTests PRIVATE /W4 /EHsc)
    target_link_libraries(NmbSlotOreNativeTests PRIVATE bcrypt minhook)
    target_compile_definitions(NmbSlotOreNativeTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    add_executable(NmbSlotOreModeTests tests/slot_ore_mode.cpp)
    target_compile_features(NmbSlotOreModeTests PRIVATE cxx_std_20)
    target_compile_options(NmbSlotOreModeTests PRIVATE /W4 /EHsc)
    target_link_libraries(NmbSlotOreModeTests PRIVATE bcrypt minhook)
    target_compile_definitions(NmbSlotOreModeTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    add_executable(NmbSlotTraceTests tests/slot_ore_native.cpp)
    target_compile_features(NmbSlotTraceTests PRIVATE cxx_std_20)
    target_compile_options(NmbSlotTraceTests PRIVATE /W4 /EHsc)
    target_link_libraries(NmbSlotTraceTests PRIVATE bcrypt minhook)
    target_compile_definitions(NmbSlotTraceTests PRIVATE NMB_TRACE_TEST WIN32_LEAN_AND_MEAN NOMINMAX)
    add_executable(NmbProfilePreflight tests/profile_preflight.cpp blueprint_hooks.cpp combat_hooks.cpp notify_hooks.cpp module_parent_hooks.cpp)
    target_compile_features(NmbProfilePreflight PRIVATE cxx_std_20)
    target_compile_options(NmbProfilePreflight PRIVATE /W4 /EHsc)
    target_compile_definitions(NmbProfilePreflight PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(NmbProfilePreflight PRIVATE minhook bcrypt)
    add_executable(NmbModuleParentTests tests/module_parent.cpp module_parent_hooks.cpp)
    target_compile_features(NmbModuleParentTests PRIVATE cxx_std_20)
    target_compile_options(NmbModuleParentTests PRIVATE /W4 /EHsc)
    target_compile_definitions(NmbModuleParentTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(NmbModuleParentTests PRIVATE minhook bcrypt)
    set(NMB_FIXTURE_NAMES save_client allow deny partial retry duplicate_id duplicate_registration wrong_abi
        missing_export throw_init invalid_vote throw_policy legacy_observer legacy_collision)
    foreach(fixture IN LISTS NMB_FIXTURE_NAMES)
        add_library(NmbFixture_${fixture} MODULE "tests/fixtures/${fixture}.cpp")
        target_compile_features(NmbFixture_${fixture} PRIVATE cxx_std_20)
        target_compile_options(NmbFixture_${fixture} PRIVATE /W4 /EHsc)
        target_include_directories(NmbFixture_${fixture} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        set_target_properties(NmbFixture_${fixture} PROPERTIES OUTPUT_NAME "${fixture}"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fixtures/$<CONFIG>")
        list(APPEND NMB_FIXTURE_TARGETS NmbFixture_${fixture})
    endforeach()
    add_executable(NmbHostModuleTests tests/host_modules.cpp hooks.asm blueprint_hooks.cpp combat_hooks.cpp notify_hooks.cpp module_parent_hooks.cpp)
    target_compile_features(NmbHostModuleTests PRIVATE cxx_std_20)
    target_compile_options(NmbHostModuleTests PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4> $<$<COMPILE_LANGUAGE:CXX>:/EHsc>)
    target_compile_definitions(NmbHostModuleTests PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(NmbHostModuleTests PRIVATE minhook bcrypt nmb_ffi)
    add_dependencies(NmbHostModuleTests ${NMB_FIXTURE_TARGETS})
    add_test(NAME module_loading_and_composition COMMAND NmbHostModuleTests
        "$<TARGET_FILE_DIR:NmbFixture_allow>")

    set(NMB_UBISOFT_EXE "" CACHE FILEPATH "Audited Ubisoft executable for offline tests")
    set(NMB_STEAM_EXE "" CACHE FILEPATH "Audited Steam executable for offline tests")
    if(NMB_UBISOFT_EXE AND NMB_STEAM_EXE)
        add_test(NAME notify_original_ubisoft COMMAND NmbNotifyNativeTests "${NMB_UBISOFT_EXE}" ubisoft)
        add_test(NAME notify_original_steam COMMAND NmbNotifyNativeTests "${NMB_STEAM_EXE}" steam)
        add_test(NAME dlc_slot_codec_ubisoft COMMAND NmbSlotOreNativeTests "${NMB_UBISOFT_EXE}" ubisoft)
        add_test(NAME dlc_slot_codec_steam COMMAND NmbSlotOreNativeTests "${NMB_STEAM_EXE}" steam)
        foreach(profile IN ITEMS ubisoft steam)
            string(TOUPPER "${profile}" store)
            add_test(NAME module_parent_${profile} COMMAND NmbModuleParentTests "${NMB_${store}_EXE}" "${profile}")
            add_test(NAME dlc_mode_${profile} COMMAND NmbSlotOreModeTests "${NMB_${store}_EXE}" "${profile}")
            add_test(NAME dlc_trace_${profile} COMMAND "${Python3_EXECUTABLE}" -B
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_ore_trace.py" "$<TARGET_FILE:NmbSlotTraceTests>"
                "${NMB_${store}_EXE}" "${profile}" "${CMAKE_CURRENT_BINARY_DIR}")
        endforeach()
        add_test(NAME dlc_trace_pump COMMAND NmbSlotTraceTests --pump "${CMAKE_CURRENT_BINARY_DIR}")
        add_test(NAME both_profile_preflights COMMAND NmbProfilePreflight "${NMB_UBISOFT_EXE}" "${NMB_STEAM_EXE}")
    endif()
endif()

# The named distribution path runs the complete configured suite first. A raw
# developer install is not evidence that the offline release gates passed.
if(BUILD_TESTING AND NMB_UBISOFT_EXE AND NMB_STEAM_EXE)
    add_custom_target(native_release
        COMMAND "${CMAKE_CTEST_COMMAND}" -C "$<CONFIG>" --output-on-failure
        COMMAND "${CMAKE_COMMAND}" "-DNMB_BUILD_DIR=${CMAKE_BINARY_DIR}" "-DNMB_CONFIG=$<CONFIG>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/stage_package.cmake"
        DEPENDS NativeModBase NmbGenericProof NmbSharedProof NmbPolicyTests NmbCombatTests NmbArchitectureTests NmbHostClaimTests
            NmbMinHookFailureTests NmbSlotOreStateTests NmbSlotOreNativeTests NmbSlotOreModeTests NmbSlotTraceTests NmbNotifyPolicyTests NmbNotifyNativeTests NmbProfilePreflight NmbBlueprintAdapterTests NmbFireAdapterTests
            NmbHostModuleTests NmbSaveDataCodecTests NmbSaveDataProviderTests NmbModuleParentTests ${NMB_FIXTURE_TARGETS}
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}" USES_TERMINAL)
else()
    add_custom_target(native_release
        COMMAND "${CMAKE_COMMAND}" -E echo "Release requires BUILD_TESTING and both audited executable inputs."
        COMMAND "${CMAKE_COMMAND}" -E false)
endif()
