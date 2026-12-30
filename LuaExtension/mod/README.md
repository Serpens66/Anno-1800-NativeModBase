# Lua Extension (Serp)

More functions for the Lua scripts of Anno 1800 mods. The mod does nothing on its own. [Deutsch](#deutsch)

## Install

1. Install an ASI loader and NativeModBase 0.17.0 or newer once by hand: https://github.com/Serpens66/Anno-1800-NativeModBase
2. Copy this folder `Serp_LuaExtension` into `Documents\Anno 1800\mods`.
3. Start the game and restart it when it asks for it. At that start NativeModBase asks whether it may load `serp_luaext.asi`. Answer "Yes".

In multiplayer all computers need the same version. After an update NativeModBase asks again.

Supported are the current Ubisoft (34203) and Steam (34201) programs. On Steam it has never been run. In any other version it does nothing. Back up your saves, some functions change the game.

## Use it in your mod

Add `Serp_LuaExtension` to `ModDependencies` in your modinfo.json. Start your script with:

    if g_LuaExt_Serp == nil then console.startScript("data/scripts_serp/luaext.lua") end
    local ext = g_LuaExt_Serp

    local ok, why = ext.available()      -- true, or nil and the reason, for example a missing NativeModBase
    if not ok then return end

    table.insert(ext.event.OnObjectBuilt, function(e) print(e.OID, e.GUID) end)

A small mod to start from is `Serp_LuaExtensionExample`: keys, a window, creating a ship, a notification, a message to all computers, savegame data, an event, and the beginning and end of a game.

- In multiplayer run these lines on all computers, `ActionExecuteScript` does. Otherwise a computer misses the messages of `ext.mp`.
- Register events only once per start of the program, otherwise they run several times. Lua variables survive loading another save.
- Set up what belongs to one game in `ext.game`. This may run on every start of your script:

      ext.game.onStart("My_ModID", function(e) data = ext.save.get("My_ModID") or {} end)   -- once per game, may wait
      ext.game.onEnd("My_ModID", function() data = {} end)                                    -- the game is left

- Functions return `nil` and a text if something does not work. Late errors go to `ext.on_error(where, message)`, replace it with your own log.

All functions with examples and what has been tested, in German: [own functions](docs/functions.md), [object list](docs/object-list.md), [functions and events of the game's Python](docs/python-functions.md).

## Deutsch

Mehr Funktionen für Lua-Skripte von Anno-1800-Mods. Allein bewirkt der Mod nichts.

**Installieren**

1. Einmalig von Hand einen ASI Loader und NativeModBase 0.17.0 oder neuer installieren: https://github.com/Serpens66/Anno-1800-NativeModBase
2. Diesen Ordner `Serp_LuaExtension` nach `Dokumente\Anno 1800\mods` kopieren.
3. Das Spiel starten und neu starten, wenn es dazu auffordert. Bei diesem Start fragt NativeModBase, ob es `serp_luaext.asi` laden darf. Mit „Ja“ antworten.

Im Mehrspieler brauchen alle Rechner dieselbe Version. Nach einem Update fragt NativeModBase erneut.

Unterstützt werden die aktuellen Programme von Ubisoft (34203) und Steam (34201). Unter Steam lief es noch nie. In jeder anderen Version tut der Mod nichts. Spielstände vorher sichern, einige Funktionen ändern das Spiel.

**In eigenen Mods nutzen:** `Serp_LuaExtension` bei `ModDependencies` in der modinfo.json eintragen und die Zeilen von [oben](#use-it-in-your-mod) an den Anfang des Skripts setzen. Im Mehrspieler müssen sie auf allen Rechnern laufen, `ActionExecuteScript` macht das. Ereignisse nur einmal je Programmstart anmelden, denn Lua-Variablen überleben das Laden eines anderen Spielstands. Was zu einem Spiel gehört, in [`ext.game`](docs/functions.md#beginn-und-ende-eines-spiels-extgame) einrichten. Mehr dazu unter [Einbinden](docs/functions.md#einbinden) und [Welcher Rechner ruft auf](docs/functions.md#welcher-rechner-ruft-auf).

**Vorlage:** Der kleine Mod `Serp_LuaExtensionExample` zeigt Tasten, ein Fenster, das Erzeugen eines Schiffs, eine Meldung, eine Nachricht an alle Rechner, Daten im Spielstand, ein Ereignis sowie Beginn und Ende eines Spiels.

**Alle Funktionen:** [Eigene Funktionen](docs/functions.md), [Objektliste](docs/object-list.md), [Python-Funktionen und -Ereignisse](docs/python-functions.md)

## Python functions / Python-Funktionen

    local ms = ext.python.call("utils.getPauseTime")
    ext.python.set("game.soundEmitterPositionOffset", 1.5)

`call(path, ...)`, `get(path)`, `set(path, value)`, `ref(path)` for a Python value as argument, `run(code)` for several steps, result in the Python variable `result`. Changes through `ext.python` are not synchronized in multiplayer.
