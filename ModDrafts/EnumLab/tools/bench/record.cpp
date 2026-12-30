// Read one module record from stdin. Echo only after a successful round trip.
#include "fixed_region_menus.h"
#include <cstdio>
#include <fcntl.h>
#include <io.h>

int main() {
    using namespace nee::saved;
    if (_setmode(_fileno(stdin),_O_BINARY)<0 || _setmode(_fileno(stdout),_O_BINARY)<0) return 2;
    Bytes input(NMB_ENUM_RECORD_LIMIT+1);
    auto n=std::fread(input.data(),1,input.size(),stdin);
    if (!n || n>=input.size() || std::ferror(stdin)) return 3;
    input.resize(n);
    DifficultyChoices choices{};
    std::vector<SavedMenu> menus;
    std::optional<TrackerRows> trackers;
    if (DecodeFixedRecord(input,choices,menus,&trackers)!=Status::Ok) return 4;
    Bytes result;
    if (EncodeFixedRecord(choices,menus,trackers,result)!=Status::Ok || result!=input) return 5;
    return std::fwrite(result.data(),1,result.size(),stdout)==result.size() && !std::fflush(stdout)?0:6;
}
