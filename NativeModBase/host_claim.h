#pragma once
#include <Windows.h>
#include <cstdio>
#include <iterator>

namespace nmb {
/* The kernel object is shared by distinct loaded host images in this process.
   Keep the winning handle resident: a DLL-local flag cannot arbitrate copies. */
class HostClaim {
public:
    bool try_claim() noexcept {
        if (handle_) return true;
        wchar_t name[96];
        _snwprintf_s(name, std::size(name), _TRUNCATE, L"Local\\Anno1800.NativeModBase.Host.%lu", GetCurrentProcessId());
        HANDLE candidate=CreateMutexW(nullptr,FALSE,name);
        if (!candidate) return false;
        const DWORD error=GetLastError();
        if (error==ERROR_ALREADY_EXISTS) { CloseHandle(candidate); return false; }
        handle_=candidate;
        return true;
    }
private:
    HANDLE handle_=nullptr; // Deliberately retained until process teardown.
};
} // namespace nmb
