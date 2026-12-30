#pragma once
#include "module_api.h"
#include "blueprint_api.h"
#include "combat_api.h"
#include "notify_api.h"
#include "mod_pass_api.h"
#include "step_order_api.h"
#include "loading_pause_api.h"
#include "takeover_api.h"
#include <cstring>

namespace nativefixes {
struct Options {
    bool blueprint = true;
    bool status_chains = true;
    // Vanilla already checks the candidate. The extra shooter-side query can update its cache.
    bool line_of_sight = false;
    bool flak_targeting = false;
    bool notification_identity = true;
    bool first_mod_pass = true;
    bool step_order = true;
    bool loading_pause = true;
    bool takeover_dont_touch = true;
    bool takeover_module_links = true;
};

template<class T> const T* payload(const NmbEvent* event) noexcept {
    if (!event || event->size < sizeof(NmbEvent) || !event->payload || event->payload_size < sizeof(T)) return nullptr;
    const auto* value = static_cast<const T*>(event->payload);
    return value->size >= sizeof(T) ? value : nullptr;
}

/* Decisions use only the public SDK's audited values. The base owns every
   original call, native helper, field access and once-only state operation. */
inline uint32_t evaluate(const NmbEvent* event, const Options& options) noexcept {
    if (!event || !event->capability) return NMB_VOTE_NONE;
    if (options.blueprint && std::strcmp(event->capability, NMB_CAP_TARGET_ELIGIBILITY) == 0) {
        const auto* p = payload<NmbTargetEligibility>(event);
        return p && p->state_known && (p->state_flags & NMB_OBJECT_STATE_BLUEPRINT) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.blueprint && std::strcmp(event->capability, NMB_CAP_OBJECT_STRENGTH) == 0) {
        const auto* p = payload<NmbObjectStrength>(event);
        return p && p->state_known && (p->state_flags & NMB_OBJECT_STATE_BLUEPRINT) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.blueprint && std::strcmp(event->capability, NMB_CAP_DANGER_ACTIVATION) == 0) {
        const auto* p = payload<NmbDangerActivation>(event);
        return p && p->requested_active && p->state_known && (p->state_flags & NMB_OBJECT_STATE_BLUEPRINT) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.status_chains && std::strcmp(event->capability, NMB_CAP_CHAIN_REPLACEMENT) == 0) {
        const auto* p = payload<NmbChainReplacement>(event);
        return p && p->exclusive_group != 0 ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.line_of_sight && std::strcmp(event->capability, NMB_CAP_IDLE_WINNER) == 0) {
        const auto* p = payload<NmbIdleWinner>(event);
        return p && !p->reserved && p->remote_building<=1 && p->sight_queries<=16 &&
            p->sight_queries>=(p->remote_building?1u:2u) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.line_of_sight && (std::strcmp(event->capability, NMB_CAP_IDLE_SEARCH) == 0 ||
            std::strcmp(event->capability, NMB_CAP_IDLE_WATER_SEARCH) == 0)) {
        const auto* p = payload<NmbIdleSearch>(event);
        return p && !p->reserved && p->visible && p->visible < p->candidates ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.line_of_sight && std::strcmp(event->capability, NMB_CAP_FIRE_RESERVATION) == 0) {
        const auto* p = payload<NmbFireReservation>(event);
        return p && p->slot<=2 && !p->reserved && !p->native_has_los ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    if (options.flak_targeting && std::strcmp(event->capability, NMB_CAP_AREA_ONLY_FIRE) == 0) {
        const auto* p = payload<NmbAreaOnlyFire>(event);
        if (!p || p->attack_type != NMB_ATTACK_FLAK) return NMB_VOTE_NONE;
        // Passive ammunition keeps normal targeting. A live buff can supply
        // the very same projectile. Leave ambiguous modded sources to Vanilla.
        if (p->projectile_override && (!p->override_is_item || p->override_is_buff)) return NMB_VOTE_NONE;
        return NMB_VOTE_DENY;
    }
    if (options.notification_identity && std::strcmp(event->capability, NMB_CAP_MOVING_NOTIFICATION_TARGET) == 0) {
        const auto* p = payload<NmbMovingNotificationTarget>(event);
        return p && p->object_id && (p->notification_guid == 500694 || p->notification_guid == 501653)
            ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    // Also hold unanswered requests. The answer could arrive after this check.
    if (options.first_mod_pass && std::strcmp(event->capability, NMB_CAP_FIRST_MOD_PASS) == 0)
        return payload<NmbFirstModPass>(event) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    // Every step, not only one with old marks. The answer must not depend on timing.
    if (options.step_order && std::strcmp(event->capability, NMB_CAP_STEP_ORDER) == 0)
        return payload<NmbStepOrder>(event) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    if (options.loading_pause && std::strcmp(event->capability, NMB_CAP_LOADING_PAUSE) == 0)
        return payload<NmbLoadingPause>(event) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    // Only the value that Vanilla loads but does not implement. No Vanilla profile uses it.
    if (options.takeover_dont_touch && std::strcmp(event->capability, NMB_CAP_TAKEOVER_BUILDINGS) == 0) {
        const auto* p = payload<NmbTakeoverBuildings>(event);
        return p && p->behaviour == NMB_TAKEOVER_DONT_TOUCH ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    // Vanilla rebuilds the fields of a conquered farm without their farm.
    if (options.takeover_module_links && std::strcmp(event->capability, NMB_CAP_TAKEOVER_MODULES) == 0) {
        const auto* p = payload<NmbTakeoverModules>(event);
        return p && (p->ruins || p->modules) ? NMB_VOTE_DENY : NMB_VOTE_NONE;
    }
    return NMB_VOTE_NONE;
}
} // namespace nativefixes
