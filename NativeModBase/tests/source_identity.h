#pragma once
/* Shared offline-test identity gate. Verify the entire source before mapping or
   executing any native instruction; entry bytes alone are insufficient. */
#include <Windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace nmb_test {
inline std::vector<unsigned char> ReadAll(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("cannot open executable fixture");
    const auto length = input.tellg();
    if (length <= 0 || static_cast<uint64_t>(length) > (std::numeric_limits<size_t>::max)())
        throw std::runtime_error("invalid fixture size");
    std::vector<unsigned char> bytes(static_cast<size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
        throw std::runtime_error("incomplete fixture read");
    return bytes;
}
inline std::string Sha256(const std::vector<unsigned char>& bytes) {
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &hash, nullptr, 0, nullptr, 0, 0) < 0)
        throw std::runtime_error("BCryptCreateHash failed");
    std::array<unsigned char, 32> digest{};
    bool ok = true;
    for (size_t offset = 0; offset < bytes.size();) {
        const auto count = static_cast<ULONG>((std::min)(bytes.size()-offset, size_t(65536)));
        if (BCryptHashData(hash, const_cast<PUCHAR>(bytes.data()+offset), count, 0) < 0) { ok=false; break; }
        offset += count;
    }
    ok = ok && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
    BCryptDestroyHash(hash);
    if (!ok) throw std::runtime_error("BCrypt digest failed");
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    for (const auto value : digest) { result.push_back(digits[value>>4]); result.push_back(digits[value&15]); }
    return result;
}
} // namespace nmb_test
