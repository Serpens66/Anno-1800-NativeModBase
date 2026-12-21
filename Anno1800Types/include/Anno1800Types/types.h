#pragma once
#include "profiles.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <type_traits>

// No host dependency. Callers must establish lifetime, extent, synchronization
// and permission before borrowing any object, including a non-null "this".
namespace anno1800 {
namespace detail {
template<class T> struct byte_span : std::false_type {};
template<std::size_t N> struct byte_span<std::array<std::byte,N>> : std::true_type {};
}

template<class Tag> class Layout;

template<class Tag, class T> struct Field {
    static_assert(std::is_same_v<T, std::remove_cv_t<T>> &&
        ((std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) ||
         std::is_same_v<T, float> || std::is_same_v<T, double> || detail::byte_span<T>::value),
        "Use fixed-width numbers or byte arrays");
    using value_type = T;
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

// One stable descriptor per audited type and profile set. Identity is deliberate:
// fields from a different interpretation of the same build must not mix.
template<class Tag> class Layout {
    char digest_[64]{};
    bool valid_ = true;
    bool paired_ = false;

    bool accepts(const void* ptr, const char* actual) const noexcept {
        if (!valid_ || !ptr || !actual || !extent) return false;
        const bool primary = std::strncmp(actual, digest_, sizeof digest_) == 0 && actual[64] == 0;
        if (!primary && !(paired_ && std::strncmp(actual, profiles::steam34201, 65) == 0))
            return false;
        return extent - 1 <=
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

    // Opt in only when the exact same receiver and fields were audited on both builds.
    static constexpr Layout paired(std::size_t bytes) noexcept {
        Layout result{profiles::ubisoft34203, bytes};
        result.paired_ = true;
        return result;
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
