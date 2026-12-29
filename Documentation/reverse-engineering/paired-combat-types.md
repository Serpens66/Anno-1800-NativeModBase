# AttackType and AttackableType on both builds

An attack can pass the weapon check and still fail to damage a particular neighbour. The weapon can use any of three permission bits. An explosion asks again for the untargeted bit of each candidate, using the effective source at impact. A retained target ID, a visible status effect and a change to hit points therefore answer different questions.

## Evidence and scope

The comparisons below use original, user-supplied Anno 1800 images with preferred base `140000000`. Addresses are hexadecimal RVAs in Ubisoft / Steam order. A single RVA marked “both” is identical in both images. Member offsets are hexadecimal. Counts, modes and ordinals are decimal unless prefixed with `0x`.

| Build | SHA-256 |
| --- | --- |
| Ubisoft 34203 | `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` |
| Steam 34201 | `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` |

The [earlier specification](combat-enum-extension-20261215.md), [owner evidence](../reference/combat-enum-extension-20261215.json) and [routing evidence](../reference/combat-enum-functional-routing-20261215.json) retain the original Ubisoft findings and data identities. The earlier example of five extra values per category was a layout calculation. It established no game-wide limit.

The follow-up compared the original schema, property and template files and both asset exports against the eight recorded hashes. The local static checks covered 122 selected owner and reader ranges, 61 AI, danger and archive ranges, and 58 selection, firing, impact and archive ranges. These sets overlap. Comparisons accounted for relocated operands and separately checked relevant targets, tables, memory widths and control flow. They include partial ranges. Searches for direct calls, jumps and table references cannot exclude all indirect uses.

To repeat the portable inventory, follow [setup](../setup.md) and run `python -B tools/verify_enum_inventory.py` from Documentation. Check the addresses below in the matching images. [Anno Asset Browser](../reference/anno-asset-browser.md) at revision `b7f674c37377c2cfb5b8e56da3c6ae63c39f169d` and its `anno_research twin` searches supplied leads. The listed instructions come from the original images. The additional local evidence in `ModDrafts/EnumLab/out/C45` is unpublished. It includes `owners/sites.tsv`, `core/vocabulary.py`, `ai/evidence.json` and the paired `routing` tables. The addresses and checks here can be used without those files.

## Names, ordinals and permission bits

| Domain | Native names in ordinal order | XML IDs in that order | Name table |
| --- | --- | --- | --- |
| AttackType, dataset 2082 | Warship, HunterAirship, BombardierAirship, HarbourTower, Flak, Seamine | 0, 1, 5, 2, 3, 4 | `52BB808 / 52BF000` |
| AttackableType, dataset 2079 | Ship, Airship, HarbourBuilding, IslandBuilding, Seamine | 0, 1, 2, 3, 5 | `52BB7E0 / 52BEFC0` |

Neither table contains a Mod name. Each image has ten checked image-relative indexed loads and six RIP-relative references across the five relevant binders. An apparent target-ID sequence at `512F4E0 / 5132B70` continues with 8. Its six WORDs belong to the inspected DiplomacyState codec. `F33E50 / F377F0` indexes that sequence and `F16960 / F1A300` connects it to State, DesiredState, StateAdded and StateRemoved. No separate persistent mapping for these combat IDs was established by this match.

The asset properties Attacker (selector `13C`) and Attackable (`13B`) store their respective Choice as a WORD at `+10`. Their XML entries are `2067D60 / 206B710` and `20658B0 / 2069260`. The two Choice loops compare against **counts** 6 and 5 at `2067EE2 / 206B892` and `2065A07 / 20693B7`. After reset, an unmatched token can leave the preloaded value in place. Explicit `[NONE]` gives `FFFF`. The six-character token length is independent of the number of names.

The remaining seven bindings belong to MilitaryFeature. They are the CanAttackTable row, its three flag fields, two nested danger arrays and one independent upper layer array. In both exports only GUID 140999 explicitly supplies MilitaryFeature. The two exports differ in permissions, including the untargeted masks. Their contents alone do not determine runtime precedence.

## ToolOne XML stream

The shared layout field `ToolOneXmlStream.reading` is **one byte at +91 on both builds**. Its owner is the synchronous XML stream passed as the second argument to the property binder. Inside the node helpers RCX is that stream and RDX points to a null-terminated name.

| RVA on both | Original bytes | Operation |
| --- | --- | --- |
| `8C25A` | `80 B9 91 00 00 00 00` | Entry helper `8C250` compares the byte with zero. Nonzero takes the child search at `8C2B6`. |
| `8C2B6` and `8C2C3` | `4C 8B 51 20`, `4D 8B 52 20` | Load current node from stream `+20`, then first child from node `+20`. |
| `8C2F7` | `4D 8B 49 28` | Advance to the next sibling at node `+28`. |
| `8C3E4` | `80 B9 91 00 00 00 00` | Exit helper `8C3E0` tests the same flag. Nonzero enters the pop at `8C3FC`. |

On the read path, exact names at node `+8` take priority. After an unsuccessful exact scan, the helper permits a name followed by one trailing space. With R8D zero a miss goes through `8C070` and returns AL zero without a push. Success calls `8C370`, which saves the current pointer on the stream stack (begin, end and capacity at `+8/+10/+18`) before setting the new node. A full stack can grow via `90F10`. On exit the helper restores the previous pointer and decrements the end by eight when the stack is nonempty. The zero-flag branch enters output handling via `8B120` and `8B280`. Repeating a traversal there can emit data. The read flag is valid for this operation only.

## MilitaryFeature lifetime

The original selector `1A8` allocates `168` bytes at `1FEB743 / 1FEF0F3`. Both images place three DWORDs per source at `+10` with stride `C`, nested WORDs at `+58` and `+64`, and the separate InfluencedDangerLayer array at `+114`. The vector at `+120` owns its storage. The upper array has a distinct XML and copy contract. The inspected runtime danger readers use the nested arrays.

| Phase | Ubisoft / Steam | Verified behaviour |
| --- | --- | --- |
| Constructor | `22BDCF0 / 22C16A0` | Empty rows, scalar layer defaults for nested arrays and zero upper entries. |
| Default input | `22BD8C0 / 22C1270` | A present row default clears eight plus four bytes. A present DangerTable applies ContainerValues, resets its record and then reads named overrides. |
| Reset | `22BDF30 / 22C18E0` | With a baseline, copy rows and both kinds of layer arrays. Without one, reset rows and upper entries but leave nested layers intact. |
| XML | `22BE4D0 / 22C1E80` | Dispatch virtual reset at slot `+18`. Copy nested danger from the baseline or default **before** checking for the optional DangerTable node. |
| Nested copy | `22BD330 / 22C0CE0` | This leaf outside the unwind index copies groups of six influenced and five respected WORDs. Row and upper copies also use groups of six. Merely changing the loop limit can overrun a partial group. |
| Clone and copy | `22BF7F0 / 22C31A0`, `22BF840 / 22C31F0` | Allocate, construct, then copy with a separate vector operation. |
| Delete and teardown | `22BDE00 / 22C17B0`, `22BDE40 / 22C17F0` | Destroy the vector and original arrays, then conditionally perform sized deletion. |

The row binder at `22BC010 / 22BF9C0` tests field presence independently. A missing field preserves its previous mask. An empty field clears that column. Unknown and `[NONE]` tokens add no bit. The shared danger default at `6426590 / 642B7C0` has 22 bytes of payload and the next guard at offset `+18`. Enlarging the record in place would reach an unrelated default. The baseline resolver jumps from `22BF770 / 22C3120` to `77478B0 / 18421100`. It can return null.

The [original owner analysis](combat-enum-owner-layouts-20261215.md) also needs a distinction between unique and shared exception actions. Factory state 424 uses the sized free at `4D840B0 / 4D87FC0`. Clone uses `4D9D2F0 / 4DA11D0`. The row cleanups `4D88760 / 4D8C640` and `4D88860 / 4D8C740` also occur in the unwind maps of **other** properties at `2086E20 / 208A7D0` and `2086F80 / 208A930`. Changing such a body affects both owners. The nested destructor `22BCF50 / 22C0900` has its own cleanup actions. The default getter and exit callback also share two actions. These are static FH4 findings. No original exception was induced.

## Permission and selection

`CanAttack` at `13B14C0 / 13B4E60` receives source in RCX, target in RDX and mode in R8D. AL reports the decision. Source resolution at `13B1770 / 13B5110` supplies both a validity indicator and a WORD. In mode 2, Seamine component `164` supplies ordinal 5 first, then Bombarder `13D` can supply 2. Otherwise the regular source comes from Attacker. The target getter at `CEF330 / CF2CD0` reads Attackable independently.

| Check | Ubisoft / Steam | Original bytes |
| --- | --- | --- |
| Source last ordinal, twice | `13B153B / 13B4EDB`, `13B15AB / 13B4F4B` | `66 83 FB 05` |
| Target last ordinal | `13B15B5 / 13B4F55` | `66 83 FF 04` |
| Last mode | `13B15BF / 13B4F5F` | `83 FE 05` |
| AI restriction | `1078923 / 107C2C3` | `66 41 83 FF 05 77 54` |

The six entries at `13B1754 / 13B50F4` select targeted attack for modes 0, 3 and 4, automatic attack for 1, untargeted damage for 2 and the union for 5. A HarbourBuilding case can convert mode 1 to 4 using a separate record byte at `+230`. The record's flag name remains unresolved. Source, target and mode checks are independent. Diplomacy, object state and other vetoes still apply.

One DWORD per column holds target bits 0 through 31. With this stride, target 32 would index the following column. The sign-extended immediate in the AI comparison can encode a positive maximum of 127 when comparing the **last ordinal**. A loop comparing the **count** cannot encode positive 128 in the same form. These are local representation constraints. Vanilla admits six sources and five targets.

The [automatic candidate search](combat-enum-target-search-20261215.md) at `CF7B40 / CFB4E0` requires Bombarder on the target asset only for sources 1 and 4 and excludes it otherwise. Walking, visibility and Attackable predicates still apply. The circle comparison at `CB3900 / CB72A0` uses horizontal coordinates. The earlier five-entry description needs a correction. The indexed base `CF8448 / CFBDE8` has eight consecutive identical destinations at indices −1 through 6, starting at `CF8444 / CFBDE4`. All eight point to `CF7C94 / CFB634`. This observed byte range does not establish eight reachable shape types. The existing shape 2 branch jumps past the table.

## AI and danger

The restriction passed to `1078540 / 107BEE0` is R9W. The two direct call sites in `107E200 / 1081BA0` pass `FFFF` for ALL and 4 for the Flak subset. Any value above 5 skips equality in the original code. Values 0 through 5 compare against the configured source WORD. ALL still obeys participant and object checks. The defense producer at `18C996E / 18CD32E` separately selects family 1 only for Flak. A target mask grants no such role.

| Runtime lookup | Last ordinal check | Load | Layer limit |
| --- | --- | --- | --- |
| Influenced by attacker | `CFB49A / CFEE3A` | `CFB4A4 / CFEE44`, `0F B7 5C 47 58` | `CFB4A9 / CFEE49` |
| Respected by target | `13B1F0E / 13B58AE` | `13B1F14 / 13B58B4`, `0F BF 7C 47 64` | `13B1F19 / 13B58B9` |

Both layer checks accept 0 and 1, producing grid tags 2 and 3. Both original loads use a signed one-byte displacement. The source registration keeps one membership bit per participant in three QWORDs at runtime Attacker `+48`. It does not track a separate bit per layer. The participant selector `FFFF` on this route is independent of the AI restriction. The target route returns a four-byte descriptor with tag at `+0` and participant WORD at `+2`, or zero on failure. Registration, a grid write and a change in path selection are separate observations.

## Firing and damage

A selected ID can reach primary target `+18` without a direct permission call in the setter. Retention and the two ordinary firing checks at `CF6A37 / CFA3D7` and `CF67DE / CFA17E` use mode 5. A weapon with only the untargeted bit set can therefore pass this test. `CF8510 / CFBEB0` can route straight to damage if the resolved projectile property is missing. A hit-point change by itself does not establish a projectile launch.

**Width correction to the [trajectory chapter](projectile-trajectory-20261215.md).** The observed runtime Projectile state at `+BC` is a BYTE. Initialization at `D8A77D / D8E11D` stores 1 with `C6 83 BC 00 00 00 01`. The stores of 2, 3 and 4 at `D8A423 / D8DDC3`, `D8ACC9 / D8E669` and `D898E4 / D8D284` are also byte writes. Dispatch at `D89713 / D8D0B3` loads it with `0F B6 8B BC 00 00 00`. The ProjectileState archive call at `D8DDA7 / D91747` uses the byte codec at `99A40` on both builds.

State 2 reaches impact at `D8AB40 / D8E4E0`. The inspected direct path from `D8B3A0 / D8ED40` calls the damage body without directly repeating CanAttack. With Exploder, `D8BD60 / D8F700` uses the resolved shooter or falls back to the projectile object. `D8C1A0 / D8FB40` checks mode 2 for each candidate. At `D8C4FD / D8FE9D` the saved Boolean gates damage. Status effects can take another path through the projectile asset flag at `+50`. The damage body `CE8690 / CEC030` considers protection, residual damage and the signed current and maximum HP WORDs at `+3E/+40`. The setter writes `+3E` at `CEF671 / CF3011` with `66 89 43 3E`. Compare HP by object ID for each affected neighbour.

## What survives a load

- The selected Attacker and Attackable archives at `CF4DA0 / CF8740` and `CE57F0 / CE9190` include AutoAttackID and hit points. Their inspected fields contain no direct snapshot of the configured combat ordinals. The three ToolOne alternative archive slots point to `4EE00` on both images, a `C2 00 00` return.
- Pending launches and live projectiles reach the description codec `18D1810 / 18D51D0`. OwnerID and TargetID at description `+28/+30` use eight-byte fields. The description includes damage inputs but no identified standalone AttackType. Availability of the shooter and its active components can affect subsequent source resolution.
- The movement command stores the projected danger key at `+90`. `13BA7F5 / 13BE195` addresses DangerKey. Its tag and participant can survive without a copy of the target ordinal. A legacy DangerLayerID can overwrite this result. Changing a mapping between save and load can leave a retained command with a different key from a fresh projection. [Load reconstruction](combat-danger-load-rebuild-20261216.md) also depends on object state and callbacks.

The paired offline reader tests used a synthetic tree, preallocated stack and substituted scalar getters. Both original images exercised native push and pop, the null baseline and sparse binder paths. Separate permission tests used original code with synthetic objects and substituted environment and grid services. They observed arguments to grid operations. These tests establish neither live cell writes nor particular targeting, firing, save or multiplayer outcomes. The selected archives cannot rule out other caches or establish that every in-flight projectile is serialized.
