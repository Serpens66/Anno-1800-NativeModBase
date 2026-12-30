# Loading a native library from game Lua

Evidence status: **static call path plus one live single-player run**, 2026-12-25, Ubisoft `Anno1800.exe`, SHA-256 `b02b7b98761d6138093010b0e01c327c14f904822a4391d2c32a10e27e709535`. All addresses are RVAs in that image. Steam behavior was not executed and its addresses were not traced. Both executables lack Lua's "dynamic libraries not enabled" message.

## Static path

| Item | Evidence |
| --- | --- |
| Registration | The `loadlib` luaL_Reg entry at `0x54A7770` points to `0x408CC70`. |
| Loading | `0x408CC70` calls `0x408CAA0`, which uses `LoadLibraryExA(path, 0, 0)` through import cell `0x4EC6338` and `GetProcAddress` through `0x4EC6798`. |
| Result | The export is pushed as a light C function, tag `0x16`. The library handle is cached in the VM registry. |
| State layout | `top` at `+0x10`, `ci` at `+0x20`. Values are 16 bytes, with the payload at `+0` and the tag at `+8`. The push helper `0x4087290` and the integer push in `0x40F030` confirm `top += 0x10` and integer tag `0x13`. |

The game exports no Lua API. A library must therefore use the layout above or call separately audited internal functions, in both cases only after checking the exact executable. The path goes through the ANSI loader, so non-ASCII paths need separate testing.

## Live result

`ActionExecuteScript` in an auto-registered Trigger ran a Lua file from a mod in a new disposable free game. No native loader or host was installed. The probe (local unpublished draft in `ModDrafts/LuaBridge`) returned integers only and installed no hook.

- A missing file returned nil, the Windows message and `open`. A missing export returned nil, the message and `init`.
- Loading succeeded and a repeated load returned an equal function.
- Integer arguments and results, 64-bit wraparound, rejected argument types and counts, 100,000 consecutive calls and a call inside a coroutine all behaved as in standalone Lua 5.3.5.
- A second call from `system.start`, after two yields, ran once the world was entered. Module state had persisted.
- Both calls ran on the same thread, which also wrote the game's UI startup and `CSessionLoaderJob::StartLoading` log entries. The Trigger action ran during loading, before "Set sail" was pressed.
- A module that NativeModBase 0.17.0 had loaded from an ordinary mod was found by its bare file name, `package.loadlib("module.asi", ...)`. Before the required restart the same call returned nil and the Windows message (Ubisoft 34203, single player, 2026-12-30). A Lua part therefore needs no path of its own and does not load a module the player has refused.

## Limits

Not tested: save reload or a second game in the same process, VM recreation, library unload, strings, tables, callbacks, raising Lua errors from native code, other script entry points, multiplayer and Steam. The thread observation covers these two calls only. It does not make arbitrary game functions safe to call or give local changes multiplayer synchronization. Any script the game executes can load a library through this function, so it is no security boundary.

See [binding architecture](script-binding-extension.md) for registration layers and [script entry routing](script-entry-routing.md) for file dispatch.
