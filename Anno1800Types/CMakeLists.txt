cmake_minimum_required(VERSION 3.24)
project(Anno1800Types LANGUAGES CXX)
if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
endif()

add_library(Anno1800Types INTERFACE)
add_library(Anno1800Types::Anno1800Types ALIAS Anno1800Types)
target_compile_features(Anno1800Types INTERFACE cxx_std_17)
target_include_directories(Anno1800Types INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
install(FILES include/Anno1800Types/types.h include/Anno1800Types/catalog.h
    include/Anno1800Types/profiles.h README.md DESTINATION sdk/Anno1800Types COMPONENT NativeMods)

# The installed headers and an isolated checkout need no host or Python.
# In the full workspace a stale snapshot must stop the release.
if(NOT PROJECT_IS_TOP_LEVEL AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../NativeModBase/layouts")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_target(Anno1800TypesCheck ALL
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/catalog.py"
        VERBATIM)
    add_dependencies(Anno1800Types Anno1800TypesCheck)
endif()

if(BUILD_TESTING)
    add_executable(Anno1800TypesTests tests/views.cpp)
    target_link_libraries(Anno1800TypesTests PRIVATE Anno1800Types::Anno1800Types)
    if(MSVC)
        target_compile_options(Anno1800TypesTests PRIVATE /W4 /EHsc)
    endif()
    add_test(NAME anno1800_types_views COMMAND Anno1800TypesTests)
endif()
