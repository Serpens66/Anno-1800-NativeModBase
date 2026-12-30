# The common path of ts objects

Static read on 2026-12-30, Ubisoft `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. Addresses are RVAs. Steam was not examined for this page. The effect on two stored asset objects was seen in the game, see [UI extensions](ui-extensions-20261230.md#lua).

An object from `ts` does not know what it stands for. The game keeps one global path for all of them, a vector of `38` byte entries at `[62B7218]`, each with a wide name at `+0` and arguments at `+20`.

| Step | Effect on the path |
| --- | --- |
| Entry below `ts`, for example `GetAssetData` (`1256CF0`) | calls clear `127F930`, then appends its own word and arguments |
| Reading a value, for example `Guid` of an asset (`FD3010`) | appends its word, then resolves the whole path from the root |

- 2346 functions refer to the vector. Clear has 140 callers. The binding catalogue lists 140 functions of `CRootTextSource*MT` besides `__index`, so every entry of the root clears the path. Examples are `Participants`, `Objects`, `GameObject`, `MetaObjects`, `Area`, `Selection` and `AssetData`.
- `7339B0` writes the path as text, which is then resolved. The reader of `Guid` does not remove its own word afterwards. This matches the report that a stored object answers right once and wrong from the second access on. Other readers were not followed one by one.

## Consequences

- A stored object answers for the latest path, not for its own.
- `ts.GetX(...)...` written out from the root is always right, because its first step clears the path.
- An argument that itself reads from `ts` is safe only if Lua evaluates it before the outer path begins. In `ts.Participants.GetParticipant(ts.A.B)` the prefix `ts.Participants` comes first, so the argument replaces it. This follows from the static reading and was not tried in the game.

## Keeping a reference

Store the names and arguments that lead to the object and repeat them from `ts` on every access. This needs no hook. [LuaExtension](../../LuaExtension/README.md) does it as `ext.ts`, with the arguments evaluated before the path begins. Tested in the running Ubisoft game in single player on 2026-12-30: assets, participants and 60 objects read alternately matched direct reads, `SetCompanyName` through a stored `Profile` worked twice, and 10,000 reads took 0.016 s against 0.015 s with `ts`. Not tested in multiplayer or on Steam.

A native fix would have to save and restore the path in all of these functions. The replay in Lua reaches the same result without a change to the game.
