// A complete module for an ordinary Anno 1800 mod. It writes one line to
// host.log after every mod selection and changes nothing in the game.
#include <windows.h>
#include <string>
#include "api.h"
#include "module_api.h"

namespace {
const NmbApi* host{};
std::string text;

// Settings lie beside the running module, never at a fixed place: NativeModBase
// loads a copy and lays the player's own files over it.
std::wstring iniPath() {
    HMODULE self{};
    wchar_t path[MAX_PATH]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&iniPath), &self)) return {};
    const DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return {};
    std::wstring file(path, length);
    return file.substr(0, file.find_last_of(L"\\/") + 1) + L"HelloNative.ini";
}

// Runs in the middle of game code: be quick, keep no pointers, throw nothing.
uint32_t __cdecl onSelection(const NmbEvent*, void*) {
    host->log(text.c_str());
    return NMB_VOTE_NONE;
}

// Only register here. No threads, no changes to the game.
int __cdecl initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    host = api;
    char value[128]{};
    const std::wstring ini = iniPath();
    wchar_t wide[64]{};
    GetPrivateProfileStringW(L"Hello", L"Text", L"Hello", wide, 64, ini.c_str());
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, value, sizeof value, nullptr, nullptr);
    text = std::string("author.hellonative: ") + value;
    // One group per independent feature. A module without any is rejected.
    if (!api->begin_group("greeting")) return 0;
    return api->submit_group(api->subscribe(NMB_CAP_LOADER_PASS, onSelection, nullptr));
}

const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "author.hellonative", HELLO_VERSION, initialize};
} // namespace

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
