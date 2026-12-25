# ASI mods for Anno 1800

[Deutsch](README_DE.md) · [Download Ultimate ASI Loader for Windows x64](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip) · [Official releases](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases)

## Install once

1. Close the game. Open the folder containing `Anno1800.exe`. All paths below start there.
2. **Check for an existing `version.dll` before extracting anything.** If your ASI loader already works, keep it and follow its instructions. If another tool owns the file or you cannot identify it, leave it in place and check that tool's ASI support first. Two files cannot share this path.
3. For a fresh installation, extract `version.dll` from the [official Win64 ZIP](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip) directly beside `Anno1800.exe`. The file already has the right name.
4. Create `scripts` beside `Anno1800.exe` if needed. The [default settings](https://github.com/ThirteenAG/Ultimate-ASI-Loader#usage) load ASI plugins from this folder. No additional INI is required.

## Add a mod

With the game closed, put standalone ASI files in `scripts/`, for example `scripts/MyMod.asi`. If the archive already contains `scripts/`, extract it beside `Anno1800.exe` so you do not create `scripts/scripts/`. Keep any accompanying files in the locations specified by the author. Start the game.

**One folder per mod.** With the default `LoadRecursively=1`, the [loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/blob/v10.1.4/source/loader/plugins/plugins.cpp#L109-L144) searches `scripts/` and its immediate subfolders. Both `scripts/MyMod.asi` and `scripts/MyMod/MyMod.asi` work. Choose one location. Deeper paths such as `scripts/MyMod/bin/MyMod.asi` are outside this search. If a mod is missing, check existing `global.ini` or `version.ini` settings.

Keep the mod's INI and assets beside its ASI if the mod looks for them there. Authors should resolve these paths relative to their own ASI file. The loader changes the working directory temporarily during loading, so later calls cannot rely on it.

Only mods that require [NativeModBase](../NativeModBase/README.md) need the host in `scripts/NativeModBase.asi`. Its modules go in `NativeModBase/modules/`. Exception: ordinary mods from the mod browser can [bring their own module](../NativeModBase/docs/mod-modules.md). They only need the loader and NativeModBase 0.14.0 or newer. This example shows a standalone mod alongside the optional host and NativeFixes. For MyMod alone, use the MyMod folder and omit both NativeModBase entries.

```text
Anno1800.exe
version.dll
scripts/
    MyMod/
        MyMod.asi
        MyMod.ini
    NativeModBase.asi
NativeModBase/
    modules/
        NativeFixes.dll
        NativeFixes.ini
```

## Updates and removal

- Keep a working loader when adding another mod. The download tracks the latest x64 build. Check the release notes if a mod requires an update. The [Anno 1800 18.4 startup test](../Documentation/reverse-engineering/README.md#live-prototype-test-on-184) loaded a prototype with v10.1.2. It does not verify later releases.
- Close the game before removing a mod. Remove only its own files. Keep NativeModBase while any module needs it. Remove the `version.dll` you installed only after the last mod using it is gone. Leave shared folders and other tools' files intact.

## For mod authors

Ship your own files with their paths relative to `Anno1800.exe`. Leave the loader and shared configuration out of the archive. For a standalone ASI mod, adapt this Markdown and replace `MyMod.asi` with your filename.

```markdown
Requires [Ultimate ASI Loader for Windows x64](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip).
Close Anno 1800. If no ASI loader is installed and version.dll is absent, extract version.dll beside Anno1800.exe once.
Keep any existing version.dll and check its source before proceeding.
Extract the mod archive beside Anno1800.exe so that scripts/MyMod/MyMod.asi and its accompanying files stay together.
```
