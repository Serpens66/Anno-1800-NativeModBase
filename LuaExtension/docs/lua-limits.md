# Grenzen von Lua, die wir verbessern wollen

Stand 25.12.2026. Zusammengetragen aus Serps Notizen (`Python Modding/info.txt`, `HowTo.xml`, `Mods TODO.txt`, Bug-Liste, `Lua_Probleme.md` im modding-guide) und den Kommentaren in seinen Lua-Skripten. Die Angaben sind Beobachtungen aus diesen Quellen, die Umwege wurden hier nicht neu getestet. „Unsicher“ steht dort, wo der Autor es selbst so vermerkt.

Die Spalte „Lösung“ verweist auf:

- **fertig**: gebaut, siehe [Eigene Funktionen](functions.md) und [Objektliste](object-list.md)
- **geplant**: Schritt im [Arbeitsplan](plan.md)
- **bleibt**: vorerst Sache des Mods

## Objekte und OIDs

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| `getObjectGroupByProperty` liefert nur eigene Objekte der aktiven Session | ObjectIDs durchprobieren, bis 1 Million | fertig, `ext.objects.list`, seit Version 14 auch mit `Property` |
| Vorplatzierte Objekte (EditorFlag) fehlen, ihre OID ist für Lua „zu groß“ | String-OID, `bint.lua` | fertig, siehe [OID](object-list.md#oid-in-lua) |
| Inseln fremder Sessions nur mit vorher gemerktem Kontor | Kontor-Cache | fertig, `ext.objects.list`, `ext.areas.list` |
| Objekte auf fremden oder unbesiedelten Inseln und in Gebiet 2 geteilter Inseln fehlen | keiner, teils ProfileCounter | fertig, `ext.objects.list` |
| Teilnehmer zweiter Parteien in der Neuen Welt nicht gefunden (ungeklärt) | keiner | fertig, `ext.objects.list`, dieser Fall nicht eigens geprüft |
| Geladene Sessions nicht abfragbar | SessionID 1 bis 20 nach „Neutral“ absuchen | fertig, `ext.objects.sessions` |
| OID eines gerade gespawnten Objekts unbekannt | eigene Helfer-GUID, danach suchen | fertig, `ext.objects.list` |
| Position eines Objekts nicht lesbar | keiner | fertig, `ext.objects.list` |
| Properties nur mit userdata prüfbar, einige Namen fehlen ganz | Werte ungleich 0 prüfen | fertig, `ext.objects.properties` |
| Gemerkte Objekte aus `ts` antworten für die letzte Abfrage oder liefern nach dem ersten Zugriff falsche Werte. Bei einem gemerkten `Profile` blieb auch `SetCompanyName` ab der zweiten Nutzung ohne Fehler wirkungslos (30.12.2026) | jedes Mal den ganzen Pfad schreiben | [`ext.ts`](functions.md#objekte-aus-ts-aufheben-extts) seit Version 16 |
| AssetPools nicht durchlaufbar | GUIDs in ein Helfer-Asset eintragen | fertig, `ext.assets.poolContent`, seit Version 14 auch QuestPools, Textpools und Questlines |
| `changeGUID` wirkt verzögert und braucht dieselbe Session | bis zu 100 Ticks warten | bleibt, Ende meldet OnObjectGUIDChanged |

## Textausdrücke und Werte

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| `setDebugTextSource` gibt nichts zurück | Ergebnis in CompanyName von PID 120 schreiben | fertig, `ext.text.get` |
| `nil` kann ungültiges Zeichen, falscher Typ oder fehlendes Objekt heißen | keiner | fertig, `ext.text` nennt den Grund |
| Listen wie Cargo, Sockets, Kosten, Fruchtbarkeiten nicht zugänglich | `Count` und `At(i)` einzeln | fertig, `ext.text.list` |
| Verbotene Zeichen in Namen: `" \ , [ ]` und Klammern | Hex-Umwandlung | fertig für gespeicherte und gesendete Daten |
| Werte sind im selben Aufruf nach dem Schreiben veraltet | warten und erneut prüfen | bleibt |
| ProfileCounter kennt keine Pools | Trigger und `GetCurrentConditionAmount` | teils: GUIDs mit `ext.assets.poolContent` holen und einzeln zählen |
| Buffs eines Objekts nicht abfragbar, außer Statuseffekten | selbst mitschreiben | fertig, `ext.objects.buffs`, im Spiel mit Items, Item-Sets, Festen, Statuseffekten und `addUpgrade` geprüft. Elektrizität ist kein Buff, sie steht in `ext.text.value(ext.text.object(oid) .. " Electric IsElectrified")` |

## Mehrspieler

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| Skripte laufen bei allen Menschen und jedem Koop-Rechner | Freischaltung und Trigger, Betrag teilen | fertig: `ext.mp` |
| Eigener Rechner nicht erkennbar | Statistikmenü und Sessionwechsel, 5 bis 15 s | fertig: `ext.mp.localPeer` |
| Nicht erkennbar, wer noch verbunden ist | alle in eine neue Session zwingen | fertig: `ext.mp.peers` |
| Daten an andere Rechner nur über Objektnamen, 2 bis 4 s | Nameable | fertig: `ext.mp.send` |
| Manche Befehle brauchen exakt denselben Tick auf allen Rechnern | `ActionExecuteScript` ohne Warten | fertig: `ext.mp.receiver` |
| Viele Befehle ohne `Net` wirken nur auf einem Rechner und machen Desync | auf allen gleichzeitig ausführen | für geprüfte Befehle `ext.mp.call` |
| Kein gemeinsamer Zufall | ein Rechner würfelt | fertig: `info.random` |
| `pairs` läuft je Rechner in anderer Reihenfolge | sortieren | fertig, die Listen sind sortiert |
| Freischaltungen anderer Teilnehmer nicht lesbar | Zähler | fertig, `ext.inContext` |

## Speichern, Laden, Ereignisse

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| Kein Speicher im Spielstand | Name von PID 130, Waren, Schiffsgruppen, Freischaltungen | fertig, `ext.save` |
| Lua-Variablen und Threads überleben das Laden eines anderen Spielstands | beim Verlassen zurücksetzen | fertig, `OnGameLoaded` und `ext.save` |
| Kein Ereignis „Spielstand geladen“ | `OnLeaveUIState` 60 und Freischaltung | fertig, `OnGameLoaded` |
| Lua-Variablen und Threads laufen nach dem Laden eines anderen Spielstands weiter | `OnLeaveUIState` 63 und alle Threads stoppen | [`ext.game`](functions.md#beginn-und-ende-eines-spiels-extgame) seit Version 17, Spieltest offen |
| Lua startet erst mit der ersten Session | Trigger | geht schon per Trigger, siehe [Eigene Funktionen](functions.md#ohne-neue-funktion-lösbar) |
| Fehler in `event`-Callbacks lassen das Spiel abstürzen | `pcall` | fertig in `ext.event`, Fehler gehen an `ext.on_error` |
| Kein Ereignis bei zerstörten Objekten oder GUID-Wechsel | Zähler vergleichen | fertig, [Python-Ereignisse](python-functions.md#ereignisse) |
| Kein Ereignis bei Besitzerwechsel oder Handel | abfragen | fertig, [Ereignisse](functions.md#ereignisse) |
| Kein Ereignis bei benutztem Schuss-Item | abfragen | fertig, `OnItemActionCompleted` |
| Kein Ereignis bei Quests, Diplomatie, Schaden, Items in Sockeln, Expeditionen, Vorfällen, Anteilen, Zeitung, entdeckten Inseln | abfragen | fertig |
| Kein Ereignis bei Reisen zwischen Sessions, Inselkrieg und Forschung | abfragen | fertig |

## Zeit

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| Fehler in Threads verschwinden | `start_thread` mit Log | `start_thread` der [Native-Tools](../../LuaToolsNative/shared_LuaLight_Native/README.md) |
| Ein `yield` dauert in manchen Menüs bei langsamem Tempo 10 bis 30 s | Tempo auf normal setzen | fertig, `OnFrame` |
| Threads stehen bei Pause still | Echtzeit über `os.clock` | fertig, `OnFrame` |

## Oberfläche

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| Keine eigenen Fenster aus Lua, höchstens 3 Knöpfe | Vanilla-Fenster überschreiben (`shared_PopUp`) | fertig, `ext.popup`. Drei Knöpfe bleiben die Grenze |
| Sessionwechsel schließt Fenster ohne Rückmeldung | keiner | fertig für eigene Fenster, `OnClose` mit `nil` |
| Kein freier Text auf dem Bildschirm | CompanyName | fertig, `ext.popup` und `ext.text.setLabel` |
| Knöpfe in Meldungen können nur Textausdrücke, kein Lua | Trigger | in Fenstern fertig. In Meldungen mit [`ext.notify`](functions.md#charakter-meldungen-mit-lua-knöpfen) seit Version 15, im Mehrspieler noch nicht getestet |
| `ActionExecuteScript` verrät nicht, für welchen Spieler der Trigger ausgelöst hat | ein Skript je Spieler oder Umwege über Freischaltungen | [`ext.trigger`](functions.md#spieler-des-triggers-exttrigger) seit Version 15, im Mehrspieler noch nicht getestet |

## Besitz, Handel, Quests, Sonstiges

| Grenze | Heutiger Umweg | Lösung |
| --- | --- | --- |
| Besitzerwechsel ohne Desync nur mit `BuyNet`, braucht Geld und Handelsrecht | Mittelsmann PID 158 und Ausgleich | für Schiffe fertig: `ext.objects.setOwner` |
| Andere Befehle wirken nur auf die Auswahl oder die aktive Session | alle Spieler in die Session holen | fertig: `ext.inContext` |
| Laufende Befehle eines Schiffs nicht abbrechbar | keiner | fertig, `debugStop()` |
| Quests nicht nach GUID oder Teilnehmer auffindbar | Nummern durchlaufen, Beschreibung als Kennung | fertig, `ext.quests.list` |
| Aktive Mods nicht mit ModID abfragbar | `mod-loader.log` lesen | fertig, `ext.mods` |
| Buffs auf Gebäude machen Desync, wenn nicht alle gleichzeitig | alle in eine Session holen | fertig: `ext.mp.call`, oder `ext.mp.receiver` mit `ext.inContext`. Im Mehrspieler mit Schiffen und Gebäuden geprüft |

## Widersprüche in den Quellen

Nicht aufgelöst, vor einer Nutzung testen:

- `SetCheatItemInSlot`/`SetCheatItemInSocket`: mal Desync, mal keiner. Ersetzt das Item oder nimmt den nächsten freien Platz.
- `AddAmount` zählte in einem Mod nur einmal, obwohl jeder Koop-Rechner zählen sollte.
- Fruchtbarkeiten im laufenden Spiel: „nicht möglich“ und `ToggleCheatFertility` funktioniert.
- `event.OnLeaveUIState`: in einem Skript wegen Abstürzen aufgegeben, in einem anderen weiter genutzt.

## Fehler in den eigenen Skripten

Am 25.12.2026 korrigiert und offline mit Lua 5.3.5 geladen, ein Teil auch mit nachgebauten Spielfunktionen ausgeführt. Im Spiel ungetestet.

| Datei | Korrektur |
| --- | --- |
| `check_peers.lua` | Die Erkennung der Rechner startet jetzt. Die Bedingung `not table_len(...)==1` war immer falsch. |
| `check_peers.lua` | Der Session-Zusatz in `ForPeers` wirkt jetzt (`SessionGUID` statt `SessionGuid`). |
| `check_peers.lua` | Der „erste“ Rechner wird sortiert bestimmt. Mit `pairs` konnte die Reihenfolge je Rechner abweichen. |
| `check_peers.lua` | `ipairs` ohne Tabelle in `AmIFirstActivePeer` |
| `check_peers.lua`, `peer_tricks.lua` | Der Zähler für unbenutzte Helfer wurde nie erhöht. |
| `peer_tricks.lua` | `DoWeNeedHelpSession` wurde vor seiner Definition benutzt. |
| `savetablestuff.lua` | Der abgeglichene Cache wird zurückgeschrieben. |
| `lighttools.lua` | SessionID mit 6 statt 4 Bit |
| `lighttools.lua` | `OIDToOIDtable`: `tonumber` liefert für bint `nil`. |
| `lighttools.lua` | `t_FnViaTextEmbed`: `oldname` gab es nicht. |
| `lighttools.lua` | `ChangeGUIStateIf`: `Object.GUID.Owner` |
| `objectfinder.lua` | Der Höchstwert der ObjectID wird nach 10 Sekunden wirklich zurückgesetzt. |
| `coopcount.lua` (beide) | Löscht beim Verlassen die eigenen Daten. `TotalCount` wächst nicht mehr bei jeder neuen Zählung. |
| `diploactions.lua` | Ruf je Schiffspreis war immer höchstens 2. `PID` gab es an der Stelle nicht. |
| `piratedemand_main.lua` | Schiffe ohne Item zählten mit. |
| `limitedpreferred_main.lua` | `math.tointeger` lieferte bei Nachkommastellen `nil`. `_ModID` gab es nicht. |
| `spy_serp_main.lua` | `bought` gab es nicht, ohne Auswirkung. |

Die Kopien unter `Diplomacy Sabotage (Serp)/subs` sind unverändert.
