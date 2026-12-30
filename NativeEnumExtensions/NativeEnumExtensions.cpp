#include "unique_types_api.h"
#include "module_parent_api.h"
#include "difficulty_api.h"
#include "difficulty_callback.h"
#include "lua_snapshot.h"
#include <atomic>
#ifdef NEE_FIXED_REGION_TRIAL
#include "fixed_menu_callback.h"
#include "menu_restore_callback.h"
#include "tracker_callback.h"
#endif

static_assert(NMB_FIXED_UNIQUE_COUNT == 89);
static_assert(NMB_FIXED_EXCLUSIVE_COUNT == 65450);
static_assert(NMB_FIXED_OVERLAP_COUNT == 65509);
static_assert(NMB_FIXED_TREE_COUNT == 236);
static_assert(NMB_FIXED_ITEM_COUNT == 21);
#ifdef NEE_FIXED_REGION_TRIAL
static_assert(NMB_FIXED_REGION_COUNT == 24);
#endif

namespace {
std::atomic<const NmbApi*> difficultyHost{};
uint64_t difficultyGroup{};

uint32_t __cdecl ReceiveDifficulty(const NmbEvent* event,void*) noexcept {
    if (event && event->size>=sizeof *event && event->sequence && event->capability &&
        !std::strcmp(event->capability,NMB_CAP_FIXED_DIFFICULTY))
        nee::DifficultyCallback(event->payload,event->payload_size);
    return NMB_VOTE_NONE;
}

bool RequestDifficulty(const NmbApi* api) {
    if (!api->find_capability || !api->subscribe) return false;
    const auto* cap=api->find_capability(NMB_CAP_FIXED_DIFFICULTY);
    return cap && cap->size>=sizeof *cap && cap->id && !std::strcmp(cap->id,NMB_CAP_FIXED_DIFFICULTY) &&
        cap->state==NMB_CAP_PREPARED && cap->payload_version==NMB_ENUM_ARCHIVE_VERSION &&
        cap->allowed_votes==NMB_VOTE_NONE && api->subscribe(cap->id,ReceiveDifficulty,nullptr);
}
#ifdef NEE_FIXED_REGION_TRIAL
uint32_t __cdecl ReceiveFixedMenu(const NmbEvent* event,void*) noexcept {
    // Success is the synchronous record submission, never a policy vote.
    if (event && event->size>=sizeof *event && event->sequence && event->capability &&
        !std::strcmp(event->capability,NMB_CAP_FIXED_REGION_MENUS)) {
        if (event->payload_size==sizeof(NmbTrackerState))
            nee::TrackerCallback(event->payload,event->payload_size);
        else if (event->payload_size==sizeof(NmbMenuRestore))
            nee::MenuRestoreCallback(event->payload,event->payload_size);
        else nee::FixedMenuCallback(event->payload,event->payload_size);
    }
    return NMB_VOTE_NONE;
}

bool RequestFixedMenus(const NmbApi* api) {
    if (!api->find_capability || !api->subscribe) return false;
    const auto* cap=api->find_capability(NMB_CAP_FIXED_REGION_MENUS);
    return cap && cap->size>=sizeof *cap && cap->id && !std::strcmp(cap->id,NMB_CAP_FIXED_REGION_MENUS) &&
        cap->state==NMB_CAP_PREPARED && cap->payload_version==NMB_ENUM_ARCHIVE_VERSION &&
        cap->allowed_votes==NMB_VOTE_NONE && api->subscribe(cap->id,ReceiveFixedMenu,nullptr);
}
#endif

int __cdecl Initialize(const NmbApi* api) {
    if (!api || api->size < sizeof(NmbApi) || api->version != NMB_ABI_VERSION) return 0;
    if (!api->begin_group || !api->submit_group || !api->log) return 0;
    // Keep the built-in mod families usable if the startup edit is too late.
    const bool parent = api->begin_group("module-parent") &&
        api->submit_group(NmbRequestModuleParent(api) ? 1 : 0);
    if (!parent) api->log("serp.nativeenumextensions: Area parent selection unavailable");
    // A late rejection of the shared parent hook must also withdraw the new families.
    const auto requestTypes = [api] {
        return NmbRequestModuleParent(api) && NmbRequestFixedUniqueTypes(api);
    };
    const auto requestSockets = [&] {
        return requestTypes() && NmbRequestFixedSockets(api);
    };
    const bool types = parent && api->begin_group("unique-types") &&
        api->submit_group(requestTypes() ? 1 : 0);
    if (!types) api->log("serp.nativeenumextensions: UniqueType extension unavailable");
    const bool sockets = types && api->begin_group("sockets") &&
        api->submit_group(requestSockets() ? 1 : 0);
    if (!sockets) api->log("serp.nativeenumextensions: socket extensions unavailable");
    // Each group repeats the prerequisites checked again at activation.
    // Tree placement and item allocation can fail independently.
    const bool trees = sockets && api->begin_group("trees") &&
        api->submit_group(requestSockets() && NmbRequestFixedTrees(api) ? 1 : 0);
    if (!trees) api->log("serp.nativeenumextensions: FreeAreaType extension unavailable");
    const bool items = sockets && api->begin_group("items") &&
        api->submit_group(requestSockets() && NmbRequestFixedItems(api) ? 1 : 0);
    if (!items) api->log("serp.nativeenumextensions: ItemAllocation extension unavailable");
#ifdef NEE_FIXED_REGION_TRIAL
    const bool menus = trees && items && api->begin_group("region-menus") &&
        api->submit_group(requestSockets() && NmbRequestFixedTrees(api) && NmbRequestFixedItems(api) &&
                          RequestFixedMenus(api) ? 1 : 0);
    if (!menus) api->log("serp.nativeenumextensions: fixed Region menus unavailable");
#ifdef NEE_FIXED_FESTIVAL_TRIAL
    static_assert(NMB_FIXED_FESTIVAL_COUNT == 7);
    // The existing menu group remains the only menu receiver.
    const bool festivals = menus && api->begin_group("festivals") &&
        api->submit_group(NmbRequestFixedFestivals(api) ? 1 : 0);
    if (!festivals) api->log("serp.nativeenumextensions: fixed FestivalType unavailable");
#endif
#endif
    // A popup uses neither the building families nor the region menu callback.
    static_assert(NMB_FIXED_POPUP_COUNT == 60);
    const bool popups = api->begin_group("popups") &&
        api->submit_group(NmbRequestFixedPopups(api) ? 1 : 0);
    if (!popups) api->log("serp.nativeenumextensions: fixed GenericPopup unavailable");
    // The archive comes with trees. A missing Region menu must not disable choices.
    const auto token=trees && items && NmbGetDifficulty(api) && api->activation_state && api->group_status
        ? api->begin_group("difficulty") : 0;
    if (token && api->submit_group(requestSockets() && NmbRequestFixedTrees(api) &&
            NmbRequestFixedItems(api) && RequestDifficulty(api) ? 1 : 0)) {
        difficultyGroup=token;
        difficultyHost.store(api,std::memory_order_release);
    } else api->log("serp.nativeenumextensions: fixed DifficultyCategory unavailable");
    static_assert(NMB_FIXED_ATTACK_COUNT==122 && NMB_FIXED_ATTACKABLE_COUNT==27);
    const bool battle = api->begin_group("battle") &&
        api->submit_group(NmbRequestFixedBattle(api) ? 1 : 0);
    if (!battle) api->log("serp.nativeenumextensions: fixed AttackType and AttackableType unavailable");
    static_assert(NMB_FIXED_QUEST_CATEGORY_COUNT==111 && NMB_FIXED_TRACKER_CATEGORY_COUNT==116 &&
                  NMB_FIXED_BOOK_CATEGORY_COUNT==115);
    const bool quests = api->begin_group("quests") &&
        api->submit_group(NmbRequestFixedQuests(api) ? 1 : 0);
    if (!quests) api->log("serp.nativeenumextensions: fixed QuestCategory, QuestTrackerCategory and QuestBookCategory unavailable");
    return parent || popups || battle || quests ? 1 : 0;
}

const NmbModule module{sizeof(NmbModule), NMB_ABI_VERSION, NMB_ABI_VERSION, 0,
    "serp.nativeenumextensions", "0.1.0", Initialize};
}

extern "C" __declspec(dllexport) const NmbModule* __cdecl NativeModDescribe() {
    return &module;
}

// Loading the DLL through Lua alone cannot authorize an inactive module.
extern "C" __declspec(dllexport) int __cdecl NeeDifficultyV1(nee::difficulty::State* L) noexcept {
    const auto api=difficultyHost.load(std::memory_order_acquire);
    if (!api || api->activation_state()!=NMB_CAP_ACTIVE ||
        api->group_status(difficultyGroup)!=NMB_GROUP_ACTIVE) return 0;
    const auto table=NmbGetDifficulty(api);
    if (!table) return 0;
    return nee::difficulty::query(L,[table](int ordinal,nee::difficulty::Result& out) noexcept {
        NmbDifficultyResult value{};
        if (!table->read(ordinal,&value)) return false;
        out={value.generation,value.fresh,value.selection};
        return true;
    });
}
