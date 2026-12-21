#pragma once
#include "layouts/offsets.h"

// Private diagnostic build only. A single background consumer appends
// complete rows. Hooks never wait for it or write to the filesystem.
#include <Windows.h>
#include <bcrypt.h>
#include <intrin.h>
#include <atomic>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>

namespace nmb::trace {
namespace off = anno1800::game;
using Word = uint64_t;
struct Fields { Word a{}, b{}, c{}, d{}, e{}, f{}; };
struct Row {
    Word time, parent, epoch, caller, context;
    DWORD thread, errors;
    const char* event;
    Fields values;
};
struct Cell {
    Row row{};
    std::atomic<bool> ready{false};
};
constexpr size_t capacity = 65536;
inline Cell cells[capacity]{};
inline std::atomic<Word> reserved{}, dropped{}, epoch{};
inline std::atomic<bool> failed{}, excluded{};
inline Word drained{}, salt{}, image{}, imageSize{};
#ifdef NMB_TRACE_TEST
inline constexpr const char* evidence = "fixture";
inline std::atomic<Word> reported{};
#else
inline constexpr const char* evidence = "diagnostic";
#endif
inline HANDLE output = INVALID_HANDLE_VALUE;
inline thread_local Word parent{};
static_assert(std::atomic<Word>::is_always_lock_free);

inline Word now() noexcept {
    FILETIME time;
    GetSystemTimePreciseAsFileTime(&time);
    return (Word(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}
// Stable only within one process. Do not retain native addresses in rows.
inline Word token(Word address) noexcept {
    if (!address) return 0;
    Word x = address ^ salt;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return x ^ (x >> 31);
}
inline Word tag(const void* address) noexcept { return token(reinterpret_cast<Word>(address)); }
inline Word rva(const void* pc) noexcept {
    const Word offset = reinterpret_cast<Word>(pc) - image;
    return offset < imageSize ? offset : 0;
}

struct Probe {
    DWORD errors{};
    template<class T = Word> T get(Word base, size_t offset, DWORD bit = 1) noexcept {
        T result{};
        SIZE_T bytes{};
        if (!base || base > UINTPTR_MAX - offset - sizeof(T) ||
            !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(base + offset),
                               &result, sizeof result, &bytes) || bytes != sizeof result) {
            errors |= bit;
            return {};
        }
        return result;
    }
    template<class T = Word> T get(const void* base, size_t offset, DWORD bit = 1) noexcept {
        return get<T>(reinterpret_cast<Word>(base), offset, bit);
    }
    Word tls() noexcept {
        // Main image static TLS index zero is verified during preflight.
        const auto block = get(__readgsqword(0x58), 0, 2);
        const auto context = get(block, off::GameThreadBlock::context.offset, 2);
        return context > 1 ? token(context) : 0;
    }
    Word emit(const char* type, Fields fields = {}, Word caller = 0, bool withContext = false) noexcept {
        const auto i = reserved.fetch_add(1, std::memory_order_relaxed);
        if (i >= capacity) { dropped.fetch_add(1, std::memory_order_relaxed); return 0; }
        const Word ctx = withContext ? tls() : 0;
        cells[i].row = {now(),parent,epoch.load(),caller,ctx,GetCurrentThreadId(),errors,type,fields};
        cells[i].ready.store(true, std::memory_order_release);
        return i + 1;
    }
};
struct Frame {
    const Word previous = parent;
    explicit Frame(Word id) noexcept { parent = id; }
    ~Frame() { parent = previous; }
    Frame(const Frame&) = delete;
};
inline bool writeLine(const char* data, int length) noexcept {
    DWORD written{};
    if (length <= 0 || !WriteFile(output, data, static_cast<DWORD>(length), &written, nullptr)
        || written != static_cast<DWORD>(length)) {
        failed.store(true);
        OutputDebugStringW(L"NativeModBase: ore trace output failed");
        return false;
    }
    return true;
}
inline bool drain() noexcept {
    char line[512];
    while (drained < capacity && cells[drained].ready.load(std::memory_order_acquire)) {
        const auto& row = cells[drained].row;
        const auto& v = row.values;
        const int length = sprintf_s(line,
            "%llu,%llu,%lu,%s,%llu,%llu,%llx,%llx,%lu,%llx,%llx,%llx,%llx,%llx,%llx\r\n",
            drained+1, row.time, row.thread, row.event, row.parent, row.epoch, row.caller,
            row.context, row.errors, v.a, v.b, v.c, v.d, v.e, v.f);
        if (!writeLine(line,length)) return false;
        ++drained;
    }
    return true;
}
inline DWORD WINAPI pump(void*) noexcept {
    unsigned cycle = 0;
    for (;;) {
        Sleep(250);
        if (!drain()) return 1;
        if (++cycle % 20 == 0 || dropped.load()) {
            char line[160];
            const auto loss = dropped.load();
            if (!writeLine(line,sprintf_s(line,"#status,%llu,%llu,%llu,%llu\r\n",
                    now(),drained,reserved.load(),loss))) return 1;
#ifdef NMB_TRACE_TEST
            reported.store(drained);
#endif
            if (loss) { failed.store(true); return 1; }
        }
    }
}
inline bool openLog(const std::filesystem::path& directory, const char* profile,
                    const char* hash, bool background) {
    if (BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&salt),sizeof salt,
                        BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0 || !salt) return false;
    const auto pid = GetCurrentProcessId();
    FILETIME creation{}, end{}, kernel{}, user{};
    if (!GetProcessTimes(GetCurrentProcess(), &creation, &end, &kernel, &user)) return false;
    const auto start = Word(creation.dwHighDateTime) << 32 | creation.dwLowDateTime;
    const auto file = directory / (L"ore-" + std::to_wstring(pid) + L"-" + std::to_wstring(start) + L".csv");
    output = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, nullptr);
    if (output == INVALID_HANDLE_VALUE) return false;
    char line[512];
    if (!writeLine(line, sprintf_s(line,"#NMB_ORE_1,%s,%s,%lu,%llu,%llx,%s\r\n"
        "seq,filetime,tid,event,parent,epoch,caller,context,errors,a,b,c,d,e,f\r\n",
        profile,hash,pid,start,token(image),evidence))) return false;
    if (!background) return true;
    // The host and worker are process-lifetime only, including after a
    // partial activation. Do not let an external FreeLibrary unmap the pump.
    HMODULE resident{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&pump), &resident)) return false;
    const auto thread = CreateThread(nullptr,0,pump,nullptr,0,nullptr);
    if (!thread) return false;
    return CloseHandle(thread) != FALSE;
}
} // namespace nmb::trace
