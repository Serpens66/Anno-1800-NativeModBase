# Arbeitsplan: fehlende Lua-Funktionen

Stand 30.12.2026. Grundlage sind die [Grenzen von Lua](lua-limits.md). Was fertig ist, steht mit Beispielen unter [Eigene Funktionen](functions.md).

## Regeln für jeden Schritt

1. Spielcode für beide Versionen prüfen (Ubisoft und Steam). Geht es schon mit vorhandenen Skriptbefehlen, wird nichts Natives gebaut.
2. Bauen und offline testen.
3. Doku für Modder ergänzen und hier den Stand eintragen.

Ist etwas nicht sicher machbar, steht der Grund hier und es geht mit dem nächsten Punkt weiter. „Fertig“ heißt im Spiel getestet, sonst steht „nur offline“ dabei.

## Schritte

| Nr. | Schritt | Fertig, wenn | Stand |
| --- | --- | --- | --- |
| 1 | **Spielcode prüfen** für die Schritte 2 bis 9 | je Funktion feststeht: bauen, Skriptlösung oder nicht machbar | fertig |
| 2 | **Werte lesen:** Textausdrücke und Listen (`ext.text`), Properties und Buffs von Objekten, Inselbesitzer, Kontor, Kartendatei und Label einer Insel | offline getestet | fertig |
| 3 | **Nachschlagen:** Quests nach GUID und Teilnehmer, AssetPools, aktive Mods mit ModID | offline getestet | fertig |
| 4 | **Spieltest 1**, Einzelspieler: Objektliste und Schritte 2 und 3 | Ergebnisse mit den alten Umwegen übereinstimmen | fertig |
| 5 | **Speichern und Zeit:** Daten im Spielstand (`ext.save`), „Spielstand geladen“, früher Lua-Start, zuverlässiger Zeitgeber | offline getestet | fertig |
| 6 | **Objekte steuern:** Ereignis bei Besitzerwechsel, Schiffsbefehle abbrechen | offline getestet | fertig, Schiff anhalten geht mit vorhandenem `debugStop()` |
| 7 | **Spieltest 2**, Einzelspieler: speichern, laden, Neustart, Pause, langsames Tempo, Besitzerwechsel | Daten nach einem Neustart unverändert sind | fertig |
| 8 | **Mitspieler erkennen:** eigener Rechner, verbundene Rechner (`ext.mp`) | offline getestet | fertig |
| 9 | **Gemeinsam ausführen:** Daten senden, Lua auf allen Rechnern im selben Tick, gemeinsamer Zufall | offline getestet | fertig |
| 10 | **Spieltest 3**, Mehrspieler mit einem zweiten Rechner: Schritte 8 und 9, dazu die korrigierte Erkennung der Ultra-Tools | kein Desync auftritt | fertig: Koop im selben Team, Speichern und Laden, getrennte Teams. Kein Desync |
| 11 | **Oberfläche:** eigene Fenster, freier Text, Knöpfe mit Lua, Tasten, Meldung beim Schließen durch Sessionwechsel | im Einzelspieler getestet | fertig. Mehr als drei Knöpfe je Fenster zeigt das Spiel nicht an |
| 12 | **Synchrone Eingriffe:** Besitzer wechseln ohne `BuyNet`, Befehle und Buffs in fremden Sessions, weitere Ereignisse (Handel, Schuss-Item), Freischaltungen anderer Teilnehmer | im Mehrspieler getestet | fertig |
| 13 | **Mehr Ereignisse:** 19 weitere, etwa Quests, Diplomatie, Schaden, Items, Expeditionen, Vorfälle | im Einzelspieler ausgelöst | fertig, alle 19 bestätigt |
| 14 | **Verträglichkeit und Fehlersuche:** Abgleich mit dem aktuellen NativeModBase, Code durchsehen | im Einzelspieler getestet | fertig (Version 9) |
| 15 | **Meldungen, Mauszeiger, Handelsrouten:** `ext.notify`, `ext.mouse`, `ext.tradeRoutes.list` | im Einzelspieler und Mehrspieler getestet | fertig (Version 10) |
| 16 | **Handelsrouten ändern:** `ext.tradeRoutes.set`, `create`, `remove` | im Einzelspieler und Mehrspieler getestet | fertig (Version 11), Öl- und Postrouten im Einzelspieler |
| 17 | **Vanilla-Befehle im Mehrspieler:** `ext.mp.call` und `ext.mp.callLocal` | im Mehrspieler getestet | fertig (Version 12) |
| 18 | **Schiffe und Gebäude erzeugen:** `ext.objects.spawn` | im Einzelspieler und Mehrspieler getestet | fertig (Version 13) |
| 19 | **Property-Filter, QuestPools, Textpools:** `ext.objects.list{ Property = ... }`, `ext.assets.pool` und `poolContent` | im Einzelspieler getestet | fertig (Version 14) |
| 20 | **Trigger und Charakter-Meldungen:** `ext.trigger`, `ext.notify` mit `Text`, `Profile` und `Buttons` | im Einzelspieler und Mehrspieler getestet | fertig (Version 15), auch im Koop |
| 21 | **Sicher speichern und Referenzen:** `ext.save.change`, `add`, `info.save`, `ext.ts` | im Einzelspieler und Mehrspieler getestet | fertig (Version 16), auch im Koop |
| 22 | **Spielwechsel:** `ext.game` mit `onStart`, `onEnd` und `thread`, eigenes Aufräumen | im Einzelspieler und Mehrspieler getestet | fertig (Version 17) |

Schritt 11 und 12 haben eine eigene Prüfung des Spielcodes. Sie kommen zuletzt, weil sie am unsichersten sind. Schritt 12 braucht außerdem Schritt 9.

## Spieltest vom 30.12.2026

Einzelspieler, dann Mehrspieler mit einem zweiten Rechner (getrennte Teams und Koop). Kein Absturz, kein Desync. Die Prüfsumme über Objekte, Besitzer, Positionen und Geld war im selben Tick auf beiden Rechnern gleich, auch während der zweite Rechner eine andere Session zeigte.

Im Spiel gefunden und behoben, noch als Version 13:

- Schiffe kamen nie auf eine Handelsroute. Das Spiel führt sie dort unter einer dauerhaften Nummer, nicht unter der OID.
- Minen und Lehmgruben wurden auf jedem Bauplatz abgelehnt.

Zweiter Durchgang am selben Tag, nur Einzelspieler, ohne Änderung am Code. Alles wie erwartet, `ext.on_error` blieb still:

- **4:** `OnIslandWarEnded` kommt vor der Wahl, also auch bei „Anteile beanspruchen“. `OnShareTraded` kommt dabei nicht.
- **10:** Eine Charterroute wird richtig gelesen. `set` und `remove` lehnen sie ab.
- **13:** Menge und Name geändert, während das Schiff fuhr. Es fuhr weiter.
- **15:** Öl- und Postroute angelegt. Tanker und Luftschiff liefen ihre Häfen an. Falsche Waren, 401 Tonnen Öl und unpassende Schiffe wurden abgelehnt.
- **17:** Nach `set` überschreibt „Annehmen“ im Menü die Änderung. Nach `remove` schließt das Spiel die Bearbeitung von selbst.
- **19, 32:** Nach Speichern, Neustart und Laden waren die drei Routen und 17 gezählte Gebäude gleich, die Schiffe fuhren weiter.
- **21:** `SetMove` versetzt das Schiff. `ForceBuild`, `SetMinistryType` und `SetDecreeTier` liefen ohne Fehler, die Wirkung wurde später im Koop nachgelesen (siehe [Teststand](functions.md#teststand)).
- **29:** `Ground` allein abgeschaltet: an drei Stellen gebaut, an denen es sonst abgelehnt wurde.
- **31:** Folgen fremder Gebäude, siehe [Funktionen](functions.md#schiffe-und-gebäude-erzeugen-extobjectsspawn).

Dritter Durchgang am selben Tag, Mehrspieler mit einem zweiten Rechner, getrennte Teams, zwei KI-Gegner, rund 14 Minuten Spielzeit. Kein Desync, alle Vergleiche von Objekten, Positionen, Routen, Besitzern und Beständen waren gleich:

- **15:** Holz, Öl und Post kamen am Ziel an. Öl braucht je einen Ölhafen, Post eine Plattform mit Postmodul und ein Postamt, sonst haben die Inseln kein Lager dafür. Post für eine Insel derselben Region liegt nach der Ankunft als Ware 536 im Lager, nicht mehr als 535. Der zuerst leer losgefahrene Tanker des Hosts nahm die 50 Öl erst beim nächsten Halt auf, seine Ankunft wurde nicht mehr abgewartet. Zum Abkürzen wurden Schiffe mit `SetMove` in Hafennähe versetzt.
- **20:** Der zweite Rechner legte Routen für sich und für den Host an. Beide änderten im selben Tick dieselbe Route: Auf beiden galt dieselbe Fassung. Beide löschten dieselbe: Der zweite bekam den Grund.
- **31:** Fremde Gebäude auf KI-Inseln, von beiden Rechnern gleichzeitig. Danach eroberte der Host eine Insel, der zweite Rechner beanspruchte auf der anderen Anteile. Folgen und Ereignisse wie im Einzelspieler, auf beiden gleich. Gebäude eines besiegten Gegners verschwanden auch auf anderen Inseln.

Dabei gefunden und behoben, noch als Version 13: `ext.mp.peers` zählte KI-Gegner als Rechner mit. Die neue Fassung wurde in der laufenden Partie auf beiden Rechnern geprüft.

Nicht geprüft: Bei 6 kamen nur wenige Ereignisse vor, bei 9 fehlt der Vergleich verschiedener Stellen, bei 22 ein Teil der Befehle, bei 31 der Straßenanschluss. Längere Partien mit großen Städten fehlen weiter.

Fertiger Mod-Ordner (0.13.0) am selben Tag, Einzelspieler, NativeModBase 0.17.0: Nach dem ersten Start erschien „Neustart erforderlich“ mit dem Namen des Mods, `ext.available()` nannte den Grund. Nach dem Neustart lief alles aus dem Paket: Skript über `console.startScript`, Ereignisse, Objektliste, Schiff erzeugen, `ext.mp.send`, Fenster mit Knopf. Die Rückfrage an den Spieler war für den Test abgeschaltet. Mit zwei Rechnern lief dieser Ordner noch nicht.

Der Beispiel-Mod (`example/`) lief danach mit demselben Aufbau: Start beim Betreten der Session nach dem Laden, Alt+1 mit Fenster, Alt+2 mit Schiff, Meldung und Zähler, Ablehnung über Land, beide Tasten in den Optionen. Die Insel-Meldung wurde über den direkten Aufruf der Ereignisfunktion geprüft, ihr Symbol danach auf 501360 geändert und so nicht mehr im Spiel gesehen. Nicht geprüft: Mehrspieler. Stehen mehrere Vorstellungen von Händlern an, erscheinen die Meldungen erst danach.

## Testliste für Version 9 bis 13

Geändert in Version 9:

- Eine gerade gesperrte Objektliste galt als „Objekt gibt es nicht“. Ein Besitzerwechsel wäre dann auf nur einem Rechner still ausgefallen. Jetzt kommt eine Meldung.
- Daten anderer Rechner können keine Python-Platzhalter mehr einschleusen.
- Unlesbare Daten bei Ereignissen und Texten werden abgefangen. Scheitert ein Sessionwechsel in `ext.inContext`, wird der alte Zustand wiederhergestellt.
- `ext.save` meldet, wenn das Spiel neue Daten nicht sofort übernimmt.
- Unvollständige Listen bei Speichermangel und falsche GUID-Argumente werden gemeldet.

Neu in Version 10: `ext.notify`, `ext.mouse`, `ext.tradeRoutes.list`.

Neu in Version 11: `ext.tradeRoutes.set`, `create`, `remove`. Vorher einen Spielstand sichern, sie ändern das Spiel.

Neu in Version 12: `ext.mp.call`, `ext.mp.callLocal`.

Beim Gegenlesen von Version 10 bis 12 behoben, noch als Version 12:

- `ext.mp.call` mit `addUpgrade` oder `removeUpgrade` hätte an einem noch nicht fertigen Objekt einmal je Rechner gewirkt.
- Ein falsches `AreaID` bei `ForceBuild` fällt jetzt schon beim Aufruf auf, nicht erst danach.
- Umlaute in Daten hätten bei anderer Spracheinstellung des Programms das Senden und Speichern verhindert.
- Zu lange Routennamen nennen jetzt den Grund.
- Fehler bei `ext.notify` auf dem Zielrechner gingen verloren. Nach einem Fehler der Spielfunktion wird der Protokoll-Schalter wieder zurückgestellt.

Neu in Version 13: `ext.objects.spawn`. Vorher einen Spielstand sichern.

Beim Gegenlesen von Version 13 behoben, noch als Version 13:

- Waren die Objektlisten gerade gesperrt, hieß es fälschlich, das Hauptgebäude nehme das Modul nicht an. Jetzt kommt der richtige Grund.
- Reste eines Hauptgebäudes gelten nicht mehr als Hauptgebäude. Das Modul wäre sonst ohne Verbindung entstanden.
- `Unique` übersah dasselbe Gebäude eines anderen Teilnehmers auf der Insel, wenn eine andere Beschränkung abgeschaltet war.

Reihenfolge der Tests:

| Nr. | Test | Erwartet |
| --- | --- | --- |
| 1 | Einzelspieler mit aktuellem NativeModBase und NativeEnumExtensions | Alle 27 Gruppen von `serp.luaext` sind aktiv, kein Fehler im Log |
| 2 | Kurz alle Bereiche: Objekte, Texte, Fenster, Tasten, Besitzerwechsel, `ext.inContext` | wie mit Version 8 |
| 3 | Zwei `ext.save.set` mit verschiedenen Namen im selben Tick | beide Werte sind da, keine Meldung |
| 4 | Übernahme mit „Anteile beanspruchen“ abschließen | `OnIslandWarEnded` kommt |
| 5 | Mehrspieler: mehrere Besitzerwechsel hintereinander | auf beiden gleich, kein Desync, keine Meldung über gesperrte Listen |
| 6 | Mehrspieler: die neueren Ereignisse | kommen auf beiden Rechnern, Abweichungen notieren |
| 7 | `ext.notify` ohne Ziel, mit OID, mit Position (auch ohne `y`), auch in eine nicht angezeigte Session | Meldung erscheint, der Knopf springt richtig |
| 8 | Dieselbe Meldung sofort noch einmal, eine gesperrte und eine GUID ohne Meldung | `nil` mit Grund, kein Absturz |
| 9 | `ext.mouse` über Insel, Wasser, Gebäude, Schiff und über der Oberfläche | Werte passen zur Stelle, über der Oberfläche notieren, was kommt |
| 10 | `ext.tradeRoutes.list` mit eigener Route samt Stationen, Waren, Schiff und einem Fehler, dazu eine Charterroute | wie im Routenmenü |
| 11 | Mehrspieler: Meldung an einen `Peer` und an einen `Participant`, im Koop und mit getrennten Teams, danach einige Minuten weiterspielen | nur beim Gemeinten sichtbar, kein Desync |
| 12 | Mehrspieler: Handelsrouten auf beiden Rechnern vergleichen | gleich |
| 13 | `tradeRoutes.set`: nur eine Menge ändern, während das Schiff fährt | Schiff fährt weiter, neue Menge beim nächsten Halt |
| 14 | Name, eine Station dazu, Reihenfolge ändern, die gerade angefahrene Station entfernen | Menü zeigt es richtig, Schiff nimmt eine andere Station |
| 15 | `create` mit Schiff, das schon eine andere Route hat, auch in einer nicht angezeigten Session, dazu je eine Öl- und Postroute | alte Route ohne das Schiff, neue läuft an |
| 16 | `remove` mit fahrendem Schiff | Schiff bleibt, hat keine Route mehr |
| 17 | `set` und `remove`, während genau diese Route im Menü offen ist, danach dort bestätigen | kein Absturz, notieren, was gilt |
| 18 | Unpassendes Schiff, falsche Menge, verbotene Ware, Charterroute | Grund kommt zurück, nichts geändert |
| 19 | Speichern und laden nach Ändern, Anlegen und Löschen | alles wie zuvor |
| 20 | Mehrspieler: 13 bis 16 von beiden Rechnern aus, danach einige Minuten weiterspielen | auf beiden gleich, kein Desync |
| 21 | Einzelspieler: jeden Befehl von `ext.mp.call` einmal, `addUpgrade` auch an einem Gebäude, `kill` auch an einem Objekt mit negativer OID | wirkt wie der Vanilla-Befehl, `ext.on_error` bleibt still |
| 22 | Mehrspieler: dieselben Befehle von beiden Rechnern aus, einer zeigt eine andere Session. Danach Prüfsumme und einige Minuten weiterspielen | auf beiden gleich, kein Desync |
| 23 | Mehrspieler: `addUpgrade` über `ext.mp.call` an einem Gebäude direkt nach dem Bauen | Buff genau einmal, auf beiden gleich |
| 24 | Mehrspieler: die vier Befehle von `ext.mp.callLocal` in einem Skript auf allen Rechnern, aber nur auf einem ausgeführt | nur dort sichtbar, kein Desync |
| 25 | Wie 24, aber `showCharacterNotification` und `showDebugOnScreenText` direkt | kein Desync |
| 26 | `spawn`: Schiff im Wasser, mit `Radius` an der Küste, ohne `Radius` an Land, auch in einer nicht angezeigten Session | OID stimmt, Schiff fährt. An Land entsteht nichts und der Grund kommt |
| 27 | `spawn`: Wohnhaus und Betrieb auf der eigenen Insel, vier Drehungen, danach mit Straße verbinden | Raster, Höhe und Drehung stimmen, Gebäude arbeitet, kein Geld abgezogen |
| 28 | `spawn`: belegte Stelle, Wasser, fremde Insel, Mine ohne Bauplatz, zweites Unikat | jeweils der passende Grund, nichts gebaut |
| 29 | Jeden Eintrag von `Check` einzeln abschalten, dann `Check = false` mit Überschneidung | gebaut, Auffälligkeiten notieren |
| 30 | `spawn`: Mine auf Bauplatz, Feld mit `MainBuilding`, ein Feld über der Grenze | Bauplatz ist belegt, Feld zählt beim Hof, Grund beim letzten |
| 31 | Fremdes Gebäude auf eigener und auf KI-Insel: Einfluss, Arbeitskraft, Straßen, Abriss, Übernahme der Insel | kein Absturz, notieren, was gilt |
| 32 | Speichern und laden nach 26 bis 31 | Objekte und OIDs wie zuvor |
| 33 | Mehrspieler: 26, 27 und 29 von beiden Rechnern aus, einer zeigt eine andere Session. Danach Prüfsumme und einige Minuten weiterspielen | gleiche OIDs, kein Desync |
| 34 | `cmd/pools.lua` ausführen: alle 1.269 QuestPools, Textpools und Questlines gegen `assets.xml`, Property-Filter gegen Einzelabfrage. Ohne Mods, die Pools ändern | `different 0`, beide Zahlen gleich |

34 am 30.12.2026 bestanden: `different 0`, 565 Objekte auf beiden Wegen.

Neu in Version 15:

| Nr. | Test | Erwartet |
| --- | --- | --- |
| 35 | Charakter-Meldung mit eigenem Text, `Profile` und zwei Knöpfen, jeden einmal drücken, auch in der Pause | Text, Porträt und Symbole stimmen, die richtige Funktion läuft genau einmal, die Meldung schließt |
| 36 | Dasselbe mit drei und vier Knöpfen, mit `StaysOpen`, `Infotip` und eigener Vorlage | Anordnung ansehen, notfalls die Höchstzahl senken |
| 37 | `CloseIf`, `m.close()`, Zeitablauf, neun Meldungen auf einmal, Meldung in der Warteschlange | verschwindet sofort, `OnClose` einmal, die neunte wird abgelehnt |
| 38 | Speichern und laden bei offener Meldung | kein Absturz, notieren, ob sie bleibt und was sie anzeigt |
| 39 | Ein Trigger je Spieler startet dasselbe Skript, dazu ein Trigger mit Unterbedingungen und eine Quest | `Participant` und `GUID` stimmen |
| 40 | Mehrspieler: 35 per `ext.mp.send` beim anderen Spieler, 39 für beide Spieler, getrennt und im Koop | gleiche Werte auf beiden Rechnern, kein Desync |

40 am 30.12.2026 mit getrennten Teams und im Koop bestanden. 35 bis 39 am selben Tag im Einzelspieler gelaufen. Dabei gefunden und in 0.16.1 behoben:

- Das Spiel zeigt höchstens drei Knöpfe. Die Höchstzahl ist jetzt drei.
- Ohne `Buttons` erschienen die Platzhalter der Vorlage als Knöpfe.
- Nach dem Laden im laufenden Spiel führte der Knopf einer alten Meldung noch seine Lua-Funktion aus, der Text war „-“. Solche Reste werden jetzt geschlossen.

In der Pause ist die Meldung ausgeblendet, dort lässt sich nichts drücken. Offen aus 36: `Infotip` ansehen und eine eigene Vorlage.

Neu in Version 16:

| Nr. | Test | Erwartet |
| --- | --- | --- |
| 41 | `ext.ts`: zwei Assets, zwei Teilnehmer und zwei Objekte abwechselnd lesen, jeweils mit `ts` direkt vergleichen, einen Firmennamen über ein gemerktes `Profile` zweimal ändern, Zeit für 10.000 Zugriffe messen | immer gleich wie direkt gelesen |
| 42 | `change`, `add` und `info.save`, danach speichern, neu starten, laden | alle Felder da |
| 43 | Mehrspieler: beide Rechner im selben Tick mit `change` verschiedene Felder und mit `add` dasselbe Feld | nichts verloren, auf beiden gleich |

41 und 42 am 30.12.2026 im Einzelspieler bestanden, auch nach Neustart und Laden. 43 am selben Tag mit zwei Rechnern bestanden, mit getrennten Teams und im Koop, zuletzt auch nachweislich im selben Tick.

Neu in Version 17:

| Nr. | Test | Erwartet |
| --- | --- | --- |
| 44 | `onStart`, `onEnd` und `thread`: Anno starten und laden, im Spiel denselben und einen anderen Stand laden, ins Hauptmenü und zurück, neues Spiel | jedes Mal genau einmal Ende und Beginn, `NewGame` stimmt, kein alter Thread läuft weiter |
| 45 | Dabei Sessionwechsel, alle Menüs, Fotomodus, Expedition | `onEnd` läuft nie |
| 46 | Verlassen mit offenem Fenster, wartendem Fenster und offener Meldung | nichts davon im nächsten Spiel, kein `OnClose` |
| 47 | 44 zusammen mit `shared_LuaMedium` | beide räumen auf, kein Fehler |
| 48 | Mehrspieler: gemeinsam laden, ein Rechner verlässt | auf beiden je einmal, kein Desync |

44 bis 48 am 30.12.2026 bestanden. Offen sind bei 44 das neue Spiel im Einzelspieler (im Mehrspieler geprüft) und bei 45 die Expedition. Dabei gefunden und behoben: Nach Titelbildschirm und „Fortsetzen“ galt das Spiel weiter als beendet, weil Anno dabei nicht neu lädt. Seitdem gibt es `Resumed`.

## Ungelöstes: was sich lohnt

Stand 30.12.2026. B, C, E und F sind gebaut (Schritt 19 und 20), der Rest ist ein Vorschlag. Grundlage sind die Punkte mit „teils“ und „bleibt“ in den [Grenzen](lua-limits.md), die offenen Stellen in den [Funktionen](functions.md) und die [Objektliste](object-list.md).

### Lohnt sich

| Nr. | Punkt | Vorschlag | Aufwand | Zuerst zu klären |
| --- | --- | --- | --- | --- |
| A | Native-Tools im Mehrspieler | Senden, „erster Rechner“, Besitzerwechsel und Shared_Cache mit einem zweiten Rechner prüfen, getrennt und im Koop | klein | erledigt am 30.12.2026, getrennt und im Koop. Offen nur der Verkauf an einen Händler mit Handelsrechten |
| B | Objekte nach Property filtern | `ext.objects.list{ Property = 367 }`, die DLL prüft gleich beim Durchlauf. Bisher ein Aufruf je Objekt | klein | fertig |
| C | QuestPools und Textpools | `ext.assets.poolContent` auch dafür. Das Spiel hat 316 QuestPools, auch verschachtelt, und 945 Textpools | klein bis mittel | fertig, auch mit Gruppen und Questlines |
| D | `changeGUID` abwarten | `ext.objects.changeGUID(oid, guid, fertig)`: auch in anderen Sessions, meldet das Ende über `OnObjectGUIDChanged` | klein bis mittel | ob der Befehl sich selbst sendet, wie bisher angenommen |
| E | Knöpfe in Charakter-Meldungen (`ThirdpartyNotificationButtons`) | `ext.notify` mit freiem Text und Knöpfen, die Lua-Funktionen aufrufen. Ohne Trigger und ohne XML je Kombination. Die Befehle der Knöpfe sind im Spiel freie Texte und lassen sich vor dem Anzeigen setzen | mittel | gebaut, ohne den Umweg über den Firmennamen. Im Einzelspieler, mit getrennten Teams und im Koop getestet |
| F | Spieler eines Triggers im Skript | `ActionExecuteScript` kennt den Teilnehmer, gibt ihn aber nicht weiter. Die DLL merkt ihn sich beim Start des Skripts, Lua liest ihn, zum Beispiel als `ext.trigger().Participant` | klein | gebaut, dazu die GUID des Triggers. Im Spiel prüfen, dass es immer der richtige Teilnehmer ist |

### Erst messen, dann entscheiden

| Punkt | Warum |
| --- | --- |
| Werte nach dem Schreiben veraltet | Beim Firmennamen liefert `ext.text` den neuen Wert sofort. Für Waren, Geld und Besitzer fehlt der Vergleich. Vielleicht reicht eine Liste, welcher Befehl erst im nächsten Tick wirkt |
| Buffs durch Forschung | Im Spielcode kein eigener Weg gefunden, im Spiel nicht geprüft |
| Widersprüche in den Quellen | `SetCheatItemInSocket` füllt im Einzelspieler den genannten Sockel. Ob es Desync macht, sowie `AddAmount` und Fruchtbarkeiten lassen sich im Test zu A mitprüfen |

### Lohnt sich nicht

| Punkt | Grund |
| --- | --- |
| ProfileCounter mit Pools | Vorhandene Objekte zählt `ext.objects.count{ GUID = ext.assets.poolContent(pool) }`. Andere Zähler lassen sich je GUID summieren |
| Gemerkte GameObjects reparieren | Eingriff in die Lua-Anbindung des Spiels, betrifft jeden Mod. Den Pfad neu zu schreiben kostet nichts |
| `system.start` mit Fehlerlog | Würde fremde Mods ändern. `start_thread` erledigt es |
| `GetIsPartOfActiveStatusEffectChain` nur einmal je Tick | `ext.objects.buffs` ersetzt es |
| Objekte der Weltkarte | Die Session 180039 „Worldmap“ ist geladen, `ext.objects.list` fand dort im Test kein Objekt. Reisen meldet schon ein Ereignis |

Empfohlene Reihenfolge: A zusammen mit dem Spieltest für B und C, danach D und E.

## Wo ich dich brauche

- **Weitere Mehrspielertests:** Ubisoft Connect muss auf dem Hauptrechner vollständig beendet sein, der zweite Rechner muss laufen. Während der Tests kannst du auf beiden nicht selbst spielen.
- **Bei echten Weggabelungen**, zum Beispiel wenn eine Funktion nur mit NativeModBase oder nur mit Risiko für Spielstände geht.

## Bekannte Grenzen des Plans

- Steam wird im Code geprüft, kann aber ohne Steam-Installation nicht im Spiel getestet werden.
- Einige Punkte stehen als „bleibt“ in der Liste der Grenzen. Dafür ist nichts geplant.
- Die Umstellung deiner vorhandenen Mods auf die neuen Funktionen gehört nicht dazu.
