# Offline conflict check for native modules

[Test](../tests/collisions.cpp) · [Shared hooks](shared-hooks.md) · [Guide](native-mod-guide.md)

Checks whether any set of native modules can be active together with every feature of the host. It never starts the game and changes nothing in it.

```text
set UBISOFT_EXE=C:\Path\to\Anno 1800\Bin\Win64\Anno1800.exe
collide.cmd MyMod.dll OtherMod.asi
```

Run [collide.cmd](../collide.cmd) from this folder in a Visual Studio x64 command prompt. Set STEAM_EXE as well, or instead, for the Steam build. Both must be [supported builds](../profiles.h). Modules are optional and load from their own folder, so their settings files apply.

| Option | Meaning |
| --- | --- |
| `--places N` | Fail unless the modules request N hooks of their own in total. Finds a hook that is no longer requested. |
| `--probe RVA` | Report whether a hook at this hexadecimal RVA is `free` or `taken`. May be repeated. |

A probe tests one void function with one pointer. `taken` at the same place as a module's hook can therefore only mean a different signature.

## How it works

The test compiles the real [host.cpp](../host.cpp). It answers the host's questions about the running program with a mapped image of the game that is never executed. The host then registers the modules and plans all hooks. The run ends at MH_Initialize, before anything is written. The test itself registers as the last module and requests every capability the others left out, so all optional host hooks take part.

There is no list of host features to maintain. A new reservation, capability or category in host.cpp is part of the next run. The test fails if:

- a group is rejected, a module does not load, or two modules overlap
- the host stops before its plan is complete
- a capability is unavailable, except the two save capabilities that the host does not implement yet
- a host hook has no reservation. A module at that place would stop the whole host instead of losing its own group.
- the built-in control, a request for one of the host's own hooks, is not rejected

A renamed plan variable or a changed start sequence breaks the build or the run instead of hiding a gap.

The host knows no particular module. The normal test suite runs `collisions_ubisoft` and `collisions_steam` without any.

## Limits

- Only modules that use NativeModBase are covered, not independent ASI files.
- It checks places, bytes, signatures and registration. It does not install hooks and does not show that callbacks work together in the game.
- Bytes that the host edits directly are covered through their reservations. An edit without any reservation would go unnoticed.
