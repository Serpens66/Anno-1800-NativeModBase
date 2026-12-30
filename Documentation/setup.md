# Native setup

Get the source from the [public repository](https://github.com/Serpens66/Anno-1800-NativeModBase) or clone it with `git clone https://github.com/Serpens66/Anno-1800-NativeModBase.git`. No surrounding workspace checkout is required. See the [public reference map](reference/public-repositories.md) for related sources.

Copy local.example.json to ignored local.json. Supply your own gamePath and extracted vanillaPath, outputPath and the existing Python/tool paths. Relative values resolve against that configuration file. Never commit game binaries, personal configuration, saves or databases.

Use a separate safe `outputPath` for fresh binaries, indexes and reports. The repository's `ModDrafts/_tool-output/` and `ModDrafts/_tool-work/` are ignored and intended for these outputs. Retained Steam EXE/DLL entries live in nativeReferences; see [reference identities](reverse-engineering/local-references.md). Unknown images do not inherit another profile's addresses. The Ubisoft baseline and Steam comparison have separate evidence scopes.

Native Python queries use the standard library; PE/disassembly operations additionally need existing pefile and Capstone. Optional decompiler commands use an installed compatible Rizin/Sleigh toolchain. Consult the user's central tool catalogue before downloading or installing anything. Reuse an existing verified MinHook source via FETCHCONTENT_SOURCE_DIR_MINHOOK for offline CMake builds.

Use MSVC x64, Windows SDK, CMake and Python for NativeModBase. Configure a new build under out/ after relocation. The host builds independently of NativeFixes; optional repository integration tests can build consumers separately. No configure/build/staging command authorizes game installation.

Run the read-only [documentation/tool checks](tools/README.md). Local config and historical source aliases resolve retained inputs; they do not recreate deleted original distribution trees.
