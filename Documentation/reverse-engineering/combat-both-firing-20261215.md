# Both weapons: the existing operational type switch and ordinary fire

Read with the [Both lifecycle and weapon continuation](combat-both-lifecycle-20261215.md). The [machine receipt](../reference/combat-both-lifecycle-20261215.json) pins this maintained chapter and its original evidence packet. Raw local research filenames mentioned below identify ignored task artifacts, not portable prerequisites.

This additive original-Ubisoft audit distinguishes a weapon able to attack ships and air targets from the separate Both construction-defense accounting. All RVAs/offsets are hexadecimal; type/mode ordinals are decimal. Original EXE21.35902.2.34203 SHA256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, preferred image base140000000. Fresh read-only Binary Ninja Free6.0.10905 view33, exact original PE instructions and the local notes/source packet support the selected positive contracts. No native body or game was executed.

## The user's remembered notes and their native counterpart

The local research note HowTo.xml around lines2596..2610 explicitly proposes that a HunterAirship also uses BombardierAirship internally, despite having no second XML BasicAttackType. It reports that changing the Bombardier permission row changes HunterAirship mortar damage against buildings. Never Fixed vanilla Bugs.txt around lines271..278 contrasts that mechanism with the later Flak untargeted-mask workaround. SharedMods/shared_AttackerEverything comments separately note the Bombarder-based automatic-search limitation. These are user observations/hypotheses, not decompiled engine declarations; the current receipt hashes them separately from Vanilla code/data.

The actual counterpart is13B1770, called by13B14C0 before its permission lookup. The source has a **single configured BasicAttackType WORD** in asset Attacker+10. The resolver can replace that one configured identity for a particular operation:

| Resolver input | Effective source type and validity |
| --- | --- |
| mode2, runtime Seamine164 present | Seamine5, valid1; takes precedence over Bombarder. |
| mode2, no Seamine164, runtime Bombarder13D present | BombardierAirship2, valid1; the ordinary Attacker is not needed for this branch. |
| Other admitted route with runtime Attacker13C and valid asset Attacker | Configured BasicAttackType WORD10, valid1. |
| Runtime Attacker but failed asset/property resolution | FFFF, valid1, subsequently rejected by the ordinary domain guard. |
| No admitted special component and no Attacker | valid0; do not read an independently initialized type from this branch. |

Thus a WarAirShip with configured HunterAirship1 and Bombarder13D can be evaluated as1 for its normal targeted weapon and2 for its mode2 explosion damage. An AirShip with Bombarder and no Attacker can still take the mode2 branch. This confirms the operation-dependent mechanism behind the note, rather than a runtime array of two interchangeable normal weapons. Merely overriding a projectile does not change BasicAttackType, add another ordinary AttackType or neutralize the automatic target-family restriction.

For a ground Flak ship without Bombarder/Seamine the same mode2 resolver falls back to Flak4. In the supplied balancing, that row's Untargeted column admits ground Ship/HarbourBuilding/Seamine, while its targeted columns admit Airship. This is a different mechanism: additional permissions on row4, not a second configured source identity. The selected code proves the two mechanisms; it does not prove a developer's intent or reconstruct an unprovided pre/post executable pair.

## Exact mode selection and the normal-fire leak

13B14C0 takes RCX=source game object, RDX=target game object, R8D=mode. It resolves source/target categories and MilitaryFeature, validates them independently of mode, then dispatches the six-entry DWORD-RVA table at13B1754. Original target-state, ruin/blocking and diplomacy checks still follow an admitted permission bit. A false return is not solely a category mismatch.

| Mode | Selected permission column |
| --- | --- |
|0,3,4|TargetedAttack, row+10. |
|1|TargetedAutoAttack, row+14; retain the existing target-Harbour/record230 special reroute to4. |
|2|Untargeted, row+18; also enables the source substitution above. |
|5|Union of all three columns; it does not identify whether the actual shot is an item or a normal projectile. |

Concrete consumers now freshly joined are:

| Native path | Permission and implication |
| --- | --- |
|2C32D0 group eligibility|Iterates selected weak-object rows and calls13B14C0(member,target,0), returning true on the first eligible member. It does not require every member to be eligible. The full UI-to-command marshalling is a separate frontier. |
|D28750 ordered-target setter|Structural object/session/blocking/Walking checks, then stored queue target and primary update; no direct13B14C0 call or Bombarder-family query in the selected complete body. |
|D298D0 retention|Calls13B14C0(source,retainedTarget,5), then existing reachability/range logic; canonical clear is throughD28750. |
|D29F40 recent-attacker shortcut|Calls mode3 before falling back to CF7B40 and ranking. |
|CF69C0 primary fire admission|Calls13B14C0(source,primaryTarget,5) atCF6A37; result controls the compound output bit8, independently of range/turret/map/LOS bits. |
|CF5FE0 secondary fire admission|Calls mode5 atCF67DE, retains separate geometric/LOS/cooldown tests, then ordinary launchCF8510. |
|18D97D0 ISquad::TickDestroyTask|The retained first-unit gate uses mode5 at18D9A8B; successful selected flow can reach18D3840 RequestAttackWithAllUnits. This is not a proof of per-member targeted filtering across every fleet transport path. |
|107BEE0/107CF10 AI candidates|Selected original mode0 calls; different MilitaryAI consumers do not all use the same union semantics.107C300 has warning/protected reconstruction and is not promoted as a full semantic CFG. |
|D8BD60 explosion|Mode2 damage eligibility; item/explosion identity is separate from target retention. |
|D8B3A0 direct hit|Selected full body applies damage throughCE8690 without another13B14C0/13B1770 call. It still requires a runtime Attackable and its own effectivity/damage inputs. |

This positively explains why Untargeted permission can influence a **normal** Flak shot after a ground target has been installed: retention and primary fire use the union, and a plain direct-hit projectile does not redo a targeted-category check inD8B3A0. Flak2037 is a plain Cannon/Arc Projectile without Exploder in the supplied data; ground fire cannot categorically be attributed to hidden ordinary splash damage. This is a closed selected native path, not an observed successful shot or proof that every player/AI order reaches it.

The original direct13B14C0 frontier has13 indexed sites. The receipt retains instruction-aligned callsite windows and canonical unwind owners; those windows are not automatically branch-complete register provenance for every caller. The positive modes in the table are joined to their selected bodies and original instructions.13B1754 is table data, not code. CF7030 has one indexed direct caller, CF7B40; its full body reads the same one asset WORD10 or returnsFFFFFFFF.

## Automatic Both discovery is still a separate change

CF7B40 requires candidate Attackable13B and creates a Bombarder13D child: configured source1/4 requires13D, other existing source types exclude13D. The property filter is independent of the target AttackableType Airship bit and independent of the mode2 source substitution. The inspected composite is AND; making the whole query OR would admit candidates which fail mandatory checks.

For a registered Both weapon, neutralize only this family child while retaining Attackable, CanAttack, participant/session/spatial and applicable visibility/mobility filters. The earlier target-search dossier owns the exact descriptor allocation/copy/callback/shape lifetime. This new audit does not reinterpret protected CF7B40 Pseudo C as complete; original admitted compare/descriptor sites and the earlier exact dispatch evidence remain authoritative.

## A ship able to shoot both families does not require two basic types

The concrete extension contract is one distinct registered source identity whose **normal targeted and targeted-auto masks both admit the intended ship and air categories**, plus Both automatic discovery. Keep its ordinary target retention, range, LOS, cooldown and launch gates. A new source row can still have a deliberately different Untargeted mask for explosions. On a Bombarder carrier, mode2 still substitutes old2 unless the extension explicitly changes that operation-dependent mapping. The new enum parser/layout/identity obligations remain those of the prior combat extension specification.

CF8510 selects one effective ordinary projectile through CF7070, which reads base ProjectileAsset and the first nonzero active AttackerUpgrade.UseProjectile override. Its selected full export does not add another independently configured BasicAttackType. One weapon accepting two target families is therefore distinct from two independent weapon batteries, per-target ammo, different fire rates or two simultaneous reload clocks; those would need additional native weapon-state work not established here.

For unchanged vanilla Flak, imposing mode0 everywhere would also remove valid Untargeted item behavior. A precise normal-weapon correction must preserve the separate item/special-action source and projectile-override lifecycle and choose the permission appropriate to that operation at the verified source boundary. Merely labeling every mode5 decision 'item', identifying item provenance by projectile GUID alone, or deleting a shared Untargeted column does not supply that contract. The companion item dossier closes the actual action/override paths and their limits.

## Evidence and acceptance boundary

The current packet retains18 original unwind owners with chained fragments,13 direct-call windows, the mode jump table and the three hashed note sources. Complete selected exports and a consecutive hash-stable full CF8510 pagination are recorded; a failed guessed107C000 query is excluded, and its actual canonical owner107BEE0 is used. Guided/protected exports remain discovery where explicitly stated.

Future acceptance needs normal Both autonomous acquisition and explicit orders against Ship/Airship controls; source1 versus mode2 source2 on Bombarder, no-Attacker Bombarder, Flak normal/direct versus Exploder/item paths, override installation/expiry, source loss at impact, range/terrain/height, retained orders, saves and peer determinism. Static call reachability and a permission bit are not a successful firing/damage observation. There was no mod/host/game code edit, original-body execution or game/save/MP certification.
