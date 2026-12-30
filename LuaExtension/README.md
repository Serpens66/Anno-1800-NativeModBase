# LuaExtension

Macht in Lua verfügbar, was bisher nur das Python des Spiels konnte, und ergänzt eigene Funktionen. Mods schreiben weiter reines Lua.

**Stand 30.12.2026:** Bis Version 13 im Einzelspieler und im Mehrspieler mit zwei Rechnern getestet (Ubisoft-Version, getrennte Teams und Koop), ohne Desync. Version 14 bis 17 ebenso. Was offen blieb, steht im [Teststand](docs/functions.md#teststand). Steam lief noch nie.

**Für Modder:** [Eigene Funktionen](docs/functions.md), [Objektliste](docs/object-list.md) und [was vom Python des Spiels kommt](docs/python-functions.md), jeweils mit Beispielen und Teststand.

**Geplant:** [Arbeitsplan](docs/plan.md) und [Vorschläge für neue Funktionen](docs/roadmap.md). Grundlage sind die [Grenzen von Lua](docs/lua-limits.md).

## Aufbau

| Datei | Aufgabe |
| --- | --- |
| `lua/serp_luaext.lua` | Bibliothek für Mods, legt `g_LuaExt_Serp` an. Enthält auch den Python-Teil. |
| `src/luaext.c` | `serp_luaext.dll`: reicht Anfragen an das bereits laufende Python 3.5 des Spiels weiter, meldet Ereignisse, liest Objekte, Texte, Assets, Quests, Inseln und Handelsrouten, zeigt Meldungen, ändert Handelsrouten, erzeugt Schiffe und Gebäude, öffnet Fenster und wechselt Session und Teilnehmer |
| `mod/` | `modinfo.json`, Anleitung, Changelog und XML des Mods: der Fenstertyp und die Platzhalter für seine Texte (GUIDs 1500009980 bis 1500009984) und die Charakter-Meldung mit ihren Texten (GUIDs 1500009960 bis 1500009968) |
| `example/` | Kleiner Beispiel-Mod als Vorlage (GUIDs 1500009971 bis 1500009977 und 1500009985 bis 1500009987). `pack.cmd` legt ihn daneben als `Serp_LuaExtensionExample` ab, `test/example.lua` prüft sein Skript offline |
| `collide.cmd` | Prüft die DLL offline gegen den vollständigen Hook-Plan von NativeModBase, für Ubisoft und Steam, auf Wunsch zusammen mit weiteren Mod-DLLs. [Beschreibung](../NativeModBase/docs/collisions.md) |
| `test/`, `build.cmd` | Baut die DLL und testet offline mit Lua 5.3, der echten `python35.dll` des Spiels und nachgebauten Spielobjekten |

Die DLL kennt die beiden aktuellen Spielversionen (Ubisoft 34203, Steam 34201) und tut in jedem anderen Programm nichts.

## Installierbarer Mod

Einmal `local.example.cmd` als `local.cmd` kopieren und die eigenen Pfade eintragen. `build.cmd`, danach `pack.cmd` erzeugt `Documentation\out\luaext\release\Serp_LuaExtension`. Diesen Ordner in den Mods-Ordner kopieren. Er enthält auch die [Anleitung](mod/README.md) für Spieler und Modder.

- Die DLL liegt dort als `NativeModBase\modules\serp_luaext.asi` und wird nur von NativeModBase geladen, nach der Rückfrage beim Spieler. Ohne NativeModBase geht nichts.
- Das Skript liegt dort als `data\scripts_serp\luaext.lua`.
- Beide müssen dieselbe Versionsnummer haben. Beim Erhöhen ändern: `ext.version` im Skript, `VERSION` und die Versionsangabe in `NativeModDescribe` in `luaext.c`, `modinfo.json` und `changelog.txt`.
- Nur für Tests: `g_LuaExt_Serp_Dir` nennt vor dem Laden einen weiteren Ordner mit `serp_luaext.dll` (mit `\` am Ende).

## Was gehört wohin

Für jede Sache gibt es genau einen Weg:

| Was | Aufruf |
| --- | --- |
| Kann das Lua des Spiels schon | wie bisher: `session`, `ts`, `logger`, `event` ... |
| Kann nur das Python des Spiels | `ext.python.*`, Namen exakt wie in Python |
| Von uns neu gebaut | direkt in `ext`, siehe [Eigene Funktionen](docs/functions.md) |

Ob es klappt, sagt `ext.available()`: `true` und ob die Objekt-Ereignisse gehen, sonst `nil` und der Grund.

## Python-Funktionen

    local ext = g_LuaExt_Serp
    local ms = ext.python.call("utils.getPauseTime")
    ext.python.set("game.soundEmitterPositionOffset", 1.5)

- `call(pfad, ...)` ruft auf, `get(pfad)` liest, `set(pfad, wert)` schreibt.
- `ref(pfad)` übergibt einen Python-Wert als Argument, zum Beispiel `ref("Anno6.LogLevel.Error")`.
- `run(code)` ist nur für mehrere Python-Schritte am Stück gedacht und liefert die Python-Variable `result`.
- Bei Fehlern kommt `nil` und ein Text zurück.
- Python-Objekte kommen als Platzhalter mit `:get(name)`, `:set(name, wert)` und `:call(name, ...)` zurück.

Welche Namen es gibt und was sie tun, steht in der [Liste](docs/python-functions.md#funktionen-und-werte).

Technisch erreicht `python.call` auch Dinge, die Lua schon kann. Dann bitte den [Lua-Weg](docs/python-functions.md#nicht-nötig-geht-schon-mit-lua) nehmen.

## Ereignisse

Wie beim Spiel selbst, aber über `ext.event`:

    table.insert(ext.event.OnObjectBuilt, function(e)
        print(e.OID, e.GUID)
    end)

Alle Namen und übergebenen Werte stehen bei den [Python-Ereignissen](docs/python-functions.md#ereignisse) und den [eigenen Ereignissen](docs/functions.md#ereignisse). Ein Teil braucht NativeModBase, `ext.hasEvent(name)` prüft das. Direkter Zugriff ohne NativeModBase löst einen Lua-Fehler aus.

Die fünf eigenen Lua-Ereignisse des Spiels, etwa OnSessionEnter, bleiben unter `event`. `ext.event` weist sie mit einem Hinweis ab.

Wichtig bei der Nutzung:

- Die Callbacks laufen im nächsten Spieltick, nicht im Moment des Ereignisses. Bei OnObjectDestroyed ist das Objekt dann schon weg.
- Es kommen die Objekte aller Teilnehmer an, nicht nur die eigenen.
- Bis zu 4096 Ereignisse warten je Weg. Weitere gehen verloren und werden über `ext.on_error` gemeldet.
- Die Reihenfolge zwischen Ereignissen mit und ohne NativeModBase ist nicht garantiert.
- Fehler in Callbacks landen in `ext.on_error(ort, text)`.
- Die über NativeModBase abonnierten Ereignisse erreichen keine reinen Python-Handler mehr. Deren Weg ist im Spiel sehr wahrscheinlich ohnehin defekt.

## Noch offen

- Mehrspieler: Änderungen über `ext.python` werden nicht von selbst synchronisiert. Dafür gibt es [`ext.mp`](docs/functions.md#mehrspieler-extmp).
- Steam: Die nötigen Stellen im Code wurden verglichen, gelaufen ist es dort noch nicht.
- Auf welchem Thread die Ereignisse entstehen und ob Lua dabei je auf Python warten muss. Im Test fiel nichts auf.
- Zusammenspiel mit weiteren nativen Mods im Spiel. Offline überschneidet sich am 30.12.2026 keine der 36 Stellen mit NativeModBase, NativeFixes, NativeEnumExtensions oder NativeUiExtensions (`collide.cmd`).

Technische Belege: `Native/Documentation/reverse-engineering/lua-python-gaps.md` und `lua-loadlib.md`.
