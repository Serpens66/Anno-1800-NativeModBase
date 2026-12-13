#pragma once

#include <Windows.h>
#include "source_identity.h"
#include <cstring>
#include <vector>

namespace nmb_test {
/* Copies verified image bytes for isolated instruction tests. No PE loader,
   startup, relocations or imports run. Callers must bound the executed paths. */
struct OfflineImage {
    unsigned char* base=nullptr;
    size_t size=0;
    bool Contains(size_t offset,size_t length) const noexcept {
        return base && offset <= size && length <= size-offset;
    }
    ~OfflineImage() { if(base) VirtualFree(base,0,MEM_RELEASE); }
    OfflineImage() = default;
    OfflineImage(const OfflineImage&) = delete;
    OfflineImage& operator=(const OfflineImage&) = delete;
    bool Load(const wchar_t* path,const char* expectedHash,bool requirePreferredBase=false) {
        std::vector<unsigned char> data;
        try {
            data=nmb_test::ReadAll(path);
            if(nmb_test::Sha256(data)!=expectedHash) return false;
        } catch(const std::exception&) { return false; }
        if(data.size()<0x1000) return false;
        const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(data.data());
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0
            || static_cast<size_t>(dos->e_lfanew)>data.size()-sizeof(IMAGE_NT_HEADERS64)) return false;
        const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(data.data()+dos->e_lfanew);
        if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;
        const size_t imageSize=nt->OptionalHeader.SizeOfImage;
        if(imageSize<0x1000 || imageSize>0x40000000 || nt->OptionalHeader.SizeOfHeaders>data.size()) return false;
        const auto* sections=IMAGE_FIRST_SECTION(nt);
        const size_t secOffset=reinterpret_cast<const unsigned char*>(sections)-data.data();
        if(secOffset>data.size() || nt->FileHeader.NumberOfSections>(data.size()-secOffset)/sizeof(*sections)) return false;
        // Some isolated routines follow original absolute vtable entries.
        void* const target=requirePreferredBase
            ? reinterpret_cast<void*>(nt->OptionalHeader.ImageBase) : nullptr;
        base=static_cast<unsigned char*>(VirtualAlloc(target,imageSize,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        if(!base) return false;
        size=imageSize;
        std::memcpy(base,data.data(),nt->OptionalHeader.SizeOfHeaders);
        for(unsigned n=0;n<nt->FileHeader.NumberOfSections;++n) {
            const auto& sec=sections[n];
            if(sec.PointerToRawData>data.size() || sec.SizeOfRawData>data.size()-sec.PointerToRawData
                || sec.VirtualAddress>imageSize || sec.SizeOfRawData>imageSize-sec.VirtualAddress) return false;
            if(sec.SizeOfRawData) std::memcpy(base+sec.VirtualAddress,data.data()+sec.PointerToRawData,sec.SizeOfRawData);
        }
        DWORD oldProtection = 0;
        if(!VirtualProtect(base,imageSize,PAGE_EXECUTE_READ,&oldProtection)) return false;
        return FlushInstructionCache(GetCurrentProcess(),base,imageSize)!=0;
    }
};
} // namespace nmb_test
