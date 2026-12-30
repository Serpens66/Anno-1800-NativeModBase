# ModDrafts

Prototypes, test mods and the scripts that tested them, one folder per task. Nothing here is a finished release.

| Folder | Content |
| --- | --- |
| `<task>/src`, `mod`, `native`, ... | source code and test mods |
| `<task>/tools` | scripts for builds, checks and game tests, `tools/cmd` holds Lua test steps |
| `<task>/out` | results, saves, logs, pictures and builds. Ignored by Git, so links into `out` only work on the author's computer |
| `_shared` | game test scripts used by several tasks |

## Local paths

Copy `local.example.json` to `local.json` (ignored by Git) and fill in what you need:

| Key | Meaning |
| --- | --- |
| `game`, `python` | game folder and Python. Empty: `gamePath` and `tools.python` of [Documentation/local.json](../Documentation/setup.md) |
| `launcher` | folder of Ubisoft Connect. Empty: two levels above the game |
| `documents` | the `Anno 1800` folder with mods and saves. Empty: the one in your Documents folder |
| `account` | folder name below `accounts`, only for tests that work with profiles |
| `client.*` | second computer for multiplayer tests as network paths: `documents`, `game`, `account` and the `channel` folder of the [AnnoLos watcher](AnnoLos/README.md#standard-watcher-controls) |
| `private` | more words that `check_private.py` must report, for example profile names |

## Shared scripts

Start them from the `out` folder of a task, pictures and backups land there.

| Script | Purpose |
| --- | --- |
| `lab.ps1 setup` / `restore` | moves your mods aside, installs `mod` of the task plus `out/*.asi` and `out/bin`, later restores and compares everything. Refuses to run beside another test |
| `lab.ps1 run <name>` | runs `tools/cmd/<name>.lua` in the running game |
| `mp.ps1` | the same for the second computer, `run` compares both |
| `uc.ps1`, `s.ps1` | Connect and the game on a hidden desktop: start, clicks, keys, pictures |
| `c.ps1`, `cw.ps1`, `ec.ps1` | second computer through the watcher, window profile, exit code |
| `go.sh`, `del.sh` | Bash helpers for both sides, deleting own test profiles |
| `check_private.py` | run it before a commit: reports user folders, computer names, mail addresses and everything from `local.json` |

The scripts were merged from several variants on 30 December 2026. Setup, run and restore were checked with dummy folders only, not yet in the game.
