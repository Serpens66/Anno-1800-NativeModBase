# Enum profiles, 2026-12-24

Addendum to the [category audit](enum-extension-specification-20261215.md), [UniqueType consumers](enum-uniquetype-specification-20261215.md) and [initialization audit](enum-toolone-initialization-20261215.md). Hexadecimal RVAs. Local original game images, SHA-256

    Ubisoft 34203 b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535
    Steam   34201 c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7

Run [verify_enum_inventory.py](../tools/verify_enum_inventory.py) with --json from the configured environment. Both images contain the same 520 names in ordinal order for the 12 reviewed categories. The 156 XML bindings use one local extraction. Each profile has 12 unique aligned pointer lists and six unique matching WORD sequences in readable non-executable file data. A sequence match alone does not establish a codec. Other representations and independent Steam XML parity remain open.

## Ordinary UniqueType

| Evidence | Ubisoft | Steam |
| --- | --- | --- |
| Names and WORD IDs, 38 pairs | 52BF130 / 512DB20 | 52C29F0 / 51311B0 |
| Building parser and forward conversion | 20775A0 / 213DFA0 | 207AF50 / 2141950 |
| Unique row and reverse conversion | 207A460 / 213E050 | 207DE10 / 2141A00 |
| Archive routines | E191F0 / E19AE0 | E1CB90 / E1D480 |
| Registry cell | 62D5060 | 62DA330 |
| Worker and stage dispatcher | 2043D90 / 2044830 | 2047740 / 20481E0 |

Check each instruction against the selected image in [the host layout](../../NativeModBase/unique_types.h). Indexed and RIP-relative references, bounds and function entries were compared separately. Steam 207C743 calls 2141950, default forwarding FBC2C2B reaches 207DE10. Steam 20478D1 publishes the registry before stage zero. The two offline image tests execute the original short-string inverse paths before and after the edit. The [parent tests](../../NativeModBase/tests/module_parent.cpp) exercise the original menu with fixture services. Neither test runs a Steam game.

## Ordering constraints

The integrated loader returns a first sorted vector at A65DA in both profiles. Its 98-byte (hex) records carry path, name and ID at +0, +20 and +40. A6B56 belongs to a separate sort. Startup paths through 2037DB0 / 203B760 can publish the registry independently of the loader pass from 3BCAE9 / 3BFDD9. The first sort is not proven to precede the current startup gate. Measure first use and reload separately before enabling dynamic content.

The meta manager call at 360B39 / 363E29 precedes GameSessions at 360CA7 / 363F97. Its child dispatch at 70656C / 70984C can already deserialize the MetaObjectMap (9E30EB / 9E6A3B). Session callbacks alone are too late for a general saved mapping. The pre-meta load boundary, successful publication, cancellation and translation of process ordinals versus saved identities require separate runtime tests.
