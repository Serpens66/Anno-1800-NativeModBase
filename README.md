# Native: Anno 1800 shared native development

Native is the dedicated repository for Anno 1800 executable research, shared native hooks and native consumer modules.  
Currently written with help of AI agents and based on my personal setup.  

- [ASI Loader](ASILoader/README.md) ([Deutsch](ASILoader/README_DE.md)) explains how to install the shared loader once and add standalone ASI mods or NativeModBase.
- [NativeModBase](NativeModBase/README.md) owns audited interception and exposes a versioned C SDK. It is an independent host, not a component of NativeFixes.
- [Anno1800Types](Anno1800Types/README.md) provides shared C++17 game layouts for both supported images. The [compiled example](examples/read_game_object.cpp) reads a GUID using the host hash and a borrowed pointer.
- [Native modules in ordinary mods](NativeModBase/docs/native-mod-guide.md) explains how to ship a module with a mod from mod.io, with a [complete example](examples/native_mod/hello.cpp).
- [NativeFixes](NativeFixes/README.md) is one optional consumer of that SDK. Other modules use the same host and capabilities without importing this consumer.
- [NativeUiExtensions](NativeUiExtensions/README.md) is an optional consumer for infotips and the PC ship list. It is built separately. Tested in single player on Ubisoft, not on Steam or in multiplayer.
- [LuaExtension](LuaExtension/README.md) (German) is an optional consumer that adds functions and events to the game's Lua. It is built separately with its own `build.cmd`. Tested on Ubisoft in single player and with two computers, not on Steam.
- [LuaToolsNative](LuaToolsNative/shared_LuaLight_Native/README.md) contains ordinary Lua tool mods that build on LuaExtension.
- [Documentation](Documentation/README.md) contains exact-build research, tools, contracts, safety rules, evidence and open problems.
- [Development instructions](AGENTS.md) apply throughout this repository.

Only exact recorded Ubisoft/Steam executable profiles are recognized. Static profile support and offline tests do not establish live gameplay, save or multiplayer acceptance. Developmental fix policies remain unfinished where documented.

Public source: [Anno-1800-NativeModBase](https://github.com/Serpens66/Anno-1800-NativeModBase). The [public repository and reference map](Documentation/reference/public-repositories.md) helps readers resolve workspace references without a sibling checkout. Ordinary XML/Lua/resource guides are maintained in [SharedMods](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/README.md).

## Starting a new development chat

Read [AGENTS.md](AGENTS.md) first, especially its required host/consumer boundaries and applicable regression checks. NativeModBase stays independent of every consumer; one host owns shared hooks, capabilities fail independently, and subscriber data/decisions follow explicit isolation and composition contracts. The [architecture review](Documentation/reverse-engineering/native-host-independence.md) explains the defects these rules prevent and their remaining limits.

Suggested opening instruction:

> Read the repository-root AGENTS.md, Documentation/README.md, coverage/discrepancy registers and affected directory instructions before changing code. Preserve the host/consumer boundaries for all consumers, including unrelated mods. Use existing relevant architecture tests and report evidence separately from game/save/multiplayer acceptance. Complete exact-build feature audits before game-dependent decisions.

## Build choices

From this repository root, build only the host:

    cmake -S NativeModBase -B Documentation/out/base-build -G "Visual Studio 17 2022" -A x64
    cmake --build Documentation/out/base-build --config Release

For optional consumer integration:

    cmake -S . -B Documentation/out/integration-build -G "Visual Studio 17 2022" -A x64 -DNATIVE_BUILD_FIXES=ON
    cmake --build Documentation/out/integration-build --config Release

Supply existing Python/MinHook source paths through the documented cache options when needed. Tests and staging are described in [NativeModBase's build guide](NativeModBase/README.md). Historical moved CMake caches are not new build directories.

## Credits

- Vad1m for sharing is AI Agent tools and current progress.