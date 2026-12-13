# Native: Anno 1800 shared native development

Native is the dedicated repository for Anno 1800 executable research, shared native hooks and native consumer modules.

- [NativeModBase](NativeModBase/README.md) owns audited interception and exposes a versioned C SDK. It is an independent host, not a component of NativeFixes.
- [NativeFixes](NativeFixes/README.md) is one optional consumer of that SDK. Other modules use the same host and capabilities without importing this consumer.
- [Documentation](Documentation/README.md) contains exact-build research, tools, contracts, safety rules, evidence and open problems.
- [Development instructions](AGENTS.md) apply throughout this repository.

Only exact recorded Ubisoft/Steam executable profiles are recognized. Static profile support and offline tests do not establish live gameplay, save or multiplayer acceptance. Developmental fix policies remain unfinished where documented.

This directory is a local repository prepared for separate publication. No public remote URL has been assigned or invented. After authorized publication, replace the short local related-project link in the former modding repository with the verified public repository URL.

## Build choices

From this repository root, build only the host:

    cmake -S NativeModBase -B Documentation/out/base-build -G "Visual Studio 17 2022" -A x64
    cmake --build Documentation/out/base-build --config Release

For optional consumer integration:

    cmake -S . -B Documentation/out/integration-build -G "Visual Studio 17 2022" -A x64 -DNATIVE_BUILD_FIXES=ON
    cmake --build Documentation/out/integration-build --config Release

Supply existing Python/MinHook source paths through the documented cache options when needed. Tests and staging are described in [NativeModBase's build guide](NativeModBase/README.md). Historical moved CMake caches are not new build directories.
