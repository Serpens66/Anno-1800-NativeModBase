#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <type_traits>

// No host dependency. Callers must establish lifetime, extent, synchronization
// and permission before borrowing any object, including a non-null "this".
namespace anno1800 {
namespace profiles {
inline constexpr char ubisoft34203[] = "b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535";
inline constexpr char steam34201[] = "c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7";
}

template<class Tag> class Layout;

template<class Tag, class T> struct Field {
    static_assert(std::is_same_v<T, std::remove_cv_t<T>> &&
        ((std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) ||
         std::is_same_v<T, float> || std::is_same_v<T, double>),
        "Use unqualified numeric storage types and explicit widths");
    const Layout<Tag>& layout;
    std::size_t offset;
};

template<class Tag, bool Mutable> class View {
    friend class Layout<Tag>;
    using Bytes = std::conditional_t<Mutable, std::byte*, const std::byte*>;
    Bytes data_;
    const Layout<Tag>* layout_;
    constexpr View(Bytes data, const Layout<Tag>* layout) noexcept : data_(data), layout_(layout) {}

    template<class T> bool contains(Field<Tag,T> field) const noexcept {
        return &field.layout == layout_ && field.offset <= layout_->extent &&
            sizeof(T) <= layout_->extent - field.offset;
    }

public:
    // memcpy also handles unaligned fields without overlaying a C++ object.
    template<class T> [[nodiscard]] std::optional<T> read(Field<Tag,T> field) const noexcept {
        if (!contains(field)) return std::nullopt;
        T value;
        std::memcpy(&value, data_ + field.offset, sizeof value);
        return value;
    }
    template<class T, std::enable_if_t<Mutable && std::is_arithmetic_v<T>, int> = 0>
    [[nodiscard]] bool write(Field<Tag,T> field, T value) const noexcept {
        if (!contains(field)) return false;
        std::memcpy(data_ + field.offset, &value, sizeof value);
        return true;
    }
};

// One stable descriptor per audited type and build. Identity is deliberate:
// fields from a different interpretation of the same build must not mix.
template<class Tag> class Layout {
    char digest_[64]{};
    bool valid_ = true;

    bool accepts(const void* ptr, const char* actual) const noexcept {
        if (!valid_ || !ptr || !actual || !extent) return false;
        for (std::size_t i = 0; i < sizeof digest_; ++i)
            if (actual[i] != digest_[i]) return false;
        return actual[64] == 0 && extent - 1 <=
            (std::numeric_limits<std::uintptr_t>::max)() - reinterpret_cast<std::uintptr_t>(ptr);
    }
public:
    const std::size_t extent;

    constexpr Layout(const char (&sha256)[65], std::size_t bytes) noexcept : extent(bytes) {
        for (std::size_t i = 0; i < sizeof digest_; ++i) {
            const char c = sha256[i];
            digest_[i] = c;
            if (!(('0' <= c && c <= '9') || ('a' <= c && c <= 'f'))) valid_ = false;
        }
        if (sha256[64]) valid_ = false;
    }

    [[nodiscard]] std::optional<View<Tag,false>> inspect(const void* object, const char* sha256) const & noexcept {
        if (!accepts(object, sha256)) return std::nullopt;
        return View<Tag,false>{static_cast<const std::byte*>(object), this};
    }
    [[nodiscard]] std::optional<View<Tag,true>> edit(void* object, const char* sha256) const & noexcept {
        if (!accepts(object, sha256)) return std::nullopt;
        return View<Tag,true>{static_cast<std::byte*>(object), this};
    }
    void inspect(const void*, const char*) const && = delete;
    void edit(void*, const char*) const && = delete;
};
} // namespace anno1800
