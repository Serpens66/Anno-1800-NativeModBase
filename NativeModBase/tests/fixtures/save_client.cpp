#include "save_data_api.h"

namespace {
uint32_t loads = 0;
uint64_t current = 0, snapshot = 0;
void __cdecl Load(const NmbSaveDataRecord* record, void*) {
    if (record->status == NMB_SAVE_DATA_MISSING && !record->snapshot_id) {
        ++loads;
        current = record->world_generation;
    }
}
uint32_t __cdecl Observe(const NmbEvent* event, void*) {
    if (event->payload_size == sizeof(NmbBeforeSaveJobs)) {
        auto jobs = static_cast<const NmbBeforeSaveJobs*>(event->payload);
        if (jobs->world_generation == current) snapshot = jobs->snapshot_id;
    }
    return NMB_VOTE_NONE;
}
uint32_t __cdecl Capture(const NmbSaveDataRecord* record, void* data, uint32_t capacity,
                         uint32_t* size, uint32_t* version, void*) {
    if (!capacity || loads != 1 || !snapshot || snapshot != record->snapshot_id ||
        !current || current != record->world_generation) return NMB_SAVE_DATA_KEEP;
    *static_cast<uint8_t*>(data) = 77;
    *size = 1;
    *version = 3;
    return NMB_SAVE_DATA_REPLACE;
}
int __cdecl Init(const NmbApi* api) {
    const auto* save = NmbGetSaveDataApi(api);
    return save && save->register_callbacks(Load, Capture, nullptr) &&
        api->subscribe(NMB_CAP_BEFORE_SAVE_JOBS, Observe, nullptr);
}
const NmbModule module{sizeof(NmbModule),NMB_ABI_VERSION,NMB_ABI_VERSION,0,"fixture.data","test",Init};
}
extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() { return &module; }
