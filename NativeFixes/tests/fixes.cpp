#include "fixes.h"
#include <cstdio>

namespace {
unsigned checks = 0, failures = 0;
void check(bool value, const char* text) {
    ++checks;
    if (!value) { ++failures; std::printf("FAIL %s\n", text); }
}
template<class T> NmbEvent event(const char* id, const T& value) {
    return {sizeof(NmbEvent), sizeof(T), id, 42, &value};
}
}
int main() {
    using nativefixes::evaluate;
    nativefixes::Options options;
    NmbTargetEligibility target{sizeof target, 1, NMB_OBJECT_STATE_BLUEPRINT, 1, 0, 0};
    auto e = event(NMB_CAP_TARGET_ELIGIBILITY, target);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "blueprint is not an eligible target");
    target.state_known = 0;
    check(evaluate(&e, options) == 0, "unknown state preserves native result");
    target.state_known = 1; target.state_flags = 1;
    check(evaluate(&e, options) == 0, "real building remains eligible");
    target.state_flags = 0x21;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "combined blueprint state still excluded without danger-grid edits");
    NmbDangerActivation danger{sizeof danger, 1, 0x21, 1, 7, 1, 0};
    e = event(NMB_CAP_DANGER_ACTIVATION, danger);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "blueprint danger activation reduced at native producer");
    danger.requested_active = 0;
    check(evaluate(&e, options) == NMB_VOTE_NONE, "forced inactive cleanup needs no veto");
    danger.requested_active = 1;
    danger.state_flags = 0x20;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "ordinary blueprint activation suppressed");
    danger.state_flags = 1;
    check(evaluate(&e, options) == 0, "completed building uses native danger registration");
    NmbObjectStrength strength{sizeof strength, 1, NMB_OBJECT_STATE_BLUEPRINT, 3, 10.f};
    e = event(NMB_CAP_OBJECT_STRENGTH, strength);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "blueprint contributes zero native strength");
    options.blueprint = false;
    check(evaluate(&e, options) == 0, "blueprint option can be disabled");
    NmbChainReplacement chain{sizeof chain, 7, 1, 3, 1049, 0};
    e = event(NMB_CAP_CHAIN_REPLACEMENT, chain);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "already-ended grouped chain retires");
    chain.exclusive_group = 0;
    check(evaluate(&e, options) == 0, "ungrouped chains retain native stacking");
    NmbFireReservation fire{sizeof fire,2,0,0};
    e = event(NMB_CAP_FIRE_RESERVATION, fire);
    check(evaluate(&e, options) == NMB_VOTE_NONE, "reservation release defaults off");
    options.line_of_sight = true;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "blocked primary releases its slot");
    for (uint32_t slot=0;slot<2;++slot) {
        fire.slot=slot;
        check(evaluate(&e, options)==NMB_VOTE_DENY,"release either blocked broadside");
    }
    fire.slot = 3;
    check(!evaluate(&e, options), "unknown slot stays native");
    fire.slot = 2; fire.native_has_los = 1;
    check(!evaluate(&e, options), "visible primary stays native");
    NmbIdleWinner choice{sizeof choice,1,1,0};
    e=event(NMB_CAP_IDLE_WINNER,choice);
    check(evaluate(&e,options)==NMB_VOTE_DENY,"first visible alternative to inland winner");
    choice.remote_building=0;
    check(!evaluate(&e,options),"local winner consumes one sight query");
    choice.sight_queries=16;
    check(evaluate(&e,options)==NMB_VOTE_DENY,"allow final sight query");
    choice.sight_queries=17;
    check(!evaluate(&e,options),"reject excess queries");
    choice.sight_queries=2; choice.reserved=1;
    check(!evaluate(&e,options),"unknown winner flags");
    NmbFireTarget old{sizeof old,0,1,0};
    e = event(NMB_CAP_FIRE_TARGET, old);
    check(!evaluate(&e, options), "never hide the primary through the old getter");
    NmbAreaOnlyFire shot{sizeof shot,NMB_ATTACK_FLAK,0,0,0,0};
    e = event(NMB_CAP_AREA_ONLY_FIRE, shot);
    check(evaluate(&e, options) == 0, "flak restriction is opt-in");
    options.flak_targeting = true;
    for (int type = -1; type <= 6; ++type) {
        shot.attack_type = type;
        check(evaluate(&e, options) == (type == NMB_ATTACK_FLAK ? uint32_t(NMB_VOTE_DENY) : 0u),
              "only ordinary Flak needs this correction");
    }
    shot.attack_type = NMB_ATTACK_FLAK;
    shot.projectile_override = 111134;
    shot.override_is_item = 1;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "passive ammunition keeps normal Flak permissions");
    shot.override_is_buff = 1;
    check(evaluate(&e, options) == 0, "mixed source is ambiguous");
    shot.override_is_item = 0;
    check(evaluate(&e, options) == 0, "same projectile supplied by a buff remains native");
    shot.override_is_buff = 0;
    check(evaluate(&e, options) == 0, "unknown modded source remains native");
    shot.projectile_override = 0;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "buff expiry restores normal targeting");
    NmbOrderedTarget order{sizeof order,NMB_ATTACK_FLAK,1,0};
    e = event(NMB_CAP_ORDERED_TARGET, order);
    check(evaluate(&e, options) == 0, "never veto a fleet order at assignment");
    NmbMovingNotificationTarget notification{sizeof notification, 500694, 123, 180023, 0, 0};
    e = event(NMB_CAP_MOVING_NOTIFICATION_TARGET, notification);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "moving attack warning retains object identity");
    notification.notification_guid = 42;
    check(evaluate(&e, options) == 0, "other notification types unchanged");
    notification.notification_guid = 501653;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "second attack asset uses the same identity policy");
    notification.object_id = 0;
    check(evaluate(&e, options) == 0, "location-only notifications unchanged");
    NmbFirstModPass pass{sizeof pass, 3, 1, 0};
    e = event(NMB_CAP_FIRST_MOD_PASS, pass);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "early mod.io answer waits for the first mod pass");
    pass.answered = 0;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "an answer could still arrive in the same update");
    options.first_mod_pass = false;
    check(evaluate(&e, options) == 0, "first mod pass option can be disabled");
    options.first_mod_pass = true;
    NmbStepOrder step{sizeof step, 5, 0, 0};
    e = event(NMB_CAP_STEP_ORDER, step);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "every step is put in order, also without old marks");
    options.step_order = false;
    check(evaluate(&e, options) == 0, "step order option can be disabled");
    options.step_order = true;
    NmbLoadingPause loading{sizeof loading, NMB_LOADING_PAUSE_LOADER};
    e = event(NMB_CAP_LOADING_PAUSE, loading);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "multiplayer match is paused while it loads");
    loading.stage = NMB_LOADING_PAUSE_SCREEN;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "multiplayer match waits for set sail");
    options.loading_pause = false;
    check(evaluate(&e, options) == 0, "loading pause option can be disabled");
    options.loading_pause = true;
    NmbTakeoverBuildings takeover{sizeof takeover, 8706, 25, 0, NMB_TAKEOVER_DESTROY};
    e = event(NMB_CAP_TAKEOVER_BUILDINGS, takeover);
    for (uint16_t mode = 0; mode <= 4; ++mode) {
        takeover.behaviour = mode;
        check(evaluate(&e, options) == (mode == NMB_TAKEOVER_DONT_TOUCH ? uint32_t(NMB_VOTE_DENY) : 0u), "only DontTouch keeps the buildings");
    }
    takeover.behaviour = NMB_TAKEOVER_DONT_TOUCH;
    options.takeover_dont_touch = false;
    check(evaluate(&e, options) == 0, "takeover option can be disabled");
    options.takeover_dont_touch = true;
    NmbTakeoverModules modules{sizeof modules, 8706, 25, 0, NMB_TAKEOVER_DESTROY, 0, 72};
    e = event(NMB_CAP_TAKEOVER_MODULES, modules);
    check(evaluate(&e, options) == NMB_VOTE_DENY, "rebuilt modules get their main building back");
    modules.modules = 0;
    check(evaluate(&e, options) == 0, "nothing to attach");
    modules.ruins = 100;
    check(evaluate(&e, options) == NMB_VOTE_DENY, "buildings become ruins in place");
    options.takeover_module_links = false;
    check(evaluate(&e, options) == 0, "module link option can be disabled");
    options.takeover_module_links = true;
    e.payload_size = 0;
    check(evaluate(&e, options) == 0, "short payload rejected");
    check(evaluate(nullptr, options) == 0, "missing event rejected");
    e.capability = "unknown";
    check(evaluate(&e, options) == 0, "unknown capability contributes nothing");
    std::printf("NativeFixes: %u checks, %u failures\n", checks, failures);
    return failures ? 1 : 0;
}
