# Native LOS early returns and NativeFixes 0.1.1

The [combat audit](nativefixes-combat-audit-20261214.md) describes the original firing paths and pins the pre-change consumer. Its description of the old default remains historical. This follow-up tests only the two early exits of HasLOS. RVAs below are hexadecimal.

| Image SHA-256 | HasLOS | Deleted exit | Walking success | Diagnostic helper and zero gate |
| --- | --- | --- | --- | --- |
| Ubisoft `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` | CF3550 | CF3C86 | CF362D | D66310 / 62B6FC8 |
| Steam `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` | CF6EF0 | CF7626 | CF6FCD | D69CB0 / 62BC2B0 |

## Original-code offline controls, 2026-12-14

The local MSVC 19.41 x64 probe used `OfflineImage` from `NativeModBase/tests/offline_image.h` with full-file identity checks. It called the original unmodified entry as bool(Attackable*, float[2], uint8, object*) with zero X/Z. Both images had zero at the gate above, allowing the auxiliary call to return without initialized game services. No original file or analysis database was saved.

- Put the owner pointer at component +8. With WORD bit 0x4000 at owner +0x2E, the result was false with zero property calls.
- Reverse the synthetic pair. The other owner had a clear deletion bit and a fixture property function at vtable +0x18. It required ID 0x16F and returned non-null for flag 0 then null for flag 1. The result was true with exactly two queries. This branch exits before the later Walking helper and terrain/cache work.
- Both outcomes held for incoming third bytes 0, 1 and 255 on both images. Twelve calls passed. Fixture SHA-256 `c7ad4613c7c278158620e7c1f68c2abc868a261597c735c3ee79efb0522a6dcb`. Local source and log are under `ModDrafts/NF-20261214/out` as `los_fixture.cpp` and `los.log`.

The synthetic requests distinguish ownership and branch order. They do not establish that an inconsistent Walking lookup or a deleted primary occurs in combat. No two-live-object terrain comparison, cache rebuild, tower scenario, game, save or multiplayer test was run.

## Implementation review

The `NativeFixes` consumer no longer subscribes to the reverse query by default. Existing explicit opt-in retains the v1 semantics. Inactive blueprint cleanup now receives NONE from this consumer, preserving the same original inactive call. No physical target, ABI, trampoline, activation, lifetime or persistence change was needed. Host preflight and original-byte evidence remain under the [existing contracts](native-fixes.md). Other modules can independently request the same hook.

The local combined Release build passed 30 CTest cases, including both profile preflights, original notification comparisons, DLC fixtures, host composition, blueprint adapters, chain ownership and real consumer DLL registration against a mock SDK. The latter covered missing and shipped INI files, explicit LOS off/on and both vote results when enabled. The tested local DLL SHA-256 was `856a8bcf2b591a55bb217e3c8b7fe16243a7440cf07f5bf5f8f7c222d70e13ce`. These checks do not certify live hook activation or gameplay.
