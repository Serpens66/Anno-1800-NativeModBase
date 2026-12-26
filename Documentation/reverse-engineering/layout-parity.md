# Layout parity for Ubisoft 34203 and Steam 34201

The [initial catalog transfer](native-modbase-development.md#shared-layout-catalog) had paired evidence for 78 partial views containing 219 fields. This follow-up compares the remaining 344 views containing 958 fields. No member offset, storage width or virtual slot difference was identified in the compared evidence. The two profiles now share 422 declarations covering 1177 fields per build.

## Inputs and scope

The local Windows x64 images were read offline. See [build comparison](build-comparison.md) for executable context. The exact SHA-256 identities are

- Ubisoft 34203 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`
- Steam 34201 `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7`

Each view retains its original audit for receiver identity, interpretation and extent. The additional evidence is paired at the routine or data-table level. It does not independently reconstruct every field from Steam. A combined load, vector header, element stride or adjusted subobject can establish several offsets without a separate instruction for each one.

## Comparison

1. Pair primary code using unique ordered sequences of seven PE unwind entries, comparing lengths and spacing after hashing. Allow consistent interpolation between anchors, equal intervening gaps and adjacent fragments. Two local ranges with different padding use their bracketing anchors and explicit lengths.
2. Compare 539 distinct primary ranges. Permit direct branch and RIP-relative references, indexed static tables and local switch RVAs to move. Keep ordinary member displacements, widths and register addressing. Matching a call instruction does not establish equivalence of its destination.
3. Follow 26 paired entry jumps to secondary code. Five bodies pass the range comparison. For 21 with different code generation, compare ordered non-stack, non-RIP memory operands including mnemonic, size and addressing. Ignore NOPs and three extra Steam operations through immediately preceding RIP-derived global addresses. One DWORD store to the same destination uses EDX versus an immediate. Its value is outside this comparison.
4. Cross-check 13 concrete table pairs against the catalog slots by mapping the pointed-to code independently. Other virtual offsets rely on the code witnesses in their original context.

For example, the [condition creation context](nonnetwork-conditions.md) uses a WORD at +0x30 at Ubisoft RVA 13C65E6 and Steam RVA 13C9F86. The high byte supplies +0x31 in both. The ordinary [storage table](economy-storage-lifecycle.md) moves from 5148A88 to 514C118 while the observed slots remain at +90, +98, +C0 and +C8 (hex). Neither address change is a universal conversion rule.

## Reproduction and limits

In the local Native repository, run the following with the two user-supplied files. The [public repository](https://github.com/Serpens66/Anno-1800-NativeModBase) may lag local changes. The comparison used Python 3.12, pefile 2023.2.7, NumPy 2.3.4 and Capstone 5.0.7.

    python -B Anno1800Types/tools/layout_parity.py <Ubisoft.exe> <Steam.exe> --details

The optional TSV output lists primary witness RVAs, secondary body starts and table bases. A range can support several views. The local Anno1800Types/tools/witnesses.tsv records owner, declaration fingerprint and Ubisoft evidence RVAs. Field definitions stay in the canonical layout files. Review changed declarations and paired sites together before refreshing evidence.

This is static storage evidence for two images. Unobserved members, complete sizes, virtual signatures, call behavior, future patches, safe writes, save compatibility and multiplayer behavior remain outside its scope. No game session was used.

The later [Item group comparison](enum-profile-comparison.md#exclusivegrouptext-reset-and-xml-inheritance) adds the WORD at Item +1E to AllocationItem. The same 344 follow-up views now include 959 fields. The initial transfer counts above describe the earlier audit, not the size of the whole current catalog.
