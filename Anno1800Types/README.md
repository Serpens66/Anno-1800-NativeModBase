# Anno1800Types

Optional C++17 headers for borrowing an object with a build-specific layout. No DLL, host sources or link library are required. Add the source project with CMake and link Anno1800Types::Anno1800Types, or add the include directory to your compiler search path. For a packaged SDK, use sdk/ as the include root.

The example uses a synthetic buffer only. The profile hashes mirror NativeModBase/profiles.h for exact selection. They do not establish any game field or object size.

    #include <Anno1800Types/types.h>
    struct Example;
    inline constexpr anno1800::Layout<Example> layout{anno1800::profiles::ubisoft34203, 8};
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

Use the actual host executable_sha256 as hash. Declare each layout once as inline constexpr and give each type a distinct tag. Layout accepts a 64-digit lowercase SHA-256 literal. Fields refer to that exact layout by identity. The extent is the verified accessible byte count from the borrowed address. Use fixed-width numeric fields. Keep custom declarations in your own mod or a shared header. New layouts require no host changes.

Only borrow a live pointer explicitly granted for this callback. Use inspect for read access. Use edit only with declared write access, verified ownership, synchronization and permission for that field. Never retain the view, address or references after the callback. Recheck lifetime before post callbacks, especially after destruction.

The checks reject null, profile mismatch, mixed layouts and out-of-bounds fields. They cannot check the actual allocation, dynamic type, ownership, page permissions, thread safety or lifetime. A wrong declaration can crash the process. Writes happen immediately without rollback or automatic conflict resolution. Prefer a shared host capability when available.
