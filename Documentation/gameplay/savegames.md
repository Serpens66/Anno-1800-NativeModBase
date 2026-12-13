# Save evidence for native investigations

Work on disposable copies supplied by the user. Record source/save hashes, game/profile identity, DLC and active module versions. Compare before, after write/save and after reload for the same object identity and owning state. A changed live field is not proof of persistence, and absent ordinary object serialization is not proof that native map-backed reconstruction can be skipped.

Separate saved definitions, runtime pointers and restored indexes/caches. Preserve private saves outside Git and summarize the relevant evidence without account identifiers. The [DLC mine test plan](../reverse-engineering/native-fixes-tests.md#dlc-mines-and-changemine-research-only) illustrates the required writer/state/reader comparison.
