# Using fixed Mod slots in Anno 1800

Use a name such as `Mod21` directly in your XML. Choose the category by what you want the game to do. The table lists **additional** names in the regular module. The first and last names are inclusive. The linked examples use test values, which other mods may already use.

| Goal | Category | Added range | Count | Capability in `NativeModBase/host.log` |
| --- | --- | --- | ---: | --- |
| [Build a module from the menu](#building-families) | UniqueType and ModuleParentType | Mod21–Mod109 | 89 | `enum.unique_type.fixed.v1` and `module_parent.area_mod_types` |
| [Limit which items fit](#equipment-and-search) | ItemAllocation | Mod21–Mod41 | 21 | `enum.item_allocation.fixed.v1` |
| [Keep two items apart](#exclusive-items) | SocketExclusiveGroup | Mod21–Mod65470 | 65,450 | `enum.sockets.fixed.v1` |
| [Prevent overlapping influence areas](#building-radii) | SocketScopeRadiusOverlapCategory | Mod21–Mod65529 | 65,509 | `enum.sockets.fixed.v1` |
| [Match a producer to trees](#forests) | FreeAreaType | Mod11–Mod246 | 236 | `enum.free_area.fixed.v1` |
| [Add a region](#regions) | Region | Mod4–Mod27 | 24 | `enum.region.fixed.menus.v1` |
| [Add a festival](#festivals) | FestivalType | Mod1–Mod7 | 7 | `enum.festival.fixed.v1` |
| [Show a dialog](#popup-dialogs) | GenericPopup | Mod1–Mod60 | 60 | `enum.generic_popup.fixed.v1` |
| [Add setup choices](#difficulty-options) | DifficultyCategory | Mod1–Mod66 | 66 | `enum.difficulty.fixed.v1` |
| [Define a weapon group](#attack-rules) | AttackType | Mod1–Mod122 | 122 | `enum.battle.fixed.v1` |
| [Define a target group](#attack-rules) | AttackableType | Mod1–Mod27 | 27 | `enum.battle.fixed.v1` |
| [Classify a quest](#quest-groups) | QuestCategory | Mod1–Mod111 | 111 | `enum.quests.fixed.v1` |
| [Group quests in the tracker](#quest-groups) | QuestTrackerCategory | Mod1–Mod116 | 116 | `enum.quests.fixed.v1` |
| [Group quests in the book](#quest-groups) | QuestBookCategory | Mod1–Mod115 | 115 | `enum.quests.fixed.v1` |

See the [acceptance matrix](acceptance.md) for the evidence and remaining limits of each category.

## Before loading a save

### Install and verify

1. Close the game. Back up the saves, your mod list and any existing native files you intend to replace. All native paths below start in `Bin/Win64`, beside `Anno1800.exe`. Keep a working x64 ASI loader. If another tool owns `version.dll`, check its instructions before changing anything.
2. With the [ASI loader](../ASILoader/README.md) set up, install the matching [host](../NativeModBase/README.md#enum-extensions-and-socket-support) in `scripts/NativeModBase.asi` and the module in `NativeModBase/modules/NativeEnumExtensions.dll`, relative to `Anno1800.exe`. NativeFixes is optional.
3. Enable your XML content mod in the normal Anno mod loader. Give it its own ModID. The extension supplies names. Your mod supplies assets, rules and text. List the required native pair and categories in your installation notes. For scripted difficulty effects also bundle [difficulty.lua](difficulty.lua) as shown [below](#read-the-result-in-lua). LuaExtension is optional for that example.
4. Start the game and check the **current run** for `state=active` next to the capabilities you need. The host can activate only part of the list. If one is missing, resolve the reported problem and restart before loading an affected save. **Never load a running extra festival without festival support.**
5. Work on a copy. Keep the matching extension enabled every time. Removing a data mod leaves its numbers defined but may remove content. Keep an earlier save in case restoring the mod cannot restore the lost data. There is no migration from the demo or dynamic development saves.

### When a feature is missing

Open `NativeModBase/host.log` beside the executable (inside the `NativeModBase` folder). If there is no fresh log, check the ASI loader and host paths first. For `unsupported executable SHA-256`, stop and check the exact game build against the host's supported builds. A line containing `native module accepted` only confirms that the module was accepted. Check the final `capability=… state=… reason=…` lines.

- If several features are unavailable, start with the first failed prerequisite. Area parent selection enables UniqueType, then sockets. FreeAreaType and ItemAllocation each need sockets. Both must succeed for Region menus and for DifficultyCategory. Festivals also need Region menus. Difficulty choices can work without those menus.
- Popup, battle and quest groups are requested separately. If the log says `Quest tracker persistence unavailable without fixed Region menus`, check the Region capability even if quest grouping works.
- If the capability is active but an entry is missing, verify the exact category, spelling and range, target GUID and merged XML. Check other mods writing the same field. For example, two patches assigning different categories to quest 151354 left only the last assignment in the [offline checks](guide-checks.md).

### Update or remove

Close the game before changing files. For an update, keep a backup of the working set, replace the host and module as a matching pair and check for duplicate copies. Update embedded Lua helpers together. Verify the log again, then load a copy, save to a new slot and reload it before continuing. Keep the old set with its original save until verified.

To remove the extension, first disable all content mods that need it. With the game closed, move `NativeEnumExtensions.dll` outside the module folder. Keep the host and ASI loader if other mods depend on them. Restore any earlier files from your backup only if you own the installation and no other mod still needs the replacement. Return to a save from before enabling the affected mods or start a new game. Downgrading can also lose data, especially after [saving tracker preferences](#quest-groups).

### Sharing slots

**Coordinate with other authors.** Two mods using `Mod21` for UniqueType share one family. `Mod21` for ItemAllocation is independent. Publish the category and number you use, and keep that assignment stable. There is no `enums.xml` registration, owner check or conflict warning. The suffix is neither an asset GUID nor a save ID.

The examples are independent excerpts from local single-player fixtures. Put the `ModOp` elements for your case inside one `<ModOps>` root in `data/config/export/main/asset/assets.xml`. Adapt the targets to your assets. Preserve existing list entries and check the final merged XML with your other mods active. See the [Anno 1800 ModOps guide](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/xml/modops.md).

Gameplay observations below are from Ubisoft 21.35902.2.34203 single-player. Steam 21.35902.2.34201 has offline coverage only. Multiplayer is untested. The [test notes](README.md#ubisoft-34203-single-player-checks) identify the local fixtures and save comparisons.

## Building families

Add the family to the parent building. Here the airport keeps its original `AirshipPlatform` entry because supplying `Uniques` replaces the inherited list. A second mod can apply the last two operations to compatible modules.

```xml
<ModOp Type="add" GUID="962" Path="/Values/BuildingUnique">
  <Uniques>
    <Item><UniqueType>AirshipPlatform</UniqueType><UniqueScope>Area</UniqueScope></Item>
    <Item><UniqueType>Mod21</UniqueType><UniqueScope>Area</UniqueScope></Item>
    <Item><UniqueType>Mod109</UniqueType><UniqueScope>Area</UniqueScope></Item>
  </Uniques>
</ModOp>
<ModOp Type="replace" GUID="964" Path="/Values/Building/ModuleParentType">
  <ModuleParentType>Mod21</ModuleParentType>
</ModOp>
<ModOp Type="replace" GUID="966" Path="/Values/Building/ModuleParentType">
  <ModuleParentType>Mod109</ModuleParentType>
</ModOp>
```

The automatic lookup also covers the original Mod1–Mod20 families. Use `Area` scope and a compatible parent on the player's island. Supply menu entries and unlocks separately. With Empire of the Skies enabled, both modules found the same airport without manual parent selection. Without NativeFixes, the test built 964 first, reloaded, demolished both and rebuilt 966 first. With NativeFixes enabled, both modules could be rebuilt in the original order after loading.

## Equipment and search

Give the item one `Allocation` and include it in the container's `SocketAllocation`. This frigate keeps its three stock flags. The example changes eligibility only. It adds no equipment sockets.

```xml
<ModOp Type="replace" GUID="191855" Path="/Values/Item/Allocation">
  <Allocation>Mod41</Allocation>
</ModOp>
<ModOp Type="add" GUID="100439" Path="/Values/ItemContainer">
  <SocketAllocation>Ship;SailShip;Warship;Mod41</SocketAllocation>
</ModOp>
```

For item search the test also supplied these labels and icons. Replace the sample texts and art with your own. The first matching icon row matters for a container with several flags.

```xml
<ModOp Type="add" GUID="6000017" Path="/Values/ItemConfig/AllocationText">
  <Mod21><Text>100439</Text><ItemSearchText>17941</ItemSearchText></Mod21>
  <Mod41><Text>100438</Text><ItemSearchText>112900</ItemSearchText></Mod41>
</ModOp>
<ModOp Type="addPrevSibling" GUID="6000017" Path="/Values/ItemConfig/AllocationIcons/Item[1]">
  <Item>
    <Allocation>Mod21</Allocation>
    <AllocationIcon>data/ui/2kimages/main/3dicons/ships/icon_ship_frigatte.png</AllocationIcon>
  </Item>
  <Item>
    <Allocation>Mod41</Allocation>
    <AllocationIcon>data/ui/2kimages/main/3dicons/ships/icon_ship_schooner.png</AllocationIcon>
  </Item>
</ModOp>
```

In filter 501516 extend `ItemFilter/ItemCategories/Item/ItemTypes` for both category assets 18021 and 18022 with `;Mod21;Mod41`. Keep the rest of each list. The ship filter found both test items by separate search terms and displayed their icons. With both cannons' exclusion groups set to `None` for this test, only the matching cannon fit. Mod41 raised damage from 28 to 37, and the same item survived removing and restoring the data mod. A separate dive at the same quest site switched the reward from Mod41 to Mod21 when `DivingBellUpgrade/AllocationWeightUpgrade` changed their respective weights from 1/0 to 0/1.

## Exclusive items

Use the same `ExclusiveGroup` on items that should each fit alone but never together. Test this separately from the allocation example above. Both items must already fit the container.

```xml
<ModOp Type="replace" GUID="191854,191855" Path="/Values/Item/ExclusiveGroup">
  <ExclusiveGroup>Mod65470</ExclusiveGroup>
</ModOp>
<ModOp Type="add" GUID="191596" Path="/Values/Item">
  <ExclusiveGroup>Mod21</ExclusiveGroup>
</ModOp>
<ModOp Type="add" GUID="6000017" Path="/Values/ItemConfig/ExclusiveGroupText">
  <Mod65470><Text>17941</Text></Mod65470>
  <Mod21><Text>112900</Text></Mod21>
</ModOp>
```

Each cannon blocked the other on a free socket, including the reverse order after loading. The ensign fit alongside either. The panel showed a generic rejection message. The custom labels were not confirmed there.

## Building radii

Use a shared category on buildings whose influence areas should exclude each other. Keep each building's radius and scope configured separately.

```xml
<ModOp Type="add" GUID="1010516" Path="/Values/ItemContainer">
  <SocketScopeRadiusOverlapCategory>Mod65529</SocketScopeRadiusOverlapCategory>
</ModOp>
<ModOp Type="replace" GUID="3741" Path="/Values/ItemContainer/SocketScopeRadiusOverlapCategory">
  <SocketScopeRadiusOverlapCategory>Mod65529</SocketScopeRadiusOverlapCategory>
</ModOp>
<ModOp Type="replace" GUID="100415" Path="/Values/ItemContainer/SocketScopeRadiusOverlapCategory">
  <SocketScopeRadiusOverlapCategory>Mod21</SocketScopeRadiusOverlapCategory>
</ModOp>
```

The trade union and post office blocked overlapping placement in either order. The town hall in range and the post office outside the radius were allowed. After loading, moving the post office into range worked only after demolishing the trade union.

## Forests

Pair the producer's `FreeAreaType` with a row of the same name under `Region/Trees`. Each row supplies a tree asset for that region. The two examples use different types so the two regions can be checked independently.

```xml
<ModOp Type="add" GUID="5000000" Path="/Values/Region/Trees">
  <Mod11><GUID>100722</GUID><Prio>1</Prio><PlantPercent>100</PlantPercent></Mod11>
</ModOp>
<ModOp Type="add" GUID="1010266" Path="/Values/FreeAreaProductivity">
  <FreeAreaType>Mod11</FreeAreaType>
</ModOp>
<ModOp Type="add" GUID="5000001" Path="/Values/Region/Trees">
  <Mod246><GUID>100721</GUID><Prio>1</Prio><PlantPercent>100</PlantPercent></Mod246>
</ModOp>
<ModOp Type="add" GUID="101260" Path="/Values/FreeAreaProductivity">
  <FreeAreaType>Mod246</FreeAreaType>
</ModOp>
```

The lumberjacks grew trees in both regions. The kilns kept the stock `Lumberjack` type. After loading and placing an overlapping kiln in the New World, 52 of 68 Mod246 cells remained, 16 cleared and 17 new cells appeared. The distant kiln recorded 100% productivity and the overlapping one 86%. Building also consumes land, so the difference alone cannot isolate the effect of tree type.

**Do not overwrite a forest save without the extension.** A control saved without the loader, extension or content mods retained none of 683 extended type assignments. Of those cells, 669 held type 1 and 14 were empty. With the extension active but the data mod removed, 14 Old World cells changed to type 1. Eleven acquired a growth timestamp and three had a different one. A separate comparison with the data mod active also found one change to type 1. [Intermediate saves](trial-checks.md#forest-cells-after-changing-xml) reproduced all 14 changes with the extension present. No empty stage was visible on those cells. Another cell cleared and regrew. Removing the loader, extension and content together lost all 683 assignments in a separate control. Keep the matching content and host with your save. See the [save comparisons](region-forest-checks.md).

## Regions

Use the same enum name on your Region and MapTemplate assets. In the Session, reference each asset by its own GUID. The three fragments below belong under `Values` on **three separate assets**. The GUIDs identify local test assets. Substitute your own.

```xml
<Region>
  <RegionID>Mod4</RegionID>
</Region>
<MapTemplate>
  <IsUsedByMapGenerator>0</IsUsedByMapGenerator>
  <TemplateRegion>Mod4</TemplateRegion>
</MapTemplate>
<Session>
  <Region>1500009861</Region>
  <MapTemplate>1500009862</MapTemplate>
</Session>
```

The test used an explicitly selected map. Supply compatible generator data, access to the session, construction categories and filters. Include `Mod4` in applicable `AssociatedRegions` lists and provide replacement destinations. For example, this operation lets the marketplace group resolve to its existing building in the extra region.

```xml
<ModOp Type="add" GUID="2001270" Path="/Values/GlobalConfig/GUIDRegionReplacements/Item/GUIDGroup[Moderate/AssetGUID='1010372']">
  <Mod4><AssetGUID>1010372</AssetGUID></Mod4>
</ModOp>
```

The first visit creates a menu from the installed defaults. With the matching host, loading a single-player save gives existing menus one repair pass before play. Both menu properties and a unique Region binding must be available. Each empty bar side can receive the current XML defaults. Even a deliberately emptied side can therefore fill again on the next load. A nonempty side keeps all its pins and gaps. Changing a default does not overwrite a working wheel button. Within the first nine XML positions, an empty or obsolete button can take a resolved replacement at the same position. An unresolved replacement leaves the slot alone. Opening the menu again during play does not repeat the repair.

This pass updates the in-memory copy. Save normally to keep changes. If validation or the size check fails, the entire previous record survives. The repair rules and record exchange have been tested offline. Availability of the menu data at load time still needs an in-game check.

The regular build retained edited menus in Mod4 and allowed construction from a restored pin in Mod27 after switching sessions. An autosave retained the new house. The wheel can appear in the upper left despite correct saved coordinates. This also happened in a control without the loader. The [five earlier saves](region-forest-checks.md#follow-up-on-the-14-changes-and-missing-regional-cases) had no connected areas or construction AI entries in the additional region. A [later Mod27 test](live-checks.md#region-mod27) transferred five farmers between two islands and restored the network on reload. Three AIs each founded a trading post. Supply the pier mapping, ship and settlement rules for your region. The original test used assisted placement and extra routes. The [manual construction test](trial-checks.md#trial18-settlement-and-manual-transfer) confirmed the same transfer after reload with both piers built through the menu. Connect each pier by road. Use the matching trial host for established AI settlements. An earlier host could exit when loading them. Further AI growth and regional defense thresholds remain unverified. See the [regional examples and test limits](README.md#fixed-region-on-ubisoft-34203).

## Festivals

Add the definition to `FestivalTypes` and allow it in the appropriate `FestivalsPerRegion` row. Here `Mod4` names the **region** and `Mod7` names the **festival**. This assumes a configured extra region with no existing list. If the region already has a list, extend it while preserving its existing festivals, including any stadium entries.

```xml
<ModOp Type="add" GUID="141893" Path="/Values/IncidentFestival/FestivalTypes">
  <Mod7>
    <BonusAttractiveness>337</BonusAttractiveness>
    <Effects><Item><Effect>141896</Effect></Item></Effects>
    <Weight>25</Weight>
    <FestivalName>20108</FestivalName>
    <FestivalIcon>20105</FestivalIcon>
  </Mod7>
</ModOp>
<ModOp Type="add" GUID="141893" Path="/Values/IncidentFestival/FestivalsPerRegion">
  <Mod4><AllowedFestivals>Mod7</AllowedFestivals></Mod4>
</ModOp>
```

The regional list controls the weighted draw. An explicit quest action with `<FestivalType>Mod7</FestivalType>` bypasses that draw. Check the region separately if you need to restrict such a start. The following test deliberately starts Mod1 and checks for Mod7. It needs a separate Mod1 definition. To start and detect the festival defined above, put Mod7 in both fields. The quest needs a valid island context. The condition below matches an active Mod7 festival. With CheckForActive set to 0, the game checks for inactivity and skips the type comparison.

```xml
<ActionStartFestival>
  <FestivalType>Mod1</FestivalType>
</ActionStartFestival>
<ConditionFestival>
  <CheckFestival>Mod7</CheckFestival>
  <CheckForActive>1</CheckForActive>
  <IgnoreType>0</IgnoreType>
</ConditionFestival>
```

In the regular Ubisoft build, accelerated happiness ticks triggered Mod7 in Mod4 and Mod1 in the Old World. Both survived loading. In a separate test, the quest started Mod1 even in Mod4. The Mod1 condition fired, while the Mod7 condition waited through a save, reload and stop until a new draw selected Mod7. The banner used the configured name. The tooltip used the first effect. A [follow-up](live-checks.md#festival) confirmed cleanup on the normal final tick after reducing the pool. An accelerated world championship awarded 150 influence and started the expected closing ceremony on an island without another festival. In the [active Mod7 test](trial-checks.md#stadium-reward-during-mod7), collecting the 800-point championship reward replaced Mod7 before its first end tick. Reload preserved the 40-minute deadline. The full countdown was not observed. The next eligible update checks the happiness pool. A displayed zero alone does not establish that the festival ended. The three stadium events last ten minutes each. Their follow-up festivals use the respective 20, 30 or 40 minute cooldown. See the [timer and reward checks](festival-checks.md).

In the private Ubisoft test, the regional draw selected Mod7 in Mod4. The bonus and effect survived loading, then the festival could be stopped. Mod1 in the Old World retained its effect after removal and reactivation of the content mod. Both examples reuse effect 141896, so the stock tooltip shows Beer Festival even with a different name. See [FestivalType checks and remaining limits](README.md#fixed-festivaltype) for the distinction between triggering a draw and reaching the happiness threshold naturally.

## Attack rules

Use **AttackType** for the weapon and **AttackableType** for the target. Each weapon row has three independent lists of target types. Set the first for player orders, the second for automatic fire and the third for damage to objects in an explosion. A projectile can hit its primary target while the explosion spares that target and hurts a different group nearby.

Here is the high-end pair from the single-player fixture. It changes existing assets globally. Adapt the ship and tower GUIDs to your own assets. Keep the table on the active MilitaryFeature configuration (140999 in this test). For a direct shot use a regular weapon and projectile. To test splash, the weapon also needs an exploding projectile with a suitable damage radius.

```xml
<ModOp Type="merge" GUID="100442" Path="/Values">
  <Attacker>
    <BasicAttackType>Mod122</BasicAttackType>
  </Attacker>
</ModOp>
<ModOp Type="merge" GUID="102449" Path="/Values">
  <Attackable>
    <AttackableType>Mod27</AttackableType>
  </Attackable>
</ModOp>
<ModOp Type="merge" GUID="140999" Path="/Values">
  <MilitaryFeature>
    <CanAttackTable>
      <Mod122>
        <CanDamageTargetedAttack>Mod27</CanDamageTargetedAttack>
        <CanDamageTargetedAutoAttack>Mod27</CanDamageTargetedAutoAttack>
        <CanDamageUntargeted>Mod27</CanDamageUntargeted>
      </Mod122>
    </CanAttackTable>
    <DangerTable>
      <InfluencedDangerLayer>
        <Mod122><InfluencedLayer>Air</InfluencedLayer></Mod122>
      </InfluencedDangerLayer>
      <RespectedDangerLayer>
        <Mod27><RespectedLayer>Air</RespectedLayer></Mod27>
      </RespectedDangerLayer>
    </DangerTable>
    <InfluencedDangerLayer>
      <Mod122><Layer>Air</Layer></Mod122>
    </InfluencedDangerLayer>
  </MilitaryFeature>
</ModOp>
```

- A new target needs a permission in **each** weapon row that should hit it. A new weapon needs permissions for existing targets too. Check the merged lists when editing a Vanilla row. Setting only one column leaves the others independent. Use `[NONE]` to clear a mask. **To forbid a pairing, remove it from all three lists.** Some checks for retaining a target or firing accept any of the three permissions (mode 5), including the explosion permission alone. Do not assign `Mod0`, `AttackType.Mod123` or `AttackableType.Mod28`.
- Range, diplomacy, visibility, weapon state and the actual target object still matter. The test deliberately classified a tower as `Ship`. The label changes its combat group without turning it into a moving ship.
- The example uses an existing danger layer. It does not create an aircraft, a new layer or a Flak role. Special handling for Bombarder, Seamine and Flak remains tied to Vanilla. Use ordinary attackers and non-Bombarder targets for these rules. Do not rely on the optional area-only fire policy for new types.
- Keep the same data and number assignments on reload. A saved projectile can refer to its shooter and target by object ID. Changing the shooter's definition while a shot is in flight can affect which rules apply on impact.

### What worked in single-player

Ubisoft 34203 used the regular module with eleven pirate objects and a player ship. The first run used the regular host. Further runs added a private host logger to distinguish primary targets from launched projectiles. Each row below had direct hits with automatic fire and with player orders. The last column shows a separate explosion test with a different untargeted permission. Values are observed HP losses per affected object over a test window. They depend on the salvos fired.

| Weapon | Permitted primary | Player order, direct loss | Explosion with a different permission |
| --- | --- | ---: | --- |
| Warship | Ship | 144 | 48 each on six Mod27 towers |
| HarbourTower | Mod1 | 108 | 72 each on six Mod27 towers |
| Mod1 | Ship | 108 | 120 each on six Mod27 towers |
| Mod122 | Mod27 | 144 | 84 each on three Ship targets |

With automatic fire disabled, orders on the harbour building for Warship and Mod1, on Mod27 for HarbourTower and on Mod1 for Mod122 produced no corresponding primary or shot. Allowed orders then fired. With split permissions the primary group took no explosion damage. With matching permissions, splash reached Ship, Mod1 and Mod27 in separate runs. Selecting an enemy alone does not guarantee a shot. The HarbourTower test needed a short approach in one run.

Both a live automatic attack and a saved player order resumed against the same Mod27 object after loading. The latter reduced its HP from 4,128 to 4,092 in the first observed salvo. The [native audit](../Documentation/reverse-engineering/paired-combat-types.md) and offline tests cover both builds. Invalid numbers, the full permission matrix and danger queries were checked offline. Steam gameplay, AI route choices, multiplayer and saves with missing definitions remain unverified.

## Quest groups

Check for `enum.quests.fixed.v1` before using any of the three categories. The two scene assignments affect every quest with that source category. To move one quest without moving the others, give it its own free QuestCategory first.

This example assigns quest 151354 to **Mod111**. The tracker looks up Mod111 in its assignment table and displays group **Mod116**. The book independently looks up Mod111 and displays group **Mod115**. The two headings use existing text GUIDs from the test fixture. Replace the quest and text GUIDs for your mod.

```xml
<ModOps>
  <ModOp Type="merge" GUID="151354" Path="/Values/Quest">
    <QuestCategory>Mod111</QuestCategory>
  </ModOp>
  <ModOp Type="merge" GUID="500060" Path="/Values/QuestTrackerScene">
    <QuestCategoryAssignment>
      <Mod111><Category>Mod116</Category></Mod111>
    </QuestCategoryAssignment>
    <QuestCategories>
      <Mod116>
        <Icon>2415</Icon>
        <CategoryHeadline>410040</CategoryHeadline>
      </Mod116>
    </QuestCategories>
  </ModOp>
  <ModOp Type="merge" GUID="500919" Path="/Values/QuestBookScene">
    <QuestBookCategoryAssignment>
      <Mod111><Category>Mod115</Category></Mod111>
    </QuestBookCategoryAssignment>
    <QuestBookCategories>
      <Mod115><Text>6065</Text></Mod115>
    </QuestBookCategories>
  </ModOp>
</ModOps>
```

- **Keeping existing groups.** Use `<Category>Optional</Category>` in both assignments for the usual side group. You can omit the two heading definitions in that case. For Sunken Treasures the tracker expects `SunkenTreasures` and the book expects `SunkenTreasure`.
- **Missing assignments.** Specify both destinations. An omitted assignment can inherit an existing value or default to Main. An unrecognized name retains the previous value. Avoid `[NONE]` as a destination. The extended scene view redirects out-of-range destinations to Optional to keep the array index valid.
- **Quest behavior.** Existing activation, objectives, tracker visibility and book visibility still apply. New categories do not grant campaign progression, special DLC behavior or RandomQuest sounds. The game resolves active quests against the installed definitions on load. Changing a mapping can regroup existing quests. Completed side quests can disappear from history.
- **Evidence.** Both offline images passed the name and boundary tests. The scene tests check assignment and heading storage. In the Ubisoft single-player test, changing only QuestCategory moved the quest according to both assignments. Changing only the tracker or only the book left the other view unchanged. Both quests remained selectable after reopening the book and loading. Completing one removed its entry and left the other objective intact. No visible effect is established for Icon, QuestTypes/Name or QuestMinimaptoken. Keep a separate backup for these tests.

### Remembering collapsed groups

**Capacity.** The 111 extra source categories can populate at most 111 distinct extra groups in each view without changing existing assignments. To use all 116 additional tracker groups at once, you would have to redirect at least five Vanilla source categories. That also moves other quests in those categories. The same constraint applies to the 115 additional book groups, which need at least four Vanilla sources to fill them all.

The tracker uses the same fixed group number for every quest in that group. Collapsing Mod1 applies to the whole group. Mod116 is independent. A new playthrough or an old save without tracker preferences starts with the additional groups expanded. A game saved while a group is collapsed can remember that preference for the current player even if the group later has no active quests. The quest book has its own assignments and does not use this flag.

The Ubisoft 34203 test ran two quests together. The first used Mod1 in all three categories. The second used QuestCategory Mod111, tracker Mod116 and book Mod115. After a game restart Mod1 remained open and Mod116 remained closed. Both objectives retained their progress. Another save restored a closed Mod1 next to an open Vanilla Optional group. Offline tests cover every extra group. A [separate run](live-checks.md#quest-load) reached all 111 extra sources at once. Q111 was selectable in the book and its tracker group stayed closed on reload. If a large wheel movement stops early, try a short reverse step and the scroll bar. Performance was not benchmarked. Steam 34201 was checked offline only.

Saving preferences requires the matching host and the active fixed Region menu provider (`enum.region.fixed.menus.v1`). The first change adds 252 bytes to the uncompressed module record (NEET v1). This size is fixed whether one group or all 116 groups are collapsed. Opening the tracker alone leaves an absent record absent. The eleven original preferences stay in their own game fields. Until the tracker data exists, menu creation, edits and load repairs leave 252 bytes free within the 1 MiB module limit. This reserves space without writing an empty tracker record. Older records with less space remain readable. Their menus can stay the same size or shrink. Growth must leave the full reserve. If there is still too little room for the first tracker change, it applies only until reload. The host logs a failed write and keeps the previous record. The separate 16 MiB limit for all modules combined still applies. Keep the current module installed when loading these saves. Older versions only understand NEEM and NEEC and cannot read the wrapped menu or difficulty data. Keep a backup from before the first change if you intend to revert.

## Difficulty options

Use `DifficultyCategory` slots `Mod1` through `Mod66` for additional **Choice** rows. The example uses familiar Vanilla labels and hints to make both rows easy to find under **Starting Conditions**. The first row says Mineral Deposits and the second says Hostile Takeover. Picking either has no built-in effect on the game. Your Lua code decides what the choice means. The extra rows add no difficulty points.

### Add two rows

Use the following as a complete `assets.xml` or merge its five operations into your own root. Replace the sample texts and hint assets before publishing.

```xml
<ModOps>
  <ModOp Type="add" GUID="2002450" Path="/Values/DifficultySettings/Descriptions">
    <Mod1>
      <Description>11062</Description>
      <InfoTip>500788</InfoTip>
      <DefaultIndex>1</DefaultIndex>
      <Choices>
        <Item><ValueName>11034</ValueName></Item>
        <Item><ValueName>11035</ValueName></Item>
        <Item><ValueName>11036</ValueName></Item>
      </Choices>
    </Mod1>
    <Mod66>
      <Description>11056</Description>
      <InfoTip>500780</InfoTip>
      <DefaultIndex>0</DefaultIndex>
      <Choices>
        <Item><ValueName>11054</ValueName></Item>
        <Item><ValueName>11055</ValueName></Item>
      </Choices>
    </Mod66>
  </ModOp>
  <ModOp Type="add" GUID="2002450" Path="/Values/DifficultySettings/OptionOrder">
    <Mod1><HasInvertedOptions>1</HasInvertedOptions></Mod1>
    <Mod66><HasInvertedOptions>0</HasInvertedOptions></Mod66>
  </ModOp>
  <ModOp Type="add" GUID="2002450" Path="/Values/DifficultySettings/FixedForCampaign">
    <Mod1><Fixed>0</Fixed></Mod1>
    <Mod66><Fixed>1</Fixed></Mod66>
  </ModOp>
  <ModOp Type="add" GUID="2002450" Path="/Values/DifficultySettings/FixedForCreativeMode">
    <Mod1><Fixed>1</Fixed></Mod1>
    <Mod66><Fixed>0</Fixed></Mod66>
  </ModOp>
  <ModOp Type="add" GUID="500679" Path="/Values/DifficultySettingsScene/AdvancedPages/Item[PageName='15121']/Options">
    <Item><EntryType>Choice</EntryType><DifficultySetting>Mod1</DifficultySetting></Item>
    <Item><EntryType>Choice</EntryType><DifficultySetting>Mod66</DifficultySetting></Item>
  </ModOp>
</ModOps>
```

- In asset `2002450`, `Description` and each `ValueName` are localized text GUIDs. `InfoTip` is the GUID of an InfoTip asset. Supply a nonempty list and a valid `DefaultIndex`. Omitting the index selects the first item.
- In scene `500679`, append one `Choice` per row. The order here controls the order on page `15121`. Do not replace the existing list. The example keeps all four original rows.
- **The first item is 0.** Mod1 maps Sparse, Medium and Plenty to 0, 1 and 2. Mod66 maps On and Off to 0 and 1. `HasInvertedOptions` changes the control direction. It does not change those indices.
- **Append new options at the end.** Saved choices use the list position. Removing, inserting or moving existing items can change the meaning of older saves. For an intermediate difficulty, append the new item and give its index an intermediate effect in Lua.
- `FixedForCampaign` locks Mod66 at On in campaign setup. `FixedForCreativeMode` locks Mod1 at Medium in Creative setup. These flags lock the default. They do not define additional default indices.
- For a missing row, look for `DifficultyCategory` and the slot name in `NativeModBase/host.log`. For example, a two-item list with `DefaultIndex` 2 produces `DefaultIndex outside Choices`. The host hides that row and leaves the other choices usable. If a translation was temporarily unavailable, the next successful check of the description and all choice labels makes the row eligible again. This recovery was tested offline.

### What the single-player tests covered

In the Ubisoft test, both labels and InfoTips appeared on the starting conditions page. A deliberately broken third row was hidden. The valid rows survived a page change. In a [translation test](trial-checks.md#empty-and-restored-translations), one empty choice label hid its entire row. Restoring the translation and restarting brought the row back. The saved Lua selections survived both loads. Campaign and Creative setup each locked the requested row. These two checks ended in the menu.

In a new sandbox game, Plenty and Off reached Lua as indices 2 and 1. Three autosaves and the session backup contained the same pair. Loading the first autosave, then an older Creative save without this record, then a later sandbox autosave gave the pair, two missing values, then the pair again. Both early and late listeners received each game once. Steam was checked offline. The separate setup preset files, every possible page layout and multiplayer are outside these tests.

### Read the result in Lua

Include [difficulty.lua](difficulty.lua) once in your Lua environment before subscribing. One way to bundle it into a single script is to put the entire file inside the function below. Start that script from your mod's game-loaded trigger. The first call creates the shared `g_NeeDifficulty` table. Later calls return the same table in that Lua state. The DLL must be installed in the standard directory described above.

```lua
local function loadDifficulty()
    -- Paste the contents of difficulty.lua here.
end

local difficulty = loadDifficulty()
if not difficulty or g_MyModDifficultySubscription then return end
g_MyModDifficultySubscription = difficulty.onGameLoaded(function(game)
    local level = game.get("Mod1")
    local takeover = game.get("Mod66")
    if level == nil or takeover == nil then return end
    if game.NewGame then
        -- Apply your own new-game rules here.
    else
        -- Restore any per-load state here.
    end
end)
```

Replace the example global with your own unique name. Keep the listener short and synchronous. Schedule longer work separately with `system.start`. Calling the returned function unsubscribes that listener. Clear your global afterwards if you intend to subscribe again.

| Call or field | Result |
| --- | --- |
| `difficulty.onGameLoaded(callback)` | One notification per confirmed game for this subscription, including the current game if you subscribe late. Delivery occurs on a later poll. |
| `game.NewGame` | `true` for a new game and `false` when loading a save. |
| `game.Generation` | A process-local number for this load. Never use it as a save identifier. |
| `game.get("Mod1")` | The index for this game, or `nil` if unavailable or the game changed. |
| `difficulty.current()` | A snapshot with the same fields as the event, or `nil` before confirmation or during teardown. |
| `difficulty.get("StartCredits")` | The active index and generation, or `nil` and a diagnostic. The [Vanilla example](#identify-a-difficulty-choice) explains the difference between positions and saved IDs. |

Use the exact XML spelling. The script lists the 31 direct Vanilla names it can read. `ThirdParty` and `DifficultyPreset` have no direct index here. An old save without a recorded ModN selection returns `nil`. Do not replace it silently with the current default. The stored indices share the module record with Region menus. An event does not guarantee that your own Lua effects run before the first autosave.

If the script fails to start, check the `NativeEnumExtensions difficulty:` messages. For `no Lua library loader` or `unexpected game paths`, verify the unmodified game Lua environment and default paths. For `provider unavailable`, check the DLL path and matching build. For `no event delivery`, check that the script runs with `system.start` and `event.OnSessionEnter` available.

If a lookup returns `nil`, read the second result. `unknown category` means the name is unsupported. For `no confirmed game`, check activation and wait for a confirmed load. For `selection unavailable`, skip the effect and check the XML and save. For `game changed`, discard the old snapshot. A valid choice can be zero.

**Using LuaExtension v17 as well?** The example above works independently. Keep the subscription for the lifetime of the Lua state. Subscribing again on every entry can deliver the same selection twice.

| Task | Where to do it |
| --- | --- |
| Apply a choice once for a new game | Use `difficulty.onGameLoaded`, check `game.NewGame` and read the selection with `game.get`. |
| Set up UI again after Continue | Use a named `ext.game.onStart` handler. It can receive `Resumed=true` without a new difficulty event. |
| Clear temporary Lua state when leaving | Use `ext.game.onEnd`. Keep the difficulty subscription intact. |
| Start work that may wait | Use `ext.game.thread` while the game is running. Check its return value. A thread ends when you leave, including a return to the title screen. |

The two providers can become ready in either order. A difficulty snapshot may still be unavailable inside `ext.game.onStart`. Never use the previous game's selection as a fallback. Avoid applying a one-time effect from both handlers. See [LuaExtension game events](../LuaExtension/docs/functions.md#beginn-und-ende-eines-spiels-extgame) and the [offline integration test](../ModDrafts/EnumLab/tools/difficulty_lua.lua).

## Controls using existing names

The controls below use Vanilla values. For new popup names, see [Popup dialogs](#popup-dialogs). Do not copy the disposable popup replacements into a published mod.

### Check the chosen start money

This complete ModOp changes the amount for Medium only. It leaves the selector, points and other amounts alone. A new Ubisoft game on seed 4735 started with 51,234 instead of 50,000. Both choices were saved as Medium. Loading either save with the opposite mod configuration retained its balance.

```xml
<ModOp Type="replace" GUID="2002450" Path="/Values/DifficultySettings/StartCredits/Medium/StartProducts/Item[MetaProduct='1010017']/amount">
  <amount>51234</amount>
</ModOp>
```

This is a test of a built-in setting. The module does not award money. A menu selection can differ from the active game. A script that needs to know whether a game is new cannot safely infer it from elapsed time or a session change.

### Identify a difficulty choice

Use the XML name to find the category. For example, asset 2002450 has this entry under `Values/DifficultySettings/Descriptions`. This is a Vanilla excerpt for reference.

```xml
<StartCredits>
  <Description>11026</Description>
  <InfoTip>500792</InfoTip>
</StartCredits>
```

Look up `11026` in the language file for the label. For the hint, find asset `500792` in `export_bin_infotips.xml` and follow its `TextGUID` to text `11610`. Looking for text `500792` misses the hint.

To compare a saved value with a selection, find the field's dataset in `properties-toolone.xml`. For example, search for `SetupStartCredits` to find `DCStartCredits`. Then locate the saved ID in `datasets.xml` and count from zero in XML order. The category ID, the option ID and the position in the list can all differ.

| XML choice | Dataset | Saved option ID | List position |
| --- | --- | ---: | ---: |
| `StartCredits` → `Medium` | `DCStartCredits` | 1 | 1 |
| `InactiveCosts` → `Off` | `DCInactiveCosts` | 0 | 1 |
| `Influence` → `Plenty` | `DCInfluence` | 1 | 0 |

A [private Ubisoft check](../Documentation/reverse-engineering/popup-and-difficulty.md#comparing-active-choices-with-saved-ids) matched 31 active selections to the list positions of their saved IDs in one Creative game. That game used Plenty for StartCredits. The Medium example comes from the separate start money test above. `ThirdParty` and `DifficultyPreset` were outside that comparison. See [Read the result in Lua](#read-the-result-in-lua) for the active selection.

### Check which popup handled a button

This fragment goes inside an existing action list item. The test supplied its own definition of ResetConsoleOptionsConfirmation in asset 500115. Without that replacement the name denotes a built-in console dialog.

```xml
<Action>
  <Template>ActionTriggerPopup</Template>
  <Values>
    <Action/>
    <ActionTriggerPopup>
      <PopupType>ResetConsoleOptionsConfirmation</PopupType>
    </ActionTriggerPopup>
  </Values>
</Action>
```

ActionTriggerPopup opens a dialog without a return callback. Put the intended response in the appropriate button's Actions. In the test, ConfirmPopup and CancelPopup selected different buttons. A third button labelled Close executed its own action. It did not supply an extra response to the building move caller. When CloseOnSelectionChange removed an open dialog, the incoming request was lost. Avoid relying on an immediate replacement opening successfully. See [the controls and limits](../Documentation/reverse-engineering/popup-and-difficulty.md).

## Popup dialogs

Choose one unused name from `Mod1` through `Mod60` per dialog. Add its definition to asset 500115. The example uses existing text GUIDs as placeholders. Replace them with your own localized text. The first two buttons confirm and cancel a building move in that order. This example omits the test log commands, script actions and third button.

```xml
<ModOp Type="add" GUID="500115" Path="/Values/GenericPopup/Popups">
  <Mod1>
    <HeaderText>15121</HeaderText>
    <MainText>11026</MainText>
    <Buttons>
      <Item>
        <Text>4127</Text>
        <ShortcutIdentifier>ConfirmPopup</ShortcutIdentifier>
      </Item>
      <Item>
        <Text>145002</Text>
        <ShortcutIdentifier>CancelPopup</ShortcutIdentifier>
      </Item>
    </Buttons>
    <IsModal>1</IsModal>
    <PauseGame>1</PauseGame>
  </Mod1>
</ModOp>
<ModOp Type="add" GUID="1010343" Path="/Values/Building">
  <MoveConfirmation>1</MoveConfirmation>
  <MoveConfirmationPopup>Mod1</MoveConfirmationPopup>
</ModOp>
```

To open the dialog from an action list, place this entry inside its `Actions` list.

```xml
<Item>
  <Action>
    <Template>ActionTriggerPopup</Template>
    <Values>
      <Action/>
      <ActionTriggerPopup>
        <PopupType>Mod1</PopupType>
      </ActionTriggerPopup>
    </Values>
  </Action>
</Item>
```

**What receives the answer?** An action request supplies no native reply callback. Put your effect in the button's Actions or Command. A building move has its own callbacks. In the Ubisoft test, Return moved the selected residence (Mod1) or lumberjack hut (Mod60). Cancel kept each in place. A third button labelled Close executed its own action and left the building in place. There is no third move callback. Escape selected the cancel button on the residence. A close label does not create an X or give the caller a new result.

**Order matters.** Wait for the previous dialog to finish. With Vanilla slots and `CloseOnSelectionChange`, a second request closed the first window without running either button action. Only a later request displayed the second window. The extension adds slots and preserves this behavior. An action log does not identify a unique request instance. A quest or scenario needs its own binding. A successful invitation cancellation can decline the quest. A scenario reset can affect account progress.

The reverse test used Mod2 for the hut and moved it first. All three inputs worked again for both buildings. The save test restored delayed Mod1 and Mod60 requests after a restart. Saving after the first response kept only Mod60, and loading then cancelling it cleared the last request. Keep the same assignments in saved games, including games with delayed actions. Never load a save with pending extra popups without the matching host, module and definitions.
