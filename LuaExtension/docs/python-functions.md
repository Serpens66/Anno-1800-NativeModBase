# Was Lua mit dieser Erweiterung neu kann

Liste für Modder: alles, was bisher nur das Python des Spiels konnte und jetzt aus Lua erreichbar ist. Bedienung, Installation und Grenzen stehen in der [README](../README.md).

Geprüft am 25.12.2026 im Einzelspieler (Ubisoft-Version 18.4). Mehrspieler und Steam sind ungetestet.

- **läuft**: im Spiel ausgelöst, Ergebnis gesehen
- **ohne Fehler**: Aufruf im Spiel angenommen, eine Wirkung war nicht zu sehen
- **ungetestet**: vorhanden, aber nicht ausprobiert

Der größte Gewinn sind die Ereignisse. Die Funktionen stammen fast alle aus Ubisofts automatischen Tests und nützen Mods selten.

## Ereignisse

    table.insert(g_LuaExt_Serp.event.OnObjectBuilt, function(e)
        print(e.OID, e.GUID)
    end)

### Über NativeModBase

| Ereignis | Der Callback bekommt | Stand |
| --- | --- | --- |
| OnObjectBuilt | Tabelle: OID, GUID, Flag | läuft, auch für Gebäude anderer Teilnehmer |
| OnObjectDestroyed | Tabelle: OID, GUID, Owner, OtherOwner, Reason, Value1C, x, y, z | läuft. Owner ist der Besitzer, OtherOwner war ohne Angreifer 65535. |
| OnObjectGUIDChanged | Tabelle: OID, OldGUID, NewGUID | läuft, etwa beim Aufstieg eines Wohnhauses |
| OnObjectSelected | Tabelle: OID, Flag | läuft, auch bei Auswahl per Skript |
| OnChangeSelection | Liste aller gewählten OIDs, leer beim Abwählen | läuft |
| OnGUIDUnlocked | Tabelle: GUID, Selector | läuft. Kommt oft in Schüben, Selector war 65535. |
| OnQuestObjectCollected | Tabelle: OID, GUID, ListValue, Value14 | ungetestet |

Die Bedeutung von Flag, Reason, Value1C, Value14 und ListValue ist nicht geklärt.

### Direkt vom Python des Spiels

| Ereignis | Der Callback bekommt | Stand |
| --- | --- | --- |
| OnSessionLeave | GUID der Session, zum Beispiel 180023 | läuft |
| OnDataUnload, OnDataReload | Text, war leer | läuft, beim Laden eines Spielstands |
| OnAssetWatcherDone | Zahl, war 0 | läuft, beim Laden eines Spielstands |
| OnQuestStarted | Zahl, **nicht** die GUID der Quest (Quest 152484 lieferte 5). Mit GUID geht es über [`OnQuestStateChanged`](functions.md#ereignisse) | läuft |
| OnQuestResolved | Zahl | ungetestet, das Zurücksetzen einer Quest löst es nicht aus |
| OnSessionUnloaded | Zahl | nicht gekommen, auch nicht beim Laden eines Spielstands |
| OnAssetCreated, OnAssetRemoved | Zahl | nicht gekommen |
| OnRenderTimer, OnGUITimer, OnGameTimer | unbekannt | in mehreren Minuten Spiel nie gekommen, nicht darauf bauen |

Die Anmeldungen überstehen das Laden eines Spielstands. Für bereits vorhandene Objekte kommt dabei kein OnObjectBuilt.

## Funktionen und Werte

    local py = g_LuaExt_Serp.python
    local ms = py.call("utils.getPauseTime")

| Aufruf | Bedeutung | Stand |
| --- | --- | --- |
| `py.call("utils.getPauseTime")` | Zahl, vermutlich bisherige Pausenzeit in Millisekunden. Stieg über Menü und Laden, nicht beim Spielen. | läuft |
| `py.get("game.soundEmitterPositionOffset")` | Kommazahl, Standard 0.0. Der Name deutet auf eine Verschiebung der Klangquellen. | läuft |
| `py.set("game.soundEmitterPositionOffset", 1.5)` | setzt diesen Wert | Wert kommt an, Klang nicht geprüft |
| `py.call("session.daytime2", 8.0)` | setzt die Tageszeit in Stunden. Lesen geht in Lua mit `session.daytime`. | läuft |
| `py.call("utils.getReplayScriptName")` | Text, Name des Testskripts | läuft, im normalen Spiel leer |
| `py.call("utils.getReplayOutputFolder")` | Text | läuft, liefert `automated_tests\results` |
| `py.call("utils.getErrorOutput")` | Text | läuft, war leer |
| `py.call("utils.getAbortReplay")` | true oder false | läuft, war false |
| `py.call("utils.addToReplayLog", "Text")` | schreibt ins Protokoll der automatischen Tests | ohne Fehler |
| `py.call("utils.fakePressedKeys", { 65 })` | Liste von Tastencodes, soll gedrückte Tasten vortäuschen | ohne Fehler |
| `py.call("utils.finishReplay", true)` | beendet einen automatischen Test | ungetestet, **nicht in Mods verwenden** |
| `py.call("utils.doSuccessChecks", 0)` | Prüfung der automatischen Tests | ungetestet, **nicht in Mods verwenden** |
| `py.call("utils.doTestEnvironmentCheck")` | Prüfung der automatischen Tests | ungetestet, **nicht in Mods verwenden** |

Nur als Argument für Python-Funktionen sinnvoll: `py.ref("Anno6.LogLevel.Error")` (auch None, Warning, Debug1, Debug2) und die Typen Vector2, Vector3 und Point aus dem Python-Modul `rdmath`.

Mit `py.run(code)` steht außerdem Python 3.5.2 selbst bereit. Module wie `math` und `json` ließen sich laden.

## Nicht nötig: geht schon mit Lua

| In Python | In Lua |
| --- | --- |
| `debug.changeOwnerOfSelected`, `debug.showVariableOptions` | `condition.changeOwnerOfSelected`, `condition.showVariableOptions`. Über Python wechselte ein ausgewähltes Schiff den Besitzer. Der Lua-Weg ist vorhanden, aber noch nicht ausprobiert. |
| `game.registerTrigger` | `ts.Conditions.RegisterTriggerForCurrentParticipant` |
| Objektmethoden wie `kill`, `changeGUID`, `moveTo`, `addUpgrade` | `session.getObjectByID(oid):kill()` und so weiter |
| `scenes` (Fenster der Oberfläche) | `ui.Scenes` |
| `onlineManager`, `net.sendblob` | `net`, `net.sendBlob` |
| `logger`-Filter | `logger` |
| `console.print` | `print` |

## Geht auch mit Python nicht

- `TextSources.GetDebugVariable` und `SetDebugVariable`: Das Modul lässt sich im Spiel nicht laden.
- `net.getFirstPartyFriends`: Der Aufruf schlägt fehl und lieferte ohnehin nichts zurück.
