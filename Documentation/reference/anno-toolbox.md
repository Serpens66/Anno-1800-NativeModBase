# Anno Toolbox for native Anno 1800 research

[SunnyM00n/anno-toolbox](https://github.com/SunnyM00n/anno-toolbox) is a Python suite of file readers, editors and format notes for several Anno games. For native work its value is on the data side: it shows what the game's files contain, so that a native reader, field or saved value can be compared with real input. It contains no Anno 1800 engine addresses, function names or structure layouts. For those start with [Anno Asset Browser](anno-asset-browser.md) and our own audits.

Reviewed on 2026-12-29 at v0.7.0, commit `333d8dd`. Ordinary modding use (apps, projects, building mods) is covered by the separate [modding tools guide](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-/blob/main/Documentation/modding-tools/README.md), whose review predates this version.

## When to use it

| Question during native research | Use | Limits |
| --- | --- | --- |
| Which tags, attributes and widths does the game store in a save? Did a value survive saving? | `annotoolbox.saveedit.container` with `annotoolbox.formats.filedb`, see [reading a save](#read-a-save) | Work on a copy. Upstream had no 1800 save sample. Read only, see [write limits](#checked-on-anno-1800) |
| How is a FileDB document built (IDs, name tables, three layouts)? | [FileDB notes](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/filedb.md), `formats/filedb.py` | 1800 files use all three layouts. Detect the version per file |
| What is in an island, map template or terrain file? | [FileDB notes, section Anno 1800 island files](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/filedb.md#anno-1800-island-files), [map files](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/map-and-world-files.md) | Describes files, not the loader or its fallbacks |
| Get one original file out of an archive | `rda list`, `rda extract`, [RDA format](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/rda-format.md) | Later archives override earlier ones. Check which one applies |
| What do UI scenes, widgets and bindings contain that native UI code reads? | [Phoenix format](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/phoenix-scene-format.md), [1800 schema](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/formats/phoenix-schema-1800.json), `formats/phoenixread.py` | The page is written mainly for Anno 117. Use the 1800 schema |
| Which assets, blocks and templates take part in a system such as irrigation, influence or tourism? | `patterns 1800 show`, [asset patterns](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/reference/asset-patterns.md#anno-1800), JSON under `src/annotoolbox/gamedata/data/patterns/1800` | Derived from asset data. Useful for listing audit candidates, not proof of native behavior |
| Which files or assets name a resource? | `unreferenced anno1800 --who <game path>`, [references](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/guides/references.md) | The first run builds a large graph and takes minutes. No hit does not mean unused, since the EXE can build names at runtime |
| How can a native helper guard its build, reads and callbacks? | Source of the [link helper](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/native/livelink/README.md) | Design example for Anno 117. See the next section |

## What does not apply to Anno 1800

- **Link helper (`native/livelink`)**: engine access exists for one Anno 117 build only. The 1800 variant has an empty target table and answers only the handshake and `ping`. Its `build1800.h` guard (file size 430828056, timestamp `673210E1`, image size `1A057000`) matches the local Ubisoft executable. The layout values included there are Anno 117's.
- The helper is a `version.dll` in the executable folder, the same file name as our [ASI loader](https://github.com/Serpens66/Anno-1800-NativeModBase/blob/main/ASILoader/README.md). Both cannot be installed there together. It also stays outside NativeModBase's hook ownership. Do not install it for 1800 tests.
- `docs/formats/enums-117.*`, `lua-api.*`, `save-format.md`, `save-emperor.md` and `docs/reference/system-patterns.md` describe Anno 117. Never transfer enum values, fields or script functions to 1800 without separate evidence.

## Unverified leads for Anno 1800

The [live link page](https://github.com/SunnyM00n/anno-toolbox/blob/v0.7.0/docs/guides/live-link.md), sections 10.4 and 16, reports these from file analysis. Upstream did not try them in a game and we have not audited them:

- a game command that starts `launch.bat -startGUID <guid>` from a folder under `Tools/` for the selected object
- reload handlers for changed models and model configs
- a data reload that replaces the asset database, without the session checks Anno 117 has. Treat it as unsafe in a running session
- `TextSources.TextSourceRoots.UIBindings.ReloadUI()` with an unknown effect

Complete the [feature audit](../foundations/vanilla-research.md) before building on any of them.

## Run it

Use your own clone and Python 3.12 or newer. The command-line readers used here need no installed packages. From the clone in PowerShell:

    $env:PYTHONPATH = 'src'
    python -B -m annotoolbox --help
    python -B -m annotoolbox rda list '<game>/maindata/data5.rda' '*campaign_prologue*'
    python -B -m annotoolbox rda extract '<game>/maindata/data5.rda' '<output folder>' '*campaign_prologue*'
    python -B -m annotoolbox patterns 1800 show
    python -B -m annotoolbox patterns 1800 check --system irrigation --src '<game>'

In the author's workspace the clone is `../Tools/anno-toolbox` next to the mod workspace, recorded as `sources.annoToolbox` in ignored `local.json`. There use `.\.venv\Scripts\python.exe -B .\source-launcher.py` in place of `python -B -m annotoolbox`. `source-cli.bat` does the same but waits for a key after an error, so avoid it in unattended runs. Put extracted files under ignored `out/` or the task's `ModDrafts` folder.

### Read a save

Run with the clone's `src` on the Python path and a copy of the save:

    from pathlib import Path
    from annotoolbox.saveedit.container import open_file
    from annotoolbox.formats import filedb

    save = open_file(Path('copy.a7s'))
    print([part.m_name for part in save.parts])
    document = save.part('meta.a7s').m_doc
    print(filedb.version(document))
    print('\n'.join(filedb.dump(filedb.read(document), limit=6)))

`data.a7s` is large (28 MB unpacked in the smallest local save). Session data sits in it as nested FileDB documents in `BinaryData` attributes, which need their own `filedb.read`.

## Checked on Anno 1800

Local checks on 2026-12-29 with the Ubisoft installation, reading only:

- One save opened with `meta.a7s`, `header.a7s`, `gamesetup.a7s` and `data.a7s`, all FileDB version 3. Reading and rewriting reproduced the first three byte for byte. **`data.a7s` was not reproduced byte for byte.** The cause was not investigated. Do not use this writer for saves or as proof of a lossless round trip.
- An extracted `.a7tinfo` (FileDB version 1) was reproduced byte for byte. Pass the original IDs with `*filedb.name_ids(document)` and `version=` to `filedb.write`, otherwise the output differs.
- All six UI files in `data20.rda` decoded with the 1800 schema. This is a small sample.
- `patterns 1800 check --system irrigation` matched the installation. Other systems were not compared.

Not checked: the reference graph, generated mods, the Steam build and anything in a running game. Treat upstream statements as leads and verify them for the exact build.

## Update and API changes

The local `update.bat /nopause` in the clone updates the source. Upstream rewrote its published history before v0.7.0, so older commit IDs can disappear from GitHub. Cite a release tag together with the commit.

The Python modules are internal and change between versions. Between v0.2.0 and v0.7.0 the save container's `Part.name` and `Part.doc` became `CPart.m_name` and `CPart.m_doc`, and `filedb.Tag` became `filedb.STag`. Older local scripts need adjusting or the previous source. The local clone keeps that state as branch `backup/upstream-d8f61ae37a11`.
