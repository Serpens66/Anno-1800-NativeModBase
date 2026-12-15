# ParticipantID: compiled vocabulary, identity and capacity boundaries

This documentation-only audit follows a representative ParticipantID chain from profile parsing and save codecs through profile lookup, Meta/Session creation, callback context and cleanup. It deepens the [enum extension overview](enum-extension-overview-20261215.md) and [codec contracts](enum-codecs-20261215.md). It distinguishes an enlarged enum vocabulary from additional instantiated participants, human slots and message channels. No enum, game data, mod or executable was changed.

## Exact inputs and limits

The installed Ubisoft executable was freshly hashed as `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. datasets.xml was freshly hashed as `814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48`. All RVAs below belong to that executable, base`140000000`. Binary Ninja Free6.0.10905 supplied complete selected Pseudo C; Capstone independently decoded original PE bytes, including selected leaf code. The [receipt](../reference/enum-participant-capacity-20261215.json) records complete tables, field witnesses, exports/pages and instruction hashes.

Raw evidence is local under `ModDrafts/Enum-Capacity-20261215/out/participants/`; [configuration](../setup.md) resolves supplied paths. This is a bounded chain, not a census of all169-related instructions or participant consumers. No original-code execution, attempted extra participant, game/save roundtrip, network/MP test, Steam transfer or runtime safety certification was performed. Historical pins remain exact.

## The169 names and persistent IDs are different tables

The complete supplied ParticipantID family (DataSet Id349) has169 entries. Native name-pointer table **`506AB90`** contains169 names; native WORD-ID table **`5069B60`** contains169 persistent IDs. Every native name/ID pair was compared to its XML item. Native ordinals follow the table positions, not necessarily the numeric XML Id.

| Name | Native ordinal | XML/persistent ID |
| --- | --- | --- |
| Human0..Human7 |0..7 |0..7 |
| Neutral |8 |8 |
| Advisor_01_Hannah_BlackDress |12 |69 |
| Scenario4_Book |148 |170 |
| Mod1 |149 |171 |
| Mod9 |157 |179 |
| Mod20 |168 |190 |

Mod1..Mod20 already exist in the compiled vocabulary. Adding another **asset/profile** assigned to an existing supported ordinal is different from appending a170th ParticipantID. Reordering entries would change ordinal identity even when their persistent IDs were retained. The XML warning to preserve order is consistent with the indexed native table use; no dynamic rebuilding from a modified datasets.xml is established.

## Parsing and save conversion impose separate169-entry bounds

| Boundary | Concrete contract |
| --- | --- |
| `2138410(string*, defaultWORD)` | Scan169 names at`506AB90`; recognized name returns ordinal; `[NONE]` returns`FFFF`; unknown returns supplied default. |
| `21384C0(outString*, enumWORD)` |0..168 select names; `FFFF` prints **invalid**;169 prints **count**; other values print **unknown(%i)**. |
| Profile parser`23390E0` | Named ParticipantID is parsed through its own169-name loop and stored in asset-record **WORD`+2C`**. Unknown name retains previous/default; `[NONE]` writes`FFFF`. |
| `25B7E0` | Save ID codec: known ordinal maps through169-WORD table`5069B60`; reading a two-byte **id** searches169 IDs and returns the matching ordinal/default. |
| `25AED0` | Name-based archive representation **ParticipantID**, using the same fixed-name converter. |
| `25BB20`, `234D80`, `2467C0` | Selected archive wrappers combine ID, numeric and name compatibility routes, with WORD destinations/defaults. |

The numeric archive fallback reaches generic`2327E0`: a DWORD value is read and its low WORD stored, without this route validating against169 names. This is not a numeric-string fallback in profile XML, and accepting a numeric saved value is not proof of safe support by runtime consumers. The participant owner serializer example`217840` uses named ParticipantID through`234D80` into WORD`+8`; its selected mode5/11 branch is not a universal save-owner layout.

The profile parser was exported through its reported1373-line end. Its ParticipantID field is distinct from ProfileType and other profile configuration fields. It establishes how a profile can acquire an ordinal; creation still needs a profile asset, its typed records and the relevant lifecycle gates.

## Default profile lookup is length-based, not a169-slot claim

**`203F100(dataHub*, participantWORD)`** searches a sorted vector whose begin/end are dataHub`+F60/+F68`. Records have stride`0x20` and a participant WORD key. The record's value is a small-vector-like profile list; the routine returns its first profile GUID when nonempty, otherwise0. Its local zero/default record is separate from the enum tables.

Both Meta creation`9B5EF0` and Session creation`2622D0` call this helper when no explicit profile GUID is supplied. Therefore extending a name table does not supply a default profile. Conversely this inspected lookup derives its search length from record begin/end; calling it a fixed169-element array would be inaccurate. The complete writer/registration lifecycle populating the profile map is not closed here.

**`2040940`** separately retrieves related/dependent participant records from dataHub container`+FA0`. Session creation can enumerate those results and recursively request missing related participants. The profile lookup and this relationship list are different data structures; neither is generated merely by appending an enum name.

## Meta creation, session creation and separate identities

The selected Meta path is:

    participant ordinal + explicit/default profile GUID
      -> 9B5EF0 CreateParticipant_IfNecessary
      -> profile/typed-record and existing-participant gates
      -> 9A3F50 MetaGameObject creation
      -> E1A250 object initialization/registration
      -> active participant-key -> MetaOID entry
      -> registered creation callbacks under participant TLS scope

**`9B4760(manager*, participantWORD)`** checks existence by a binary search in the Meta ParticipantManager's sorted vector at **`+30/+38`**. Records have stride16, a WORD participant key at`+0` and a64-bit MetaOID value at`+8`. Its comparisons use signed16 ordering (`9B478C/9B4791`, `9B47BB/9B47BF`). The search length comes from vector bytes/16; it is not bounded by169 in this helper. Return is an existence Boolean despite the inferred pointer signature in Pseudo C.

Creation`9B5EF0` first rejects an already-present participant, handles a distinct ordinal`40` hex special gate, resolves supplied/default profile data and requires the inspected typed records. On the admitted path,`9A3F50` allocates/obtains a Meta object and invokes`E1A250`; the manager stores the new object's MetaOID in the participant-key vector through`90B5F0`. Callbacks and further notifications follow. This is not a guarantee that every supported name has valid profile data or that all such participants should coexist.

Original initialization **`E1A250`** stores:

| Meta-object field | Width | Source |
| --- | --- | --- |
| `+A0` |64 bits | MetaOID/object identity argument. |
| `+A8` |16 bits | Participant ordinal argument. |
| `+AA` |8 bits | Separate state/status argument. |
| `+90` |32 bits | Profile/asset GUID argument. |

These are separate fields, not one packed participant-and-status integer. The64-bit object identity is used by the Meta object registry; it is not the XML ParticipantID Id. See [object identity and lookup](object-component-foundations.md) for the separately audited packed session OID; its middle WORD's low six bits select a session, not a demonstrated participant slot. No new universal OID bit allocation is inferred here.

Session creation **`2622D0`** has its own participant-key container at manager`+38`, duplicate-insertion result, profile gates and object creation through`887510`. On failure it can remove its tentative entry. Success records object OID, notifies registered callbacks and can call Meta-side`9B7940` before processing related participants. A Meta participant and its Session participant object are separate lifecycle observations.

## Cleanup is a stateful inverse, not just removing a name

Selected Meta cleanup **`9B8210`** finds the participant-key entry and corresponding Meta object, checks its state, processes owned/session objects and dispatches removal notifications. The admitted terminal branch notifies registered removal callbacks, calls`E1AED0` on the Meta object, records the former key/value in manager`+50`, shifts following16-byte active records and reduces the active vector. This is a conditional route with extensive object/session gates, not unconditional immediate removal for every call.

Thus an extension must preserve participant-key ordering, object references, callback context and cleanup ownership. A newly recognized enum label alone creates none of these relationships. The complete lifetime of retired records, all dependent objects and save/MP teardown is outside this audit.

## The dangerous count/scope-sentinel collision

**169 (`A9` hex) is already control state, as well as a vocabulary count.** In Meta creation's callback loop`9B64B4..9B6503`, the game reads current participant WORD from TLS`+1574`, installs the created participant, invokes the callback and restores the former value only when that former value differs from`A9`.

Appending an ordinary new participant at ordinal169 without changing this contract would collide with that **do-not-restore scope sentinel**. For a nested call entered under a genuine participant169, the old value would satisfy the sentinel branch rather than ordinary restoration. This is a concrete static compatibility conflict; it is not a reproduced live failure or a complete prescription for moving the sentinel. Every owning producer/reader of that sentinel would need auditing together.

`FFFF` is a different invalid/default sentinel used by the enum codecs. Spare WORD bits therefore do not imply that all numeric values are immediately available. Signed16 ordering in the active-key helper is another concrete contract for any much larger extension.

##169 vocabulary entries, eight Human labels and sixteen slots are not one limit

| Observed number | Exact inspected owner | What it establishes |
| --- | --- | --- |
|169 | Name/ID codecs and selected profile parser | Current compiled vocabulary/conversion capacity, plus the colliding count sentinel. |
|8 | Helper`203F220` | Explicitly returns true for ordinals0..7, the eight Human labels; false outside that range. Its eight jump-table entries all select the true return. This is a classification rule, not evidence that eight simultaneous humans are supported. |
|16 | ParticipantManager constructor`9B27B0` | Allocates a separate`0xB10` block and initializes16 groups at stride`0xB0`; owned pointer at manager`+98`. Its complete role is not established by this constructor alone. It is not the active participant-key vector. |
|16 | Earlier [message pipeline](meta-message-pipeline.md) | Concrete local message-collector slot capacity with separate slot-to-participant mapping, and WORD participant routing. It is not a169-entry participant table or a tested human-player allowance. |

The earlier message audit establishes optional participant routing as two bytes from TLS`+1574`; it also distinguishes the slot index from its mapped participant context and operation target. This chapter retains that evidence's date/scope rather than claiming new network-protocol closure. Neither a sixteen-slot allocation nor16-bit routing certifies additional simultaneous players, network interoperability or safe new identities.

## What is now known for a real extension

A true170th ParticipantID requires more than a new dataset item: compiled name/ID conversion and per-field parser bounds, the169 count/scope-sentinel collision, profile and dependency registration, participant lifetime/keys, and each concrete consumer's own classification/slot/storage contract must agree. Dynamic key/profile vectors in this chain are useful extension surfaces, but do not neutralize the fixed vocabulary and sentinel consumers around them.

Existing Mod1..Mod20 avoid adding a new ordinal at the enum boundary; this is a distinct situation from extending beyond Mod20. Their availability does not prove that every profile, AI subsystem, UI path, diplomatic relation, session or multiplayer flow supports arbitrary extra participants. Those unreviewed consumers remain explicit rather than being replaced by an invented global169-player limit or a claim that WORD capacity makes the extension safe.
