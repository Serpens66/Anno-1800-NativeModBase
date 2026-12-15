# ModuleParentType: construction-menu parent selection and the native whitelist

This documentation-only audit closes the selection-side explanation for the reported contrast: a Mod9 main building can be unique per island while its module does not automatically select that main building, although Hacienda/Dockland modules do. On the inspected native route, the parent resolver explicitly admits **four Vanilla UniqueTypes**. **Mod9 is parsed but is never looked up by this resolver.** This does not require a bitmask overflow or a failure of uniqueness registration.

## Evidence and boundary

New native semantics are static and **Ubisoft-only**, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`, raw version `21.35902.2.34203`. Addresses below are RVAs, preferred base `140000000`. The [receipt](../reference/module-parent-selection-20261215.json) binds fresh original-PE hashes, independent Capstone decoding, complete selected Binary Ninja Pseudo C and the compiled enum-name mapping. Local-only raw evidence is under `ModDrafts/ModuleParentType-20261215/out/selection`.

The companion [field audit](module-parent-enum-fields-20261215.md) owns the exact schema/parser/copy contracts. No supplied Mod9 save or complete mod fixture was executed, and no mod, configuration, executable or hook was changed. Thus the branch behavior is confirmed for this image; the user's complete failing game state has not been reproduced. The actual uniqueness registrar and limit enforcement remain separate from this selection audit.

## Parser success and automatic selection are different contracts

The module asset stores `Building/ModuleParentType` as **WORD Building-record`+150`**, using the existing UniqueType enum. The matching main building uses `BuildingUnique/Uniques` entries. The field audit confirms that both can parse `Mod9` successfully.

The compiled UniqueType name table `52BF130` maps:

| Name | Native ordinal | Dataset Item ID |
|---|---|---|
| Palace | 7 | 30 |
| Dockland | 10 | 36 |
| Hacienda | 13 | 39 |
| AirshipPlatform | 14 | 41 |
| Mod9 | 26 | 53 |

These are ordinal comparisons, not comparisons with the printed IDs. The values above are already defined categories; adding an enum entry is not needed to represent Mod9. A matching pair of parsed labels does not itself make every native consumer generic.

## The parent resolver admits only four cases

**`E55F10(outHandle, moduleAssetGUID32, currentAreaWORD, inOutMissingBool*)`** resolves the module's asset and obtains its Building record through `2007CE0`. It first requires the record's **WORD`+10==6`**. It then sign-extends **WORD`+150`** and branches as follows:

| ModuleParentType ordinal | Selected route |
|---|---|
| 7, Palace | Resolve the participant's uniqueness owner, then `E54B90` global-type lookup; additionally require the result's area to equal the requested current area. |
| 10, Dockland | Resolve the same owner, then `E54C50(type,currentArea)`. |
| 13, Hacienda | Same area-specific lookup. |
| 14, AirshipPlatform | Same area-specific lookup. |
| Every other value, including26 Mod9 | Return an empty handle without calling either lookup. Leave the caller-provided missing byte unchanged. |

Original instructions make the whitelist unambiguous:

- `E55F68` compares Building WORD`+10` with6.
- `E55F73` loads the signed ModuleParentType WORD.
- `E55F7C`, `E55F85`, `E55F8A`, `E55F8F` implement comparisons with7,10,13,14 by successive subtraction.
- The unmatched route at `E55F94..E55FA1` zeroes the returned handle and jumps to return.

There is **no mask shift, 32-bit mask boundary or truncation** on that unmatched route. Mod9's native ordinal26 would fit a DWORD bit index anyway; its printed ID53 is not what these comparisons read. The observed selection failure therefore has a concrete earlier explanation than any hypothetical bitmask overflow.

The in/out byte matters: the resolver is not an API that initializes a definitive missing-parent result on every exit. For area lookup cases it writes `missing = !IsHandleValid(result)`. For Palace it also reports an invalid/wrong-area result. On unsupported categories and some missing-owner exits it simply returns an empty handle, preserving the byte. The two callers inspected here initialize it to false, which produces the behavior below.

## Actual construction entry: parent selection versus build-start flags

**`24A8C30(assetGUID32, optionByte)`** is a concrete front-end build entry. After its ordinary manager/asset-admission checks it obtains the current area through `AFACB0`, initializes a local missing byte to **false**, and calls the parent resolver at **`24A8CD8`**.

Its subsequent paths are:

1. **Missing byte true:** call `B49550` and skip the ordinary build-start leg.
2. **Missing false, returned handle valid with a nonnull object:** prepare selection through `8DDA50`, then call the selection object's virtual **`+1A0`** with that parent object pointer and byte0.
3. **Missing false, handle empty:** omit that selection operation.
4. On both selected/empty paths, derive a **boolean indicating a valid nonnull returned parent**, then pass asset GUID and that byte to `B243B0` or `B24470` according to the incoming option.

For `ModuleParentType=Mod9`, this route is deterministically case3/4: the resolver does not search for the registered Mod9 parent, the local missing byte stays false, no automatic parent-selection call occurs, and build start continues with the parent-selection boolean false. That directly explains why a functioning one-per-island rule can coexist with failed automatic selection.

**Pointer/boolean distinction, verified in original instructions.** At `24A8D31`, RDX receives the resolved parent object for virtual call `24A8D42`. In contrast, `24A8D0C` uses `setne bpl`, and `24A8D44` uses `movzx edx,bpl` before the build-start calls. `B243B0/B24470` receive a byte, **not the parent pointer**. The parent object reaches them indirectly through the preceding selection operation and subsequent mode handling; the complete downstream selection-consumption contract is not inferred from that bool alone.

Both wrappers have immediate/deferred dispatch and converge on **`B24530(assetGUID,bool,otherOptions)`**. That entry obtains the BuildMode manager via `86DF90`, normalizes the asset through `B24640`, performs its admission/current-mode checks and passes asset plus the parent-selection byte into **`86EAB0(manager,asset,bool)`**, before separate follow-up work. Exact peer/deferred timing and all mode-class outcomes remain open. No new parent pointer is packed into the inspected GUID/two-flag operation.

## The missing-parent UI shares the same exclusion

**`E56210(assetGUID)`** obtains the current area, initializes `missing=false`, calls `E55F10`, discards the returned handle and returns only the missing byte. Therefore unsupported Mod9 can yield **false for “parent missing” while automatic parent lookup was never attempted**. A false UI predicate is not proof that the parent was found.

The concrete Lua-facing wrapper **`15CC7E0`**, registered as `GetIsUniqueModuleParentMissing`, accepts one integer-tagged argument and calls `15CDAB0`. That method constructs the text-source request string `IsUniqueModuleParentMissing` and marshals its reply. The actual mapping of this text-source request to every native UI implementation is not newly closed here. The native `E56210` caller chain and the Lua/text-source bridge remain distinct observations; string similarity alone is not used as a control-flow proof.

## Registry lookup mechanics used by admitted Vanilla types

The selected resolver obtains a participant-specific owner through **`E55E40`**, using participant WORD from TLS`+1574` and manager/container lookups. The called lookup methods themselves are not a four-type whitelist:

- **`E54B90(owner,out,typeWORD)`** scans its `+58..60` vector with stride`14` hex; it compares each entry's WORD`+4` to the requested type and returns its identity at`+8`.
- **`E54C50(owner,out,typeWORD,areaWORD)`** first resolves the area bucket through `E62E50(owner+18,area)`, then follows its list, comparing node WORD`+14` to the requested type and returning QWORD identity`+18`.

The **caller** prevents Mod9 from reaching those generic comparisons on the automatic module route. This is compatible with another consumer using the same category for uniqueness limits. It does not by itself prove that the correct Mod9 entry is registered at the expected area/scope in a particular save.

## Consequences for later correction work

The verified cause on this front-end route is **category dispatch before lookup**, not enum parsing or mask width. A later change must decide how additional categories choose global versus area-scoped lookup, how missing-owner/no-result exits report status, and how selection and build-mode flags remain paired. Merely changing the module's `ModuleParentType` field cannot make this original function handle ordinal26.

No patch is selected here. The main building's actual UniqueScope/registration, module ownership and allowed-module rules, the Building-record`+10` gate, alternative/manual build entries and save/peer sequencing still require their own contracts. The whitelist result does not authorize treating every UniqueType as a module parent or substituting a Vanilla type with unrelated global uniqueness semantics.
