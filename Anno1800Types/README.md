# Anno1800Types

Optional C++17 headers for borrowing an object with a build-specific layout. No DLL, host sources or link library are required. Add the source project with CMake and link Anno1800Types::Anno1800Types, or add the include directory to your compiler search path. For a packaged SDK, use sdk/ as the include root.

## Verified partial layouts

Use the same type on Ubisoft and Steam. Pass NativeModBase's actual `executable_sha256` unchanged. The shared layout accepts either verified hash and rejects unknown images. No storefront detection or global initialization is needed.

    #include <Anno1800Types/catalog.h>
    std::optional<std::uint32_t> read_guid(const void* ptr, const char* hash) {
        using Object = anno1800::catalog::GameObject;
        auto view = Object::layout.inspect(ptr, hash);
        if (!view) return std::nullopt;
        return view->read(Object::guid);
    }

The common names exist only for records verified with identical storage on both builds. For intentional restrictions use `catalog::ubisoft34203::GameObject` or `catalog::steam34201::GameObject`. These remain distinct types and reject the other hash. Use fields from the same type as the view.

In an SDK 4 callback with read access use `nmb::object<void>(*frame, 0)` for a verified first object argument. Supply the executable hash from the host. A function may expect an adjusted subobject. Check the pointer origin before selecting a view. Code that targets one profile must reject other hashes. Never substitute the other storefront's layout.

The catalog groups fields by observed receiver. For example, GameObject, CombatAttackable, ProductRecord, GameClock and RuntimeCondition refer to distinct bases. Names describe observations and can differ from original engine symbols. Vtable entries describe storage only. They do not establish a callable signature. Pointer fields return address-sized integers, and opaque blocks return byte arrays. A byte copy does not acquire object ownership.

**The extent is the smallest prefix covering these fields.** Do not use it to allocate, copy or traverse complete objects. A checked hash and bounds cannot prove live validity or grant write access. Verify lifetime and thread at the point of use. No write permission follows from a catalog entry.

## Paired profiles

The current Ubisoft 34203 and Steam 34201 profiles expose the same 422 partial views and 1177 fields. They keep separate type identities and hash checks. Code and table addresses differ. See Documentation/reverse-engineering/layout-parity.md in the Native repository for limits and examples.

## Maintaining the catalog

In the Native repository the integrated host reads `.offset` from these common types. Its standalone build projects the same `NativeModBase/layouts/*.def` records via offsets.h. The integrated NativeFixes build checks copied snapshot fields against `decltype(Object::state)::value_type` and corresponding field types. The compiled SDK example is in `examples/read_game_object.cpp` relative to the Native repository or combined SDK root. Additional research records live in `Anno1800Types/layouts/*.def`. If a field becomes a host dependency, move its definition to the shared set. Keep one record per interpretation. Store the exact owner, builds, offset, storage type and evidence. Use separate named views for different origins or incompatible builds. Keep observations, uncertainty and historical addresses in the native audits.

The paired audit stores evidence addresses and declaration fingerprints in tools/witnesses.tsv. A changed declaration in that set stops generation. Recheck the original receiver and the paired instructions before refreshing its fingerprint with catalog.fingerprint. Use Python 3.11+ with pefile, NumPy and Capstone to repeat the offline comparison. Routine generation requires only the standard library.

    python -B Anno1800Types/tools/layout_parity.py <Ubisoft.exe> <Steam.exe> --details

From the Native repository root run

    python -B Anno1800Types/tools/catalog.py --write
    python -B Anno1800Types/tools/catalog.py

Only the first command updates the portable snapshots `catalog.h` and `profiles.h`. Profile identities come from NativeModBase/profiles.h. The second command checks the snapshot without writing. Add `--index path/to/index.md` to export a searchable field list. The repository build with types enabled checks for stale headers before release. It cannot infer an undocumented change from prose. Review the matching record with every audit change.

Generated comments identify the primary chapter under Documentation/reverse-engineering or a host source. See the [public repository](https://github.com/Serpens66/Anno-1800-NativeModBase) for published evidence. A local checkout may contain newer findings. No generator, Python, sibling project or game installation is needed to compile a packaged header.

## Declaring custom fields

This example uses a synthetic buffer only.

    #include <Anno1800Types/types.h>
    struct Example;
    inline constexpr auto layout = anno1800::Layout<Example>::paired(8);
    inline constexpr anno1800::Field<Example, std::uint32_t> count{layout, 4};

    std::optional<std::uint32_t> inspect_count(const void* ptr, const char* hash) {
        auto view = layout.inspect(ptr, hash);
        if (!view) return std::nullopt;
        return view->read(count);
    }

    bool set_count(void* ptr, const char* hash, std::uint32_t value) {
        auto view = layout.edit(ptr, hash);
        return view && view->write(count, value);
    }

Use the actual host executable_sha256 as hash. Declare each layout once as inline constexpr and give each type a distinct tag. The single-profile constructor accepts a 64-digit lowercase SHA-256 literal. For a custom layout independently verified on both current profiles use `inline constexpr auto layout = anno1800::Layout<MyTag>::paired(verifiedExtent);`. Fields refer to that exact layout by identity. The extent is the verified accessible byte count from the borrowed address. Use fixed-width numeric fields. Keep custom declarations in your own mod or a shared header. New layouts require no host changes.

Only borrow a live pointer explicitly granted for this callback. Use inspect for read access. Use edit only with declared write access, verified ownership, synchronization and permission for that field. Never retain the view, address or references after the callback. Recheck lifetime before post callbacks, especially after destruction.

The checks reject null, profile mismatch, mixed layouts and out-of-bounds fields. They cannot check the actual allocation, dynamic type, ownership, page permissions, thread safety or lifetime. A wrong declaration can crash the process. Writes happen immediately without rollback or automatic conflict resolution. Prefer a shared host capability when available.
