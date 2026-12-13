# Feature-specific native audit

Complete this audit before native behavior-dependent proposals, implementation or tests. Match the user's actual executable hash/storefront and extracted data; a GUID hit, old mod or normalized instruction match is not a native contract.

1. Identify the defect, intended scope, reproduction/control case, owning state and all relevant entry points.
2. Read complete owning assets, every BaseAssetGUID ancestor, template composition, property defaults, schema types and datasets. Distinguish references, enums, dense runtime indexes and object identity; an omitted XML node may inherit an effective value.
3. Trace native callers, arguments, hidden out/return storage, register widths, signedness, units and return use. Include invalid/empty/error/fallback paths and deferred consumers.
4. Close state origin, owner/context, writers, normalization, lifetime, destruction, persistence and downstream readers for the intervention. Do not equate an isolated function or protected-section address with understood semantics.
5. Record exact RVAs and loaded bytes per supported profile, expected original side effects and once-only operations. NativeModBase owns audited adapters; consumers use value contracts.
6. State source evidence, bounded static closure, model/original-code offline evidence and outstanding live/save/MP questions separately. Prefer the verified source defect and justify any compensation by benefit/risk.

See the [baseline](../reverse-engineering/baseline/README.md), [native contract worksheet](../templates/native-contract.md), [safety gates](../reverse-engineering/native-safety.md) and [decision rules](../reverse-engineering/AGENTS.md).
