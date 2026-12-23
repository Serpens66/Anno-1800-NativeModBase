# Water updates and current weapon range

## Lifetime of WorldManager Water

Static inspection of both profiles in the [water and weapon audit](water-and-item-limits-20261223.md) with pefile and Capstone. RVAs, masks and offsets are hexadecimal, Ubisoft/Steam. Archive selectors below are decimal.

- Constructor 28E3A0/291690 allocates a separate empty grid at +70 (28E5C3/2918B3). Width, height, stride and storage start at zero. The initializers at 28EE23/292113 and 28EEB8/2921A8 address +80 and +88. Teardown at 28E9CB/291CBB releases +70 via its first virtual slot, clears the pointer, then handles +78 separately.
- Vtable slot +A8 at 28EFF0/2922E0 dispatches on DWORD [R8+10] minus one via 28F5E4/2928D4. Selectors 1 and 2 reach 28F051/292341, 8, 17 and 18 reach 28F0B0/2923A0 and 9 reaches 28F1EC/2924DC. These sites supply the +70 grid as Water to 2B33B0/2B66A0. Selectors 7 and 11 include RemovedProps at +80. These two branches do not directly update +70.
- The full Water read requires nonzero archive byte +40 and a successful field lookup (99350 both). Grid serializer 1F770B0/1F7AA60 transfers x and y into +8 and +C, frees the old +18 storage and clears its pointer. 1F76FD0/1F7A980 computes DWORD row stride ceil(width / 32) for nonnegative dimensions and allocates storage. The bits transfer requests stride times height times four bytes. At 9BC00 in each profile the read branch skips the copy on missing data or mismatched byte length. 9BC6E copies from record +8 on success. A zero archive byte selects output. This is a demonstrated population and replacement path. Allocation alone does not establish a successful read.
- Selectors 15 and 19 reach 28F197/292487, with Water in R8, destination +70 in R9 and placement context [original R8+18] in RCX. 7284F0/72BDB0 returns immediately on output. On input it reads a temporary grid, truncates the placement coordinates at +8/+10, and uses 727F00/72B7C0 to classify angle +20 against quarter turns. Transform branches precede application to the existing destination. Without a +68 mask the call at 72862D/72BEED reaches 1F77670/1F7B020. With a mask 728626/72BEE6 reaches 1F777A0/1F7B150. Both can set **and clear** destination bits (1F77766 and 1F7776D / 1F7B116 and 1F7B11D, masked 1F7793E and 1F77945 / 1F7B2EE and 1F7B2F5). This can alter contents while preserving the destination pointer.
- The literal storyisland_01, _02 and _03 comparisons at 71E880..71E8E0/721B60..721BC0 lead to the same keyed collection helper 1477F0/148770 on matches. No direct Water write appears in that branch. A bounded scan of direct getter calls and candidate context +4C8 loads followed simple register copies for up to 1200 bytes to the first +70 use. It found bit tests including 2132EF/21668F, 273461/276751, 8EF2F7/8F2C47, CFA8F7/CFE297 and EA7273/EAAC13. No gameplay writer was identified by this scan. This is a heuristic search that can miss branches, indirect transfers, aliases, stored references or other writers.

The examined Water layer is archive-backed map data with demonstrated replacement and partial placement. The first selector used for every new game, scenario, story transition or save, the scheduling of partial writes, and immutability during a running session remain unproved. A pointer match cannot prove that the contents are unchanged. No live game or save round trip was performed.

## Independent update paths

The earlier scope missed a second direct call to 2940A0/297390. In another executable section, unwind-covered code at 6972980/F416860 calls 22E860/231C50, then the padding builder at 6972997/F416877 and 8A3E20/8A7770. This call has no intervening global-byte test. A scan for direct RIP-relative references to 62D09D0/62D5CA0 identified the test and reset in 28F700/2929F0. No setting instruction was identified by that scan. The byte is not a verified revision counter. This does not prove execution frequency or exclude indirect access.

World slot +B8 at 28F910/292C00 separately calls the coarse +A0 producer at 28F94F/292C3F. Its enumeration callback at 2C2CD0/2C5FC0 tests Blocking.RemoveFromWater (+32) via 2007AE0/200B490. It collects rectangles for the temporary mask. This is distinct from Blocking.BlockWater (+31). Compare the XML bindings at 207381E/20771CE and 2073834/20771E4.

### Object-driven invalidation

- D018C0/D05260 takes the blocking component and a flag in DL. Owner state, nonempty bounds, optional expansion and layer contributions matter. A true BlockWater at D019F5/D05395 adds mask 81, covering Water bit 0 and bit 7. The flag selects which mask field receives this value. The union enters planner +D0 at D01A89/D05429 and the path at D01B22/D054C2 can append a 1C-byte rectangle record to the vector referenced by planner +C8 or merge work.
- The consumer at 1BDDAE0/1BE14A0 iterates +C8 records with stride 1C and calls 1BDDB90/1BE1550 at 1BDDAF0/1BE14B0. The drain resets +D0 at 1BDDB52/1BE1512. The work mask therefore cannot identify every change between two samples. Phase guards precede the per-layer dispatch at 1BDDD5F/1BE171F.
- During the preparation callback, property 112 objects can feed the vector at callback +18 via 21125C/2145FC, class zero. D00FA0/D04940 checks runtime flags, BlockWhileInvisible on one branch and BlockHarborFeedback (+34). The zero case selects shape +C0 relative to owner +30 and requires positive dimensions. The [Water callback](water-and-item-limits-20261223.md) consumes that vector before final coarse clearing. A changed route therefore does not require the base Water bitmap to have changed.
- Compared corresponding instruction sequences, jump-table cases and selected targets in both images. These are selected static paths. A quest-to-deletion-to-update call chain, callback timing relative to attacks, complete shape coverage and the fate of a specific route remain unverified.

## Campaign water blocker and test candidates

Static review, 2026-12-23. Sources are the extracted main export under `data/config/export/main/asset`. The file hashes are listed in [the range notes](water-and-item-limits-20261223.md).

**Follow A Smuggler** (150860, CQ251, Chapter 2) has an explicit water-blocker deletion. In `assets.xml` 773383–387, 773598–618, 773626–648 and 773702 the main quest uses `OnQuestEnd` → `ActionDeleteObjects` → `ObjectFilter/ObjectGUID=101831`. The earlier success list is empty. The quest dependency 180023 is Europe_Session (1255774–575). Story text 12964 mentions smugglers near Madame Kahina's harbour (237141–148). That is a narrative clue only. The deletion filter itself supplies no coordinates, island or session. See `templates.xml` 118–124 and `properties-toolone.xml` 519–544 for the action and filter.

101831 is CampaignBuildWaterBlocker (`assets.xml` 597843–865). It sets OnlyVisibleInEditor and references cube_16x16_waterblocker.cfg. Its StaticBlockingObject template supplies **BlockWater=1** (`templates.xml` 7966–974). ToolOne 8606–617 explicitly warns against trapping ships. The referenced cube file was absent from this extraction. Neither its name nor the quest text establishes a footprint, a closed channel, an obstructed shot or even a matching instance in a given save.

**Other controls for mod tests**

- 1003594 has the same template with DisableBlockingByDefault=1. 1003288 inherits BlockWater, RemoveFromWater and BlockWhileInvisible from RemovableWaterBlocker. 1003352 shares the placeholder mesh but its StaticEventBlockingObject template has no Blocking property (`assets.xml` 597733–803, `templates.xml` 7899–912 and 7977–983). Invisibility alone is insufficient evidence of passability (ToolOne 8652–653).
- ActionSetObjectVisibility has separate Visibility, EnableBlocking and AlsoSetGameLogic fields (ToolOne 7072–7090). Trigger 120342 sets the first two to 1 for state_01_mansion (`assets.xml` 3354063–089). This demonstrates the XML switch only. No ship passage is established by that example.
- IceFloe 100809 sets BlockWater=1, DeactivationDuration=20000 and BlockingDistanceFromShip=10 (`assets.xml` 587729–759). ToolOne 11725–746 describes proximity-based removal. IceFloeDestroyer has DestroyRadius=5 in `templates.xml` 5783 and 5863–865. No IceFloeDestroyer reference was found in the main assets.xml. A playable icebreaker interaction remains unverified.

For a save before CQ251 ends, first locate an actual 101831 instance and establish whether a ship can reach the opposite side. Compare the same pending order and a fresh order after confirmed deletion. Record movement, sight and firing separately. XML alone supplies no native cache invalidation or order lifetime evidence. No game test was run.

## When to read current weapon and item range

Static original-code review, 2026-12-23. Hex RVAs and offsets, Ubisoft first, Steam second. Both executables and the five main XML inputs matched [the combat receipt](../reference/nativefixes-combat-audit-20261214.json). Capstone matched each range calculation (125 instructions), the change check (213), vector reconciliation (380) and queue range selection (39) across profiles after normalizing relative transfers and RIP references. The calls, field names and constants below were checked separately. No gameplay or multiplayer timing was observed.

### Three different checks

| Question | Native source |
| --- | --- |
| Is the ordinary weapon in range now? | CF7230/CFABD0 receives a live Attacker in RCX. FireTick calls it at CF63AA/CF9D4A for the squared XZ comparison and again at CF6517/CF9EB7 for scheduled candidate search. Launch separately calls the underlying range calculation at CF86CF/CFC06F for distance normalization. |
| Which distance applies to discovery or retention? | D27F00/D2B8A0 returns -1 for missing owner or Attacker. It selects current AttackRange when queue BYTE+29 equals 1 or the source lacks Walking. Otherwise it selects current LineOfSightRange via CF6FC0/CFA960. D29D58/D2D6F8 reads LineOfSightRange for a conditional retention test. Neither distance is itself a clear shot. |
| Is there a clear ordinary firing line? | Primary CF6B38/CFA4D8 and secondary CF68AD/CFA24D call HasLOS on the candidate's Attackable with source XZ and source object. Movement has separate current and proposed position calls at D31577/D34F17 and D3159B/D34F3B. The [visibility cache](projectile-terrain-visibility-20261215.md) is a separate state owner. |

Both distance getters resolve the owner's current asset and virtual +18 property 34E (UpgradeList, flag 1) on each call. They require a valid owner and asset Attacker. The tails 20677C0/206B170 and 20679A0/206B350 receive asset Attacker in RCX and either a pointer to the current asset-reference vector at component +10 in RDX or null. Both return a float in XMM0. AttackRange uses base FLOAT+20 and AttackerUpgrade 32F signed WORD+10 with percentage BYTE+12. LineOfSightRange uses base FLOAT+28 and WORD+40 with BYTE+42. XML binding sites are 2068093/206BA43, 20680B9/206BA69, 2069B95/206D545 and 206A0D2/206DA82. Each calculation adds flat amounts first, then adds that adjusted base times the summed percentage divided by 100. Positive bases clamp upward to zero, negative bases downward to zero. Missing or empty lists leave the base unchanged.

### Buff publication and lifetime

An active socket timer and the effective weapon list can change at different points. [Activation and expiry](combat-both-items-20261215.md) route a qualifying self-effect through 2EB3A0/2EE690. The timer loop checks remaining duration at 2EC80E/2EFAFE and on active expiry calls EndUseItem at 2EC826/2EFB16. That requests disable before clearing the row. Upgrade add/remove DD3A30/DD73D0 and DD3C70/DD7610 can enqueue work when owner BYTE+54 differs from 4. A message receipt or elapsed duration alone does not establish which asset references a range getter will see.

Even on immediate mutation, DD3BB8/DD7558 and DD3DCD/DD776D first call DD3E80/DD7820. This compares desired DWORD GUIDs at +28..+30 with the currently published QWORD asset references at +10..+18. It accounts for ItemEffect.AllowStacking BYTE+2C (binder 22980A6/229BA56). An unchanged effective membership can skip rebuilding. The selected rebuild calls DD3BD6/DD7576 and DD3DEB/DD778B are only two of eleven instruction-aligned direct sites per profile.

DD47F0/DD8190 counts desired multiplicities, compacts retained references in place, changes the end at DD4C4D/DD85ED and appends missing resolved assets, potentially growing storage through DD4CA4/DD8644. Begin and end can therefore be invalidated, and unchanged vector addresses do not guarantee unchanged members. Read the current getter again at each new decision, including after a deferred step, reacquisition or load. Do not retain asset references, a visibility result or a rejection derived from an earlier range across these transitions. No continuous polling or forced rebuild is implied.

### Mortar control

For Gunboat 100437 with no other modifiers, Self action 192430 applying buff 191861 changes configured ordinary AttackRange 40 and LineOfSightRange 100 by -50% each while effective. The arithmetic gives 20 and 50. Those values cannot stand in for the independent mortar command. Mortar 192164 specifies ActionDistance 50 and projectile 102494. Its referenced 193242 has no range modifier. ItemSpecialAction inherits NUKE and TargetRadius from templates.xml lines 29847–29854. The scope check at 2EB186/2EE476 bypasses the self-effect call for TargetRadius, so this reference alone does not prove a live ordinary override.

The item position gate 13BE6C0/13C2060, approach branch and optional endpoint clamp read ActionDistance through 13C03A0/13C3D40 at 13BE73D/13C20DD, 13BD9F7/13C1397 and 13C098A/13C432A. No direct CF7230, CF6FC0 or CF3550 call or Steam counterpart occurs in those selected command, NUKE dispatch, launch and endpoint bodies. This does not exclude other targeting, terrain, collision or damage restrictions. A blocked normal shot or temporary reduction in weapon range cannot establish that an independent mortar action is impossible.

### Same-storage control

Local Live.cpp SHA-256 0224e56bbcb83df2ecb1620bfc09dd9dc971b6c95510ecfb6c407e7fd1fd20b4, MSVC x64 /O2 /fp:strict, original range arithmetic via OfflineImage and the pinned images. Start with base 40/100 and an empty reference vector. Publish one synthetic inline 32F entry with -50 percent to both. Replace only the member pointer with +15 percent to attack, then with +240 flat attack. Append the +15 percent attack entry, then empty the vector. The pairs were 40/100, 20/50, 46/100, 280/100, 322/100 and 40/100. All twelve scalar expectations passed per image. The large synthetic bonus tests arithmetic outside the shipped catalog. These controls do not exercise publication, equipment eligibility or gameplay.
