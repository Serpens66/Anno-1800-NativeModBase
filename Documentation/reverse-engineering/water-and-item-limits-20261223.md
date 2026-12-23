# Water navigation and weapon reach

## WorldManager water and coastline grids

Both pinned EXEs, Ubisoft/Steam, hexadecimal RVAs and offsets. Static PE and Capstone inspection in this section. The binary SHA-256 values are b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535 / c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7.

- 22E860/231C50 returns the selected context's +4C8. WorldManager constructor 28E3A0/291690 installs vtable 5071340/50749B8. It assigns separate 20-byte packed grid objects at +70 and +78 (28E5C3/2918B3 and 28E5E4/2918D4). Grid +8/+C are DWORD dimensions, +10 the DWORD row stride and +18 the storage pointer. The in-bounds bit for nonnegative integers is word[y * stride + (x >> 5)] mask 1u << (x & 31).
- Native debug labels at 30EEA2/312192 IsWater and 30EEEF/3121DF IsWaterPadded select respective callback slots 50B4A38/50B80C0 plus 10 and 50B4C30/50B82B8 plus 10. Readers 454870/457BF0 and 4547D0/457B50 truncate the two floats to integers and query +70 and +78 respectively. **Set bits suppress the water color.** Invalid coordinates and missing storage also have a display fallback and cannot establish water availability.
- Archive slot +A8 at 28EFF0/2922E0 names +70 Water, including 28F051/292341 via 2B33B0/2B66A0. Separate fields include RiverGrid and AirBlockerGrid. No corresponding +78 Water archive field was identified here. 28F780/292A70 combines a clear or unavailable +70 bit with a separate negative terrain height test from argument four +78 via 116C350/116FCF0. This separate height test is absent from the padding producer.
- Vtable slot +70 at 28F700/2929F0 tests global byte 62D09D0/62D5CA0, conditionally calls 2940A0/297390 at 28F71E/292A0E and clears the byte. A [second call in another executable section](water-updates-and-current-range-20261223.md#independent-update-paths) also reaches this producer. The producer takes dimensions from +70 and initializes +78 through 1F76FD0/1F7A980. At 2941AC/29749C, object enumeration 887C90/88B5E0 requests property 17B. Its vtable contains CoastLine name D1B750/D1F0F0 and ID D1B790/D1F130 at 5120078/5123708 and 51200D8/5123768 respectively.
- Callback 2C2B30/2C5E20 checks property +8 and iterates +10..+18 in C-byte records. The third float drives approximate direction arithmetic, scaled by 3.0 and added to the first two coordinates. Truncation and bounds checks precede OR into a temporary grid at 2C2C64/2C5F54. Either a +70 bit or one of these coastline bits seeds distance zero at 294212/297502 onward. Forward and reverse orthogonal neighbor passes cap distance at four. On a square grid the +78 bit is set for Manhattan distance at most three and cleared otherwise (29438A/29767A, 2943A6/297696). Loop bounds cross width and height in this code. Rectangular equivalence is unverified.
- This producer has base-map and coastline inputs. Its +78 grid is a distinct intermediate layer. It does not by itself establish the final pathfinder result, a reachable route, or permanence across updates. Initial population of every +70 bit, the trigger writer, possible additional writers and live rebuild timing remain open. No game, save or multiplayer test.

## Water layer producer and final grid

The paired [navigation controls](water-building-reachability-20261223.md) establish Water as class zero. Addresses and offsets below are hexadecimal, Ubisoft first, Steam second. Compared local Capstone sequences with relative transfers and RIP targets normalized and checked the selected cross-references separately.

- 8C7B9F/8CB4EF installs callback vtable 506B708/506ED58 on the object kept at manager +228. 8C9A32/8CD382 passes it to 1BDF2C0/1BE2C80. At 1BDF30D/1BE2CCD it goes into TLS context +10. Configuration and fallback layer records map class to index at manager's planner +A8. Scale table 51DE6F0/51E1D90 starts with 1 for class zero.
- 1BDDD5F/1BE171F requests rectangular updates for selected mask bits. 1BDE970/1BE2330 looks up the layer, multiplies the rectangle by the layer scale and dispatches through 1BDF2A0/1BE2C60. Case zero leads to 1BDEB7A/1BE253A, callback slot +10, 211F30/2152D0.
- The callback obtains the world via 22E860/231C50. A set world +78 bit marks a cell blocked. Otherwise C63BF0/C67590 examines a 5 by 5 neighborhood via world +40. A byte from its +8 grid selects a 64-byte entry from +278. Mask 8 at entry +34 can also set the block. The callback then processes a nonempty vector of 64-byte records via 213CE0/217080. No assumption of permanence for these contributions.
- **A final pass can clear the result.** At 2120E0/215480 read world +A0 using each coordinate shifted right three bits. An in-bounds clear coarse bit clears the output at 212168/215508 even for an earlier set bit. 293AB0/296DA0 builds the coarse grid using a property 112 query and a separate tiled WORD input from context +208. The selected positive branch sets coarse cells within squared index distance 16. The mask is a separate condition. Do not equate any single upstream bit with the complete runtime decision.
- For fine and coarse bitmaps the width and height are DWORDs +8/+C, stride in DWORDs +10, data pointer +18. An in-bounds nonnegative coordinate uses word y times stride plus (x >> 5), bit x & 31. Ensure a valid context, ready data, coordinate system and matching revisions before interpretation. The native fallback on absent data cannot establish permanent exclusion.

### Runtime cell encoding

1BDED60/1BE2720 selects DWORD 3FFFFFFD for a set output bit. Otherwise the low 30 bits become 3FFFFFFE. 1BDEEDC/1BE289C writes through grid slot +20. The region pass at 1BE0F60/1BE4920 skips cells whose low pair is 1, resets others and dispatches region assignment via +48. The region ID in bits 2–29 is separate from blockage.

The constructors at 1BE0840/1BE4200 support supplied storage and three local layouts. Dense vtable 51DFA88/51E3188, sparse 51DFB78/51E30B8 and 51DFAE0/51E31E0 all test (cell & 3) == 1 at slot +18. Dense 1BE06A0/1BE4060 directly indexes +38 without bounds checks. Sparse 1BE0760/1BE4120 uses 16 by 16 pages from +48 with stride +3C. Missing pages synthesize the blocked value. 1BFFB40/1C03500 delegates the read to +10. None of these predicates carries provenance or a permanence guarantee.

### Offline controls

Local Bounds.cpp SHA-256 c31175686f594ca0a9f6e01553c4feefd6e5dfc2d470ab939e363f5f2edee6c1. MSVC x64 /O2 /fp:strict, original routines via OfflineImage and the [pinned images](../reference/nativefixes-combat-audit-20261214.json). For both dense and sparse slot +18 vary low and high pairs independently across all four values at (3,2) with middle bits 1234 hex. Only low pair 1 returns true. An absent sparse page at (19,2) also returns true. All 33 expectations passed per image. No world startup, real grid updates, route traversal or ship placement tested.

## Ordinary range, temporary changes and independent item attacks

Static source review, 2026-12-23. This is the extracted main export under `data/config/export/main/asset`. Line numbers below are in `assets.xml` unless another file is named. The five input hashes match the existing 2026-12-14 combat audit. A streaming XML pass indexed 96,102 records with `Values/Standard/GUID`, followed their BaseAssetGUID chains and checked the corresponding template and property defaults. The counts concern authored scalar fields. They include scenario and quest assets irrespective of availability in a particular save.

**108 is the highest configured ordinary base attack range in this export.** It does not bound the upgraded range, the command distance of item actions or their area damage. The native LOS cache expansion cap of 108 is a distinct integer parameter. A negative query alone gives no proof that an obstacle rather than coverage prevented the shot.

### Ordinary range and equipment

`Attacker/AttackRange` and `LineOfSightRange` are separate floats (properties-toolone.xml 11046–11062). The range upgrades are separate Upgrade fields (61209–61256). The default Attacker has LineOfSightRange 35 and no explicit AttackRange (properties.xml 2164–2173). HarborBuildingAttacker supplies AttackRange 40, WarAirShip supplies 50/60, and a warehouse template supplies 72/72 (templates.xml 3733, 6686–6687, 37034–37035). Individual assets can override them.

| Control and source | Effective base data | Consequence |
| --- | --- | --- |
| Monster Guns 1010524 (515108), 101571 (558801), 102450 (569895), 80036 (570415) | All four have 108 attack and 108 sight with projectile 101955, Arc and explosion outer radius 8 (631985). The second and fourth use empty Attacker blocks inheriting 1010524 and 102450 respectively. | These are the only four base AttackRange values above 92. A direct-node scan misses two. The pirate pair uses the Warship default, the player pair uses HarbourTower. |
| General of the Army 191442 (1384320, 1384379–1384386) | HarborOffice item with +10% attack and +10% sight. Effect target pool 191443 (1355107) contains both player guns 1010524 and 101571, neither pirate gun. | For an applied modifier the nominal ordinary range is 108 × 1.10 = **118.8**. An area effect can reach a gun without a ship item socket. |
| Battle Cruiser 100442 (604624) | Water ship, TurretFixed, 84 attack and 100 sight, four sockets allowing Ship, SteamShip and Warship. 102033 is an ordinary Arc projectile (631901). 80025 (627541) inherits the same base range from 100442. | 84 is the highest authored range among the Walking attackers. With 191610 and 191840, each +15% attack and sight, nominal attack becomes **109.2**. Adding 111131 (+15%) and 191604 (+10%) gives **130.2** if all four are active. |

These calculations use the ordinary positive-base formula of 20677C0/206B170 documented in the water-building reachability audit. They show candidate inputs consistent with socket types and declared exclusive groups. They are conditional arithmetic, with no live proof of simultaneous availability, equip acceptance, range rounding, sight coverage or damage. The ship example uses only one telescope. Combining all telescope tiers would ignore their shared exclusive group.

The main export has 16 positive or negative nonzero AttackRangeUpgrade records. Fourteen also set LineOfSightRangeUpgrade. Their complete scalar breakdown follows.

- HarborOffice item 191442 as above. Ship specialists 191604/191605/191606 grant +10% to both and 191610 +15% to both (1388919–1389429). Vehicle items 191838/191839/191840 grant +5/+10/+15% to both and share Telescopes (1399551–1399716). 191610 and 191840 inherit Ship allocation from their templates (templates.xml 29885 and 30262).
- Specialist 111131 (2753977) adds +15% attack without a sight increase. AirShip item 2226 (4489733, 4489788) supplies Value 10 without an explicit Percental or sight field. Do not silently interpret it as +10%.
- Passive Warship specialists 111126–111128 (2753695–2753890) cut attack by 50%, sight by 50/45/40% and select projectile 111134. Their item group is AutoAttackProjectile.
- Warship self actions 192430/192433/192434 (1400964–1401087) reference VehicleBuff 191861/191870/191871 (1341437–1341566) through ActiveBuff. All three buffs reduce attack and sight by 50% and select 102405. The configured durations are 10000/20000/30000. These use NOACTION and Self without an explicit SpecialAction projectile. A base-84 gun could have nominal range 42 during the isolated effect and 84 after expiry. Rejecting a target permanently from a temporary reduction would outlive the reason for the rejection.

### Special actions and projectile identity

ToolOne defines ItemAction/ActionDistance as a float measuring maximum ship-to-target-position distance (55092–55096). ItemAction/ActiveBuff references Buff (55134), SpecialAction/Projectile references Projectile (55532), and AttackerUpgrade/UseProjectile replaces the normal auto-attack projectile (61230). Their execution and expiry paths are distinct in the native item audit. The ItemSpecialAction template supplies NUKE and TargetRadius unless overridden (templates.xml 29847). The main export contains 28 nonzero SpecialAction projectile references, including 21 NUKE, five PLACE_MINE and two KAMIKAZE. Nineteen have an additional ActiveBuff with UseProjectile. These counts do not imply that an attack order activates an item.

| Source | Explicit action | Separate ordinary-fire implication |
| --- | --- | --- |
| Mortars 192164/192165/192166 (1400548–1400722) | Distances 50/60/70, projectiles 102494/102495/102496, water target 2001747. | Buff 193242 selects 111144. Campaign 191481 (652144) uses 102494 at distance 40 without this buff. |
| Torpedoes 192185/192186 (1403784, 1403843) | Distances **120/140**, water target 501575, HomingStraight projectiles 192188/192189 with outer radius 4 (631482, 631561). | Buff 193240 selects 111142. The action distance does not increase ordinary attack range. |
| Warship rockets 1516/1517 (4488286, 4488352), scenario AirShip item 102158 (4671020) | Distances **165/165/200**, target 2001744, barrage counts 10/18/75. All use 1518 with explosion outer radius 8 (4369726), no ActiveBuff. | Rocketboat 7080 (604367) uses that very same projectile as its ordinary weapon at **74** attack and 100 sight. A projectile GUID does not identify the operating range or the originating action. |

The target assets differ. 2001744 (2420201) uses PositionCheck Always, 2001747 (2420229) and 501575 (2420484) use Water with different building/pirate match flags. Range plus explosion radius is no guarantee of a valid action, collision or permitted damage. Socket eligibility, actual item state, target selection, terrain, projectile motion and impact masks each retain their own checks. No bound follows for modded assets. The separate PC-suffixed export is not merged into this census or assigned to a storefront. There was no gameplay, save or multiplayer test.

### Main input fingerprints (SHA-256)

- assets.xml `08b6cc7023aa1d834f2e6c2042848a3b3e2f13fcc44735a6248f6b6622d42c6a`
- templates.xml `099e887c72f97e3a443944e90d45ea544a3d83dd3dd440bf1e420ed709a187f8`
- properties.xml `a9d10e0c450908ab8f7fb15d29852996a912eea536ccda7855f175cfd972c200`
- properties-toolone.xml `bf8b81d19a54ab1e7086bc7d47e0239857335422cec6e299b527ef77d462593b`
- datasets.xml `814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48`

## Item action distance and building damage

Static original-code review, 2026-12-23. Hex RVAs and offsets, Ubisoft first, Steam second. Rechecked both executable and five main XML hashes against [the combat receipt](../reference/nativefixes-combat-audit-20261214.json). Capstone matched the selected range checker (139 instructions), distance getter (18), object-distance helper (44), SpecialAction launcher (242), endpoint (212), explosion radius (125) and target geometry (156) across both images after normalizing relative transfers and RIP references. The calls below were checked separately. No gameplay, save, multiplayer or modded equipment test.

### Command admission

The XML binder at 229223F/2295BEF names ItemAction.ActionDistance, a float at +1C (properties-toolone.xml line 55094). 13C03A0/13C3D40 resolves the item GUID at command+A0 through the asset registry and ItemAction getter 2024AE0/2028490. It returns the float in XMM0, zero on a lookup miss. The checker itself rejects missing ItemAction before that helper.

The sole direct checker call is 13BD976/13C1316 to 13BE6C0/13C2060, with command, source and optional target object in RCX, RDX and R8. AL reports admission. For ordinary finite position inputs including NUKE and PLACE_MINE, the code at 13BE781/13C2121 compares squared XZ distance from source +40/+48 to command +60/+64 against this squared limit

    source[+30] present: max(0, ActionDistance + FLOAT[source[+30]+3E0]) + 0.1f
    source[+30] absent:  0

Equality passes. The +3E0 float comes from the current source, not a constant extracted from the item. Missing source fails. REPAIR, DRAG and BUFF_OTHER with Target scope take object-specific branches. DRAG also requires property 146 and has additional effect setup. The shared object branch accepts identical valid objects or checks two centers against 8E9970/8ED2C0. With both +30 pointers and both Selection assets present, that helper returns max(0, sum of both +3E0 floats plus the larger Selection float +30) plus 0.1f, otherwise zero. BUFF_OTHER with TargetRadius follows the position branch.

Phase 0 of command +68 checks the current socket and target requirements before the distance call. On failure it can request approach at 13BD9E8/13C1388 (object coordinates, zero) or 13BDA1D/13C13BD (command coordinates, raw ActionDistance) and pass decimal 1000 to 13B2910/13B62B0. On success 13BD999/13C1339 calls the interaction setup and advances to phase 1. The later activation path sets phase 2 at 13BD8C0/13C1260. Phase 2 calls ExecuteInteraction at 13BD7F4/13C1194 without repeating the phase-0 distance check.

### Projectile endpoint and explosion

The [independent SpecialAction path](combat-both-items-20261215.md) calls 13C0420/13C3DC0 at 13BEF26/13C28C6 or 13BEF4A/13C28EA. The endpoint helper 13C07E0/13C4180 starts with command XZ. If available, it adds the pair from 263C30/266F20 scaled by signed SpecialAction.ActionRadius DWORD+38 (binder 20DD291/20E0C41). Only the branch selected by manager DWORD+10 equal to 1 at 13C08BD/13C425D transforms the point and reads raw ActionDistance again at 13C098A/13C432A. If horizontal distance exceeds it, the code scales a normalized three-dimensional displacement by that distance from current Mesh or fallback object coordinates. The other branch skips this clamp. Subsequent Y adjustment and flight are separate. A range check at admission cannot bound movement during a delayed barrage.

At D8BFE2/D8F982 the explosion reads effective OuterDamageRadius via 22094C0/220CE70. Exploder float +2C (binder 220975D/220D10D) combines with the projectile's current UpgradeList. ProjectileUpgrade 348 contributes signed WORD+14 as flat or percentage by BYTE+16. The sum of percentages applies to the flat-adjusted value, with sign clamping for nonzero base. The extra 6 at D8BFEF/D8F98F only enlarges the initial query.

At D8C158/D8FAF8 the separate geometry helper D8CE40/D907E0 receives output, candidate, projectile XZ pair and effective radius in RCX, RDX, R8 and XMM3. With no Walking, D8D023/D909C3 uses horizontal center distance and zero additional extent. The output validity byte +8 requires distance at most the effective radius. A resolved Walking shape can use segment distance and extra extent instead. [Mode 2 and later impact checks](combat-enum-impact-routing-20261215.md) still apply. Thus an immobile building has a bounded distance **from the actual explosion center**, not necessarily from the commanded point.

In main assets.xml, Warship items 1516/1517 (lines 4488290 and 4488356) specify ActionDistance 165, ActionRadius 8, StopMovementOnInteraction 0 and projectile 1518 with base OuterDamageRadius 8 (line 4369755). Target 2001744 specifies PositionCheck Always, whereas mortar 192164 uses 2001747 with Water. These examples do not establish inventory, valid placement, all active effects, flight or damage. No universal rejection radius follows from the largest XML ActionDistance. A conservative bound from a fixed source to a building would additionally need bounds on source displacement, endpoint variation, actual impact displacement and effective splash for the admitted actions.

### Spread and splash controls

The pair generator 263C30/266F20 calls 1FA5CE0/1FA9690 three times with float arguments 0 and 1. The high DWORD of an unsigned DWORD times 1000001 divided as float by 1000000.0 gives each scalar. The second and third draws sum to a radial factor folded at 1 via 2 minus the sum. For finite ordinary round-to-nearest arithmetic this lies in [0,1]. The first draw times 2π minus π supplies angle a. Angle b adds π/2 and wraps above π. The original component function uses x times 1.2732394933700562 minus abs(x) times (x times 0.40528470277786255), with single-precision operations. The two components are multiplied by the radial factor. The resulting direction approximation is not a unit vector.

Compared 66 generator and 32 scalar instructions and the float constants in both images. Bounds.cpp above enumerated all 1000001 angle inputs in a strict float model with radial factor 1. The largest vector length was 1.0606604247. For ActionRadius 8 the local spread contribution alone can therefore require an allowance of about 8.49. This envelope concerns the modeled pre-clamp offset before coordinate addition. It does not account for coordinate rounding, alternate math settings, movement, flight or explosion. No live random state was used. The offline fixture also called original 22094C0/220CE70 with base 8 and synthetic inline 348 assets. No list, empty list, then cumulative flat +2, +20 percent and -50 percent returned 8, 8, 10, 12 and 7 respectively on each image.
