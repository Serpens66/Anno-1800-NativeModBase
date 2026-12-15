# Both combat capability: actual item projectile, source identity and expiry chains

Read with the [Both lifecycle and weapon continuation](combat-both-lifecycle-20261215.md). The [machine receipt](../reference/combat-both-lifecycle-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

Static original-Ubisoft research, 2026-12-15. Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Addresses, sizes and offsets are hexadecimal; stated time values and category ordinals are decimal. The packet uses fresh read-only Binary Ninja Free6.0.10905 view33/item17, source XML and independently checked original instructions. There was no code modification, native-body execution or game/save/MP acceptance. Pseudo C types and XMM/register argument guesses are not public ABI declarations.

## The remembered mechanism is an operation-dependent category, not two stored BasicAttackTypes

The engine's configured Attacker property has one BasicAttackType WORD10. An ordinary HunterAirship uses native ordinal1. `13B1770` nevertheless emits native BombardierAirship2 for **mode2** when the originating runtime object carries Bombarder13D. Seamine164 is tested first and emits5. The ordinary configured type is used on the remaining admitted Attacker route. That is a real hardcoded operation-dependent type projection; it does not store a second BasicAttackType on the ship or replace the ship's configured type globally.

The mode2 projection needs no runtime Attacker carrier on the special Bombarder/Seamine branches. Ordinary source type, candidate-family discovery, targeted versus untargeted masks, physical movement and the action/projectile remain independent. Adding a name or permitting a target bit alone does not close those other paths. Parent's earlier impact/source dossier establishes the mode2 resolver and origin fallback; the current findings below close an actual SpecialAction producer into that impact-source path.

## There are two separate mortar mechanisms

User-supplied main `assets.xml` defines Trunnioned Mortar192164 with SpecialAction.Projectile102494, ItemAction.ActionTarget2001747, distance50, cooldown45000, duration2000 and ActiveBuff193242. Buff193242 contains AttackerUpgrade.UseProjectile111144. These are source values, not a claim that every activation produces both effects in a running game. Asset102494 is the actual explicit SpecialAction projectile;111144 is the normal-fire override supplied by the temporary active buff. Their names or GUIDs must not be used as a generic native provenance classifier in a modded dataset.

The main MilitaryFeature140999 table permits Flak4 Airship in the targeted masks and Ship/HarbourBuilding/Seamine in its untargeted mask; HunterAirship1 has its own row, and mode2 Bombarder uses row2. The PC-suffixed source is an independent export with differing masks; this packet does not merge them or assert suffix precedence. Root's ordinary firing audit owns mode5 union eligibility and plain direct impact, which can explain an ordinary Flak ground shot without inventing splash on projectile2037.

### A. Explicit SpecialAction projectile and source OID

`13BE8F0`, positively named `rdgs::CCommandItemAction::ExecuteInteraction`, has two direct calls to `13C0420` in its SpecialAction execution branch. The current command's item/action GUID at+A0 resolves ItemAction through2024AE0(selector2E2) and SpecialAction through20253E0(selector2EB). `13C0420` obtains the actual projectile GUID from SpecialAction DWORD30, resolves Projectile data and creates that projectile using887510. It does not choose this resource throughCF7070 and does not change BasicAttackType.

The field-to-XML binding is independently positive: SpecialAction factory case1FEE0E6 allocates80, constructs20DCFB0, whose vtable52BE370 has XML+8=20DD1B0. That parser binds Projectile at30, Delay at28, BarrageCount at34 and BarrageDuration at40. Source ItemSpecialAction data and template/default semantics remain separate from a raw constructor.

The launch origin is now joined by exact original writes:

| Original site | Proven operation |
| --- | --- |
|13C044D|Retain incoming RDX source object inR14.|
|13C0541/13C0545|Construct the launch descriptor atRBP-50 through18D1F80.|
|13C0567/13C056B|Read QWORD[sourceR14+28] OID and store atRBP-28, exactly descriptor+28.|
|13C06E8|CallD8A650 to initialize the spawned runtime Projectile15D from that descriptor.|
|D8A6F1/D8A6F5|Read descriptorQWORD28 and store runtimeProjectileQWORD38.|

That field is the originating object OID later read by OnImpactD8AB40. For an explosion, D8AB40 resolves it through the object manager and passes the resulting shooter toD8BD60. D8BD60 uses the nonnull shooter, otherwise the projectile itself, for13B14C0(mode2). Thus a HunterAirship carrying Bombarder can use configured type1 for ordinary fire and effective type2 for this explicit projectile's explosion. A Flak ship without Bombarder/Seamine retains configured Flak4 for the same operation and depends on row4's untargeted permissions. There is no need to assume the mortar projectile secretly rewrites the vessel's basic type.

SpecialAction execution retains its delay/barrage/action-state gates; creation may fail, and the item command can target a position rather than an ordinary retained combat object. This positive chain does not prove that every item activation requires or installs OrderedTarget. Origin loss before impact still invokes the established projectile-object fallback; no persisted source-category snapshot is shown by the joined path.

### B. The active buff really changes the ordinary launch resource

`2069B50` binds XML AttackerUpgrade.UseProjectile to DWORD20; getter20297E0 resolves selector32F, independently named AttackerUpgrade in the compiled property catalogue. The ordinary selectorCF7070 starts with Attacker.ProjectileAsset DWORD48, walks runtime UpgradeList34E's QWORD asset-reference vector10..18, resolves each entry's AttackerUpgrade and returns the first nonzero DWORD20. Zero/missing upgrades leave the base projectile. CF8510 uses that selector for normal launch. This closes the earlier field-name uncertainty: it is an actual normal-fire projectile override, not a second AttackType and not merely an infotip-only name.

The runtime activation and retirement are also concrete:

| Stage | Positive native route / state |
| --- | --- |
|Use item|2EB820, diagnostic `CItemSocketContainer::UseItem`, validates the item then calls2EAE30(index,enable1,positionChange0,...).|
|Resolve active effect|2EAE30, diagnostic `OnEnableItemEffectActive`, resolves ItemAction and loads DWORD48 ActiveBuff, independently bound by2291F60. With the existing action target-kind/config/owner gates, it calls8A8960 with that GUID, the enable Boolean and the affected source object/context.|
|Apply/remove to affected objects|8A8960 builds an effect descriptor and calls8A8A70. That routine obtains the affected object list through8A8F90, queries each object's UpgradeList34E and callsDD3A30 on enable orDD3C70 on disable. Separate feedback effects retain their own paths.|
|Upgrade publication|DD3A30/DD3C70 enqueue typed add/remove messages when ownerBYTE54!=4; their immediate branch usesDD4380/DD4180, recomputes related cached upgrade state and callsDD47F0. Publication timing is therefore not universally synchronous.|
|Actual selector list|DD47F0 reconciles the desired GUID multiplicities against runtime vector10..18, removes obsolete asset references and appends resolved references in8-byte elements. That is the same vector read byCF7070. The override therefore participates in the existing upgrade-list ordering and lifetime; it is not an independent persistent projectile field.|
|Explicit end|2EBE20, diagnostic `CItemSocketContainer::EndUseItem`, first calls2EAE30(enable0) while the active row is still available, then clears rowQWORD20/QWORD28/BYTE32 and optionally enters cooldown through2EC270.|
|Timer expiry|CCC1B0's positive collection-update loop calls2EC7D0 for each retained item socket container.2EC7D0 checks active rows and calls2EBE20 when2EC580's remaining duration<=0. This triggers the same effect-disable path.|

Rows in the socket container have stride38.2EBC80's active branch initializes BYTE32=1, QWORD20 to the selected context/global time, and QWORD28 from ItemAction.ActionDuration40. Its inactive branch clears those fields.2EC580 returns duration+start-current for a valid positive-duration row, otherwise-1; it uses TLS context+518 or the global+78+100 fallback. Source time fields are configured durations; this audit does not execute wall-clock timing.2EC7D0 separately handles the container's secondary row vector and removes an expired entry's ActiveBuff before compacting it.

Special-action completion10594B0 clears its active row and calls2ECF60(false) for a separate item action-list bookkeeping route. Do not equate that action-list call with the ActiveBuff upgrade-list removal above. The ordinary socket timer and EndUseItem paths provide the positive buff retirement evidence. Different action types, reload/restore and in-flight projectiles need their own live acceptance; the packet does not claim that completion callbacks and duration expiry occur in an identical frame.

The selected DD3A30/DD3C70 non-immediate branches retain message tags19462EE5/F296B7E2 and owner OID/upgrade GUID payload. This packet verifies both producers and the immediate add/remove/list-rebuild endpoints; it does not re-audit the entire global typed-message dispatcher or certify exact cross-thread delivery timing. A native extension must preserve these existing publication boundaries and avoid modifying the same list from an unrelated gameplay thread.

## What this provides for a true dual-capable vessel

A source can already have one configured type while an item/explosion operation uses a different effective type. This is the verified developer mechanism behind the user's remembered note. It is not a generally configurable native second normal weapon. A ship intended to fire normal attacks at both ships and aircraft still needs coherent ordinary candidate discovery, CanAttack masks for its exact identity, primary/secondary fire admission, projectile trajectory/LOS, impact permissions and AI/defense roles. A separate item/special action can use the existing independent mechanism, but its expiry must restore ordinary launch selection and its impact must receive the intended source type.

For new registered types preserve identity while declaring operation-specific projection intentionally: a custom source carryingBombarder currently becomes2 in mode2 regardless of its new configured value. Add explicit context-sensitive policy rather than globally replacing the source type or using a second enum bit as an array index. If two ordinary weapon resources/damage profiles with separate reloads are desired, that is a further multiweapon state/ABI feature; the demonstrated Both target-domain extension and temporary projectile override do not prove that feature exists.

Required future acceptance compares the two mortar mechanisms separately on ordinary Warship, ground Flak and Bombarder/HunterAirship: direct water-position SpecialAction, ordinary fire with active override, expiry/cancel/removal, multiple competing overrides, source disappearance before impact, regular versus explosion damage, current/retained/fallback targets and deterministic save/reload/peer behavior. None was executed by this documentation task.

## Evidence bounds

The companion items receipt pins complete selected BN exports, fresh original unwind-owner fragments, exact launch/override/parser/expiry instructions, the outside-pdata2EC580 bounded leaf CFG and source hashes. Old incomplete discovery renderings of13BE8F0/D21000 are not promoted; consecutive hash-stable full groups replace them. Failed mid-fragment/incorrect exploratory function lookups are explicitly excluded. The query index is a finite direct-call discovery aid; indirect/protected whole-program absence and live publication ordering are not inferred. The earlier maintained chapters and receipts remain unchanged.

## Queued UpgradeList add/remove: concrete message receivers

Additive static continuation, 2026-12-15. Original Ubisoft Anno1800.exe21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. RVAs and offsets are hexadecimal. This packet preserves the already sealed items-support/items-receipt unchanged and closes their selected queued receiver frontier. Fresh read-only Binary Ninja Free6.0.10905 view33/item17 and independent original bytes were used. No annotation, reanalysis, code change or game/native-body/save/MP execution occurred.

### The actual dispatcher and handlers

The original-section literal32 front finds two occurrences of each exact action tag: its known producer and its actual dispatcher comparison. All four are on independently decoded pdata instruction boundaries. This is a finite literal/direct frontier; encoded/indirect aliases are not excluded.

| Frame family/action | Original dispatcher branch | Actual receiver |
| --- | --- | --- |
|D77A5CE9 /19462EE5, add|2A966C compares family;2A967A compares add action;2A967F JE2A9698;2A9698 CALL151F540.|151F540|
|D77A5CE9 /F296B7E2, remove|2A9681 compares remove action;2A9686 rejects unknown action;2A968C CALL151F7D0.|151F7D0|

The containing dispatcher is2A76C0. Both selected successful dispatch branches return AL1 after the receiver. This is a message-handled result, not a proof that a live upgrade was added or removed.

Both receivers receive the existing reader-state indirection and restore the frame's routing context before reading the payload. Depending on flags18/19/1A they read or inherit the participantWORD, contextDWORD and sessionWORD. The semantic roles and reader DWORD-cursor framing are already established by the older meta-message pipeline; Pseudo C's inferred wider pointer arithmetic is not an ABI width declaration. They restore the retained context/TLS state afterwards, retaining the existing Participant sentinelA9 behavior.

The selected payload processing is explicit:

1. Consume eight bytes for the target full OID64 from the reader.
2. Obtain the object manager8819F0 and resolve that OID through886C20 with mask7F.
3. If an object and its component registry exist, query runtime UpgradeList34E through the object's virtual+18.
4. If that component exists, consume the next four-byte upgrade GUID and callDD3A30 for add (151F540) orDD3C70 for remove (151F7D0).
5. Missing manager/object/registry/component skips application and continues the existing context-restoration/return path. The selected receiver does not create an object/component or infer an alternate GUID when the payload target is unavailable.

The action GUID read occurs inside the successful component branch. A generic independent decoder must not reuse a cursor retained from a failed receiver or assume every attempted application consumed that final field. The global iterator's frame-length boundary remains authoritative.

### Joining queued application to normal firing

The complete selected chain is now:

`ItemAction.ActiveBuff ->2EAE30 ->8A8960 ->8A8A70 ->DD3A30/DD3C70 ->frame(D77A5CE9,action) ->2A76C0 ->151F540/151F7D0 ->DD3A30/DD3C70 ->existing immediate branch DD4380/DD4180 ->DD47F0 ->UpgradeList vector10..18 ->CF7070`.

The receivers deliberately re-enter the same source API. They do **not** bypass its object-state gate: DD3A30/DD3C70 still use the ownerBYTE54==4 branch for immediate mutation and serialize otherwise. The selected handlers do not themselves write ownerBYTE54 or guarantee that an unready object becomes4. The earlier object-lifecycle audit independently shows this byte advancing during object creation. Preserve its actual predicate rather than naming the messages a universal synchronous memory-write API. For a state4 resolved owner, the branch reaches the verified list append/remove/rebuild endpoints; for other states the original serialization policy remains observable.

On that immediate path, an added GUID enters the existing upgrade bookkeeping viaDD4380 and DD44B0; removal usesDD4180 and its dependent-upgrade cleanup. DD47F0 reconciles the actual asset-reference vector consumed by ordinary projectile selectorCF7070. The override's first-nonzero UseProjectile ordering is thus still determined by the resulting native list, not by an invented persistent second BasicAttackType.

This closes the exact receiver/mutation join left open in the items packet and in the older Python function-surface description of AddUpgrade/RemoveUpgrade frames. It does not certify network delivery, authorization, a multiplayer-safe script API, exact thread scheduling, every object readiness producer, queue cancellation or save persistence. Missing-object handling and a message-handled return must not be reported as a successful projectile override.

### Evidence

queued-receipt pins the literal front, exact bounded original dispatch instructions2A966C..2A96A4, complete handler originals/all chained fragments, and the matched parent item/source packet. The large dispatcher rendering is retained as a complete3428-line page group with identical hashes on two consecutive passes; the initial partial discovery rendering is explicitly excluded. Only the two selected branches are promoted semantically; complete output does not certify all unrelated dispatcher cases.
