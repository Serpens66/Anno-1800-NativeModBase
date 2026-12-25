cmake_minimum_required(VERSION 3.24)
project(HelloNative VERSION 1.0 LANGUAGES CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Anno 1800 modules require MSVC x64.")
endif()
# Folder that contains module_api.h
set(NATIVE_MOD_BASE_SDK "${CMAKE_CURRENT_SOURCE_DIR}/../../NativeModBase" CACHE PATH "NativeModBase SDK headers")
add_library(HelloNative MODULE hello.cpp)
# mod.io refuses archives with .dll files. An ASI file is the same format.
set_target_properties(HelloNative PROPERTIES SUFFIX ".asi")
target_compile_features(HelloNative PRIVATE cxx_std_20)
target_compile_options(HelloNative PRIVATE /W4 /EHsc /utf-8)
target_compile_definitions(HelloNative PRIVATE HELLO_VERSION="${PROJECT_VERSION}" WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(HelloNative PRIVATE "${NATIVE_MOD_BASE_SDK}")
# No Visual C++ runtime needed on the player's computer
set_property(TARGET HelloNative PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# cmake --install <build> --config Release --component HelloNativeMod --prefix <folder>
configure_file(modinfo.json.in modinfo.json @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/modinfo.json" DESTINATION HelloNative COMPONENT HelloNativeMod)
install(TARGETS HelloNative LIBRARY DESTINATION HelloNative/NativeModBase/modules COMPONENT HelloNativeMod)
install(FILES HelloNative.ini DESTINATION HelloNative/NativeModBase/modules COMPONENT HelloNativeMod)
