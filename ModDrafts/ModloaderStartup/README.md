# ModloaderStartup

Why Anno 1800 sometimes reaches the menu without loading any mods, and the test tools for the fix.

- Cause and evidence: [modloader-startup.md](../../Documentation/reverse-engineering/modloader-startup.md#lost-first-pass)
- Fix: option `FirstModPass` in [NativeFixes](../../NativeFixes/README.md), host part in [NativeModBase](../../NativeModBase/README.md#first-mod-pass-in-0150)

## Test tools in `tools/`

All of them start the game only on the hidden test desktop through the AnnoLos watcher. Paths come from [local.json](../README.md#local-paths), results go to `out/`. A hidden Ubisoft Connect must be running first.

| File | Purpose |
| --- | --- |
| `probe.py SECONDS` | Reads the mod manager of the running game. Changes nothing. |
| `force.py SECONDS MS` | Provokes the failure: holds the mod.io worker thread for 200 ms, then the main thread for MS once the account check is sent. |
| `run.ps1 -n COUNT [-force 700] [-go]` | Starts the game COUNT times, samples it and ends it. Stops at the first failure without `-go`. |
| `inst.ps1 on\|off [0\|1]` | Installs or removes the test build in `Bin\Win64`. The number sets `FirstModPass`. |
| `menu.ps1` | One provoked start that runs on into the menu. |
| `show.py FILE` | Prints the state sequence of the recorded starts. |
| `*.jsonl` | Recorded starts. |

`inst.ps1` expects the build in `out/build`. Build it from `Native` with CMake, targets `NativeModBase` and `NativeFixes`.
