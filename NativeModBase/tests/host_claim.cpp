#include <Windows.h>
#include <filesystem>
#include <cstdio>
int wmain(int argc,wchar_t**argv) {
    if(argc!=2) return 2;
    try {
        wchar_t image[32768];
        if(!GetModuleFileNameW(nullptr,image,32768)) return 2;
        const auto dir=std::filesystem::path(image).parent_path()/(L"host-claim-"+std::to_wstring(GetCurrentProcessId()));
        std::filesystem::create_directory(dir);
        const auto a=dir/L"first.dll", b=dir/L"second.dll";
        std::filesystem::copy_file(argv[1],a);std::filesystem::copy_file(argv[1],b);
        const auto first=LoadLibraryW(a.c_str()),second=LoadLibraryW(b.c_str());
        if(!first || !second || first==second) return 2;
        using Claim=int(__cdecl*)();
        const auto x=reinterpret_cast<Claim>(GetProcAddress(first,"TryClaim"));
        const auto y=reinterpret_cast<Claim>(GetProcAddress(second,"TryClaim"));
        const bool ok=x && y && x()==1 && y()==0 && x()==1;
        std::printf("%s distinct loaded copies share one process-wide host claim\n",ok?"PASS":"FAIL");
        return ok?0:1;
    } catch(...) { return 2; }
}
