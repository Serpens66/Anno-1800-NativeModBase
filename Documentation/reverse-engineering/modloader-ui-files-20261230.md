# UI files in the integrated loader pass

Paired static audit of 2026-12-30: how the integrated loader registers whole-file replacements such as the Phoenix files below `data/ui/studio/generated`, and where a native module can add files in time. Capstone listings of both executables, followed by a live test on Ubisoft.

| Build | SHA-256 |
| --- | --- |
| Ubisoft 34203 | `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535` |
| Steam 34201 | `c323fd6be31bef2cfd30a80cc6585818ba01e99799dc48e47862ab5a150da1e7` |

All addresses below are RVAs and equal in both builds.

## Order

| Step | RVA | Behavior |
| --- | --- | --- |
| Pass | `0xA5160` | Selects and sorts the mods, then handles them one after another. |
| One mod | `0xA3AC0`, call `0xA6A85` | Acceptance through `0xB7400` (call `0xA3B7C`), then the file list. |
| File list | `0xB9E30`, only caller `0xA45B3` | `(mod, vector<wstring>*)`, the caller ignores the return value. |
| Registration | `0xACF30` | Any file without a special rule is stored in the map at manager `+0x70`: lowercase path to a node with the mod at `+0x40`. |

`0xB9E30` lists a folder mod from disk at that moment (directory iterator through `0xB3C50`). With a provider at mod `+0x68` it asks that archive instead. `.xml` files go to the patcher `0xA85A0`. `.lnk` and `export.bin` have their own branches. A later mod replaces the node of an earlier one, so the last mod supplies the whole file. The registration stores neither size nor content.

## Consequences

- Two mods that replace the same Phoenix file never combine. Only the last one is used.
- A file that appears in a mod folder before `0xB9E30` runs for this mod is registered like any shipped file. No change to the loader's data is needed.
- The first 48 bytes at `0xB9E30` are equal in both builds: `48895c241055565741564157488d6c24c04881ec40010000488bda488bf10fb681900000008845704533ff4c89bd8000`.
- `observer.loader.v1` of NativeModBase fires before the pass. Several passes per process are possible, so a listener must start over with each one.

Mod fields used: ID as UTF-8 `+0xD8`, path `+0x48`, subfolder `+0x1D0`, provider `+0x68`. They are `LoaderModSource` in `Native/Anno1800Types`.

## Duplicate object GUIDs hang the scene loader

Phoenix objects with a GUID of their own (widget and animation instances) must be unique across all loaded files, not only within one file.

- `0x429B920` loads the queued templates of a scene. Its caller chain leads to `halo::CSceneLoader::LoadSceneInternal` (`SceneLoader.cpp` string at `0x422724D`).
- When loading one file returns 2 and the returned object has bit 26 of the flags at `+0x10` set, the object goes onto a wait list. The loop at `0x429BE70` then spins until that bit is clear, without a timeout.
- If the object belongs to the same batch, the bit is never cleared. The main thread waits for this worker and the game stops before the title screen, without a log entry.

Observed with a new template that was copied from `867c89f9-79d5-4175-993c-0842408ab613` under a new file UUID but kept its 12 inner GUIDs. The single waiting entry was `867c89f9`. New inner GUIDs, with nothing else changed, fixed the start. A second run with the original inner GUIDs hung again. A copy that no scene uses did not stop the start. That result 2 means "GUID already registered" is inferred from this pair of runs. Among 35647 inner GUIDs of the 6870 shipped files, six occur in two files each. Seven root GUIDs are shared by two scenes each. No file has a GUID twice, and no root GUID is also an inner one. So not every duplicate must hang.

## Evidence and limits

The shared-detour code of NativeModBase accepted and installed a read-only listener at `0xB9E30` in both mapped images. The call reached the module. The function body itself was replaced by a return in this test, so the listing from disk and the registration are static findings. A live single-player test on Ubisoft 34203 (2026-12-30) then confirmed the order: the module's mod was handled last, its file was written before the listing and the game displayed the merged construction menu. A multiplayer test on two Ubisoft 34203 computers with identical mods followed on the same day: the merged files were byte-identical, the lobby showed no mod mismatch, both logs held the same three `Final checksum` values, and two new games of a few minutes ran without a desync entry. Steam, differing mods and longer games were not run. Whether Vanilla's data checksum reads such files is not established, see [multiplayer mod match](multiplayer-mod-match-20261225.md).

The consumer is a local, unpublished draft (`ModDrafts/UiMerge` in the workspace).
